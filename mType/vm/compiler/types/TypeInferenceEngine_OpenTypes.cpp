#include "TypeInferenceEngine.hpp"
#include <cstddef>
#include "NullableSpelling.hpp"
#include "TypeParameterRename.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../ast/nodes/expressions/AwaitExpression.hpp"
#include "../../../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

// MYT-752: the `R` of `Stream<R> map(Function<T, R> f)` is what the lambda
// gives, which is not known when nothing else says it. The inference leaves
// such a type unknown; here it is followed through what the program does with
// it, so that a value of it is told from one nothing is known about.
namespace vm::compiler::types
{
    using ::types::TypeConversionUtils;

    std::string TypeInferenceEngine::openTypeOf(ast::ASTNode* node) const
    {
        if (!node || !environment)
        {
            return "";
        }
        return answerOnce(node, &Answers::openType, [&]() -> std::string {
            const value::ValueType type = inferExpressionType(node);
            // `2.5 + open` counts as a float, and is a text when the value is no number.
            const auto* sum = dynamic_cast<ast::BinaryOpNode*>(node);
            const bool mayBeText = type == value::ValueType::FLOAT && sum && sum->getOperator() == token::TokenType::PLUS;
            const bool isKnown = (type != value::ValueType::VOID && type != value::ValueType::OBJECT &&
                                  type != value::ValueType::ARRAY) || !inferExpressionClassName(node).empty();
            return isKnown && !mayBeText ? "" : TypeConversionUtils::stripNullable(inferOpenType(node));
        });
    }

    std::string TypeInferenceEngine::inferOpenType(ast::ASTNode* node) const
    {
        // Of two values of which one is open, also `1 + open`: it may be a text.
        const auto either = [this](ast::ASTNode* first, ast::ASTNode* second) {
            const std::string type = openTypeOf(first);
            return type.empty() ? openTypeOf(second) : type;
        };
        if (auto* variable = dynamic_cast<ast::VariableNode*>(node))
        {
            const auto* local = variableTracker.findLocalByName(variable->getName());
            return local ? local->openType : "";
        }
        if (auto* methodCall = ast::nodes::classes::methodCallOf(node))
        {
            return openCallType(methodCall);
        }
        if (auto* memberAccess = dynamic_cast<ast::MemberAccessNode*>(node))
        {
            return openFieldType(memberAccess);
        }
        if (auto* element = dynamic_cast<ast::nodes::expressions::IndexAccessNode*>(node))
        {
            const std::string array = openTypeOf(element->getCollection());
            return TypeConversionUtils::hasArraySuffix(array) ? TypeConversionUtils::peelArrayDimension(array) : "";
        }
        if (auto* awaited = dynamic_cast<ast::nodes::expressions::AwaitExpression*>(node))
        {
            const std::string promise = openTypeOf(awaited->getExpressionPtr());
            const auto result = ::types::TypeSubstitutionService().extractTypeArguments(promise);
            const bool isPromise = ::types::BuiltinPromise::isNamedBy(promise, environment.get());
            return isPromise && result.size() == 1 ? result.front() : "";
        }
        if (auto* conditional = dynamic_cast<ast::nodes::expressions::TernaryExpNode*>(node))
        {
            return either(conditional->getTrueExpression(), conditional->getFalseExpression());
        }
        if (auto* operation = dynamic_cast<ast::BinaryOpNode*>(node))
        {
            return either(operation->getLeft(), operation->getRight());
        }
        if (auto* operation = dynamic_cast<ast::UnaryOpNode*>(node))
        {
            return openTypeOf(operation->getOperand());
        }
        return openTypeOf(storedValue(node));
    }

    std::string TypeInferenceEngine::openCallType(ast::MethodCallNode* methodCall) const
    {
        const auto callee = openCalleeOf(methodCall);
        const std::string type =
            callee ? typeSeenByCaller(callee->member, callee->receiver, callee->typeArguments).value_or("") : "";
        // `pair.first()` of a `Pair<Int, B_of_callee>` is an Int that the inference does not know either.
        const bool isOpen = TypeParameterRename::isIn(type) || (callee && TypeParameterRename::isIn(callee->receiver));
        return isOpen ? type : "";
    }

