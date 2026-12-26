#include "TypeInferenceEngine.hpp"
#include <algorithm>
#include "NullFactKey.hpp"
#include "NullFlowPreview.hpp"
#include "NullNarrowingTracker.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/classes/NewNode.hpp"
#include "../../../ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../../ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../ast/nodes/expressions/ArrayCreationNode.hpp"
#include "../../../ast/nodes/expressions/ArrayLiteralNode.hpp"
#include "../../../ast/nodes/expressions/AwaitExpression.hpp"
#include "../../../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../ast/nodes/expressions/BoolNode.hpp"
#include "../../../ast/nodes/expressions/CastExpression.hpp"
#include "../../../ast/nodes/expressions/FloatNode.hpp"
#include "../../../ast/nodes/expressions/IntegerNode.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/expressions/StringNode.hpp"
#include "../../../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../ast/nodes/statements/MemberAssignmentNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

namespace vm::compiler::types
{
    namespace
    {
        // Values made here: a literal, an object, an array, a lambda, a result
        // of an operator.
        bool isMadeHere(ast::ASTNode* node)
        {
            return dynamic_cast<ast::IntegerNode*>(node) || dynamic_cast<ast::FloatNode*>(node) ||
                   dynamic_cast<ast::StringNode*>(node) || dynamic_cast<ast::BoolNode*>(node) ||
                   dynamic_cast<ast::NewNode*>(node) || dynamic_cast<ast::LambdaNode*>(node) ||
                   dynamic_cast<ast::ArrayLiteralNode*>(node) || dynamic_cast<ast::ArrayCreationNode*>(node) ||
                   dynamic_cast<ast::BinaryOpNode*>(node) || dynamic_cast<ast::UnaryOpNode*>(node);
        }

        // Values whose declared type tells whether they can be null.
        bool isDeclared(ast::ASTNode* node)
        {
            return dynamic_cast<ast::VariableNode*>(node) || dynamic_cast<ast::MemberAccessNode*>(node) ||
                   dynamic_cast<ast::SuperMemberAccessNode*>(node) || dynamic_cast<ast::FunctionCallNode*>(node) ||
                   dynamic_cast<ast::AwaitExpression*>(node) || ast::nodes::classes::methodCallOf(node);
        }
    }

    void TypeInferenceEngine::keepNullness(ast::ASTNode* value)
    {
        keptNullness.erase(value);
        const bool isCall = dynamic_cast<ast::FunctionCallNode*>(value) || ast::nodes::classes::methodCallOf(value);
        if (value && !isMadeHere(value) && !isCall)  // a call is what its own arguments made it
        {
            const InferenceScope scope(*this);  // both walk the conditions of a conditional
            keptNullness.emplace(value, Nullness{inferExpressionNullable(value), isKnownNonNull(value)});
        }
    }

    bool TypeInferenceEngine::isKnownNonNull(ast::ASTNode* node) const
    {
        if (!node || isMadeHere(node))
        {
            return node != nullptr;
        }
        if (const auto kept = keptNullness.find(node); kept != keptNullness.end())
        {
            return kept->second.isKnownNonNull;
        }
        // Each store in an argument asks for the value it stores, and so does
        // each store around it.
        const auto infer = [&] { return inferKnownNonNull(node); };
        return dynamic_cast<ast::nodes::expressions::TernaryExpNode*>(node)
            ? answerConditional(node, &Answers::isKnownNonNull, infer)
            : answerOnce(node, &Answers::isKnownNonNull, infer);
    }

    bool TypeInferenceEngine::inferKnownNonNull(ast::ASTNode* node) const
    {
        if (auto* value = storedValue(node))
        {
            const auto* member = dynamic_cast<ast::MemberAssignmentNode*>(node);
            const bool isSkipped = member && member->getIsSafe() && !isKnownNonNull(member->getObject());
            return !isSkipped && askStoredValue(node, value, &TypeInferenceEngine::isKnownNonNull);
        }
        if (auto* cast = dynamic_cast<ast::CastExpression*>(node))
        {
            return !inferCastNullable(cast) && isKnownNonNull(cast->getExpression());
        }
        if (auto* conditional = dynamic_cast<ast::nodes::expressions::TernaryExpNode*>(node))
        {
            const auto isKnown = [&](ast::ASTNode* branch, bool holds) {
                NullFlowPreview flow(nullNarrowingTracker, *this);
                flow.enterBranch(conditional->getCondition(), holds);
                return isKnownNonNull(branch);
            };
            return isKnown(conditional->getTrueExpression(), true) && isKnown(conditional->getFalseExpression(), false);
        }
        const auto key = NullFactKey::of(node);
        return (key && nullNarrowingTracker && nullNarrowingTracker->isNarrowedNonNull(*key)) ||
               (isDeclared(node) && !inferExpressionNullable(node) && isDeclaredNonNull(node));
    }

    // The declared type is known and is no type parameter that may stand for a
    // nullable type. What a class returns for its own type parameter does not
    // count either: Map.get gives null for a miss.
    bool TypeInferenceEngine::isDeclaredNonNull(ast::ASTNode* node) const
    {
        const value::ValueType type = inferExpressionType(node);
        if (type != value::ValueType::OBJECT && type != value::ValueType::ARRAY)
        {
            return type != value::ValueType::VOID;
        }
        std::string declared;
        if (dynamic_cast<ast::VariableNode*>(node))
        {
            declared = inferExpressionClassName(node);
        }
        else if (auto* awaited = dynamic_cast<ast::AwaitExpression*>(node))
        {
            const auto promised = ::types::TypeSubstitutionService().extractTypeArguments(
                inferExpressionClassName(awaited->getExpressionPtr()));
            declared = promised.size() == 1 ? promised.front() : "";
        }
        else if (const auto member = declaredMemberOf(node))
        {
            const auto ofClass = typeParametersOf(member->ownerType);
            declared = std::find(ofClass.begin(), ofClass.end(), member->type) == ofClass.end() ? member->type : "";
        }
        return !declared.empty() && !(typeParameterMayBeNull && typeParameterMayBeNull(declared));
    }

    std::optional<TypeInferenceEngine::DeclaredMember> TypeInferenceEngine::declaredMemberOf(ast::ASTNode* node) const
    {
        // `T` of a call `id(p)` is what the call's type arguments say.
        const auto called = [this](DeclaredMember method, const std::vector<std::string>& typeArguments) {
            const auto type = typeSeenByCaller({method.type, "", method.typeParameters}, "", typeArguments);
            method.type = type.value_or("");
            return method;
        };
        if (auto* call = dynamic_cast<ast::FunctionCallNode*>(node); call && !callOnThis(call))
        {
            const auto* function = findCallMetadata(call);
            return function && !function->isNative
                ? std::make_optional(called({function->returnType, "", function->genericTypeParameters},
                                            typeArgumentsOf(call, *function)))
                : std::nullopt;
        }
        auto* functionCall = dynamic_cast<ast::FunctionCallNode*>(node);
        if (auto* call = functionCall ? callOnThis(functionCall) : ast::nodes::classes::methodCallOf(node))
        {
            const std::string receiver = resolveMethodCallReceiverClassName(call);
            const auto method = receiver.empty() ? std::nullopt : calledMethod(call, receiver);
            return method ? std::make_optional(called(*method, typeArgumentsOf(call, *method, receiver))) : std::nullopt;
        }
        auto* access = dynamic_cast<ast::MemberAccessNode*>(node);
        const std::string object = access && access->getObject() ? inferExpressionClassName(access->getObject()) : "";
        const auto classDef = object.empty() ? nullptr : environment->findClass(
            ::types::TypeConversionUtils::extractBaseTypeName(::types::TypeConversionUtils::stripNullable(object)));
        const auto owner = classDef ? classDef->getFieldOwnerInHierarchy(access->getMemberName(), classDef) : nullptr;
        const auto field = owner ? owner->getField(access->getMemberName()) : nullptr;
        return field && field->getUnifiedType()
            ? std::make_optional(DeclaredMember{field->getUnifiedType()->toString(), owner->getName(), {}})
            : std::nullopt;
    }
}