    std::string TypeInferenceEngine::openFieldType(ast::MemberAccessNode* memberAccess) const
    {
        const std::string receiver = openTypeOf(memberAccess->getObject());
        const auto classDef = environment->findClass(TypeConversionUtils::extractBaseTypeName(receiver));
        const auto owner = classDef ? classDef->getFieldOwnerInHierarchy(memberAccess->getMemberName(), classDef)
                                    : nullptr;
        const auto field = owner ? owner->getField(memberAccess->getMemberName()) : nullptr;
        return field && field->hasUnifiedType()
            ? typeSeenByCaller({field->getUnifiedType()->toString(), owner->getName(), {}}, receiver, {}).value_or("")
            : "";
    }

    std::optional<TypeInferenceEngine::OpenCallee> TypeInferenceEngine::openCalleeOf(
        ast::MethodCallNode* methodCall) const
    {
        std::string receiver = resolveMethodCallReceiverClassName(methodCall);
        if (receiver.empty())
        {
            receiver = openTypeOf(methodCall->getObject());
        }
        if (receiver.empty())
        {
            return std::nullopt;
        }
        auto member = calledMethod(methodCall, receiver);
        if (!member)
        {
            const auto method = chooseMethod(methodCall, receiver);
            if (!method)
            {
                return std::nullopt;
            }
            member = declaredMethod(*method, methodOwnerClassName(receiver, method));
        }
        auto typeArguments = openTypeArguments(methodCall, *member, receiver);
        return OpenCallee{std::move(*member), std::move(receiver), std::move(typeArguments)};
    }

    std::vector<std::string> TypeInferenceEngine::openTypeArguments(ast::MethodCallNode* methodCall,
                                                                    const DeclaredMember& method,
                                                                    const std::string& receiver) const
    {
        if (methodCall->hasGenericTypeArguments() || method.typeParameters.empty())
        {
            return methodCall->getGenericTypeArguments();
        }
        const auto signature = genericMethodSignature(methodCall, receiver);
        std::vector<std::string> types =
            signature ? inferredTypeArguments(methodCall, methodCall->getArguments(), *signature)
                      : std::vector<std::string>{};
        types.resize(method.typeParameters.size());
        for (size_t i = 0; i < types.size(); ++i)
        {
            if (NullableSpelling::isPrimitive(types[i]))
            {
                const std::string box = TypeConversionUtils::boxClassOf(valueTypeOfName(types[i]));
                types[i] = environment->findClass(box) ? box : "";
            }
            if (types[i].empty())
            {
                types[i] = openArgumentType(methodCall, method, method.typeParameters[i]);
            }
            if (types[i].empty())
            {
                types[i] = TypeParameterRename::apply(method.typeParameters[i]);
            }
        }
        return types;
    }

    std::string TypeInferenceEngine::openArgumentType(ast::MethodCallNode* methodCall, const DeclaredMember& method,
                                                      const std::string& typeParameter) const
    {
        const auto& arguments = methodCall->getArguments();
        for (size_t i = 0; i < arguments.size() && i < method.parameterTypes.size(); ++i)
        {
            const bool takesIt = TypeConversionUtils::stripNullable(method.parameterTypes[i]) == typeParameter;
            const std::string type = takesIt ? openTypeOf(arguments[i].get()) : "";
            if (!type.empty())
            {
                return type;
            }
        }
        return "";
    }

    std::vector<ExpectedParameter> TypeInferenceEngine::openReceiverParameters(ast::MethodCallNode* methodCall) const
    {
        std::vector<ExpectedParameter> parameters;
        const auto callee = TypeParameterRename::isIn(openTypeOf(methodCall->getObject()))
            ? openCalleeOf(methodCall) : std::nullopt;
        if (!callee)
        {
            return parameters;
        }
        for (const std::string& declared : callee->member.parameterTypes)
        {
            DeclaredMember parameter{declared, callee->member.ownerType, callee->member.typeParameters};
            const std::string type =
                typeSeenByCaller(parameter, callee->receiver, callee->typeArguments).value_or("");
            parameters.push_back({type, TypeParameterRename::isIn(type)});
        }
        return parameters;
    }
}
