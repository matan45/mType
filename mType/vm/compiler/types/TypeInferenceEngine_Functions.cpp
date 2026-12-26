#include "TypeInferenceEngine.hpp"
#include "UnqualifiedCallTarget.hpp"
#include "GetClassIntrinsic.hpp"
#include "BoxOperatorPlan.hpp"
#include "ObjectEqualsFallback.hpp"
#include "ObjectMethodFallback.hpp"
#include "NullableSpelling.hpp"
#include "TypeArgumentInference.hpp"
#include "../registration/TypeParameterFacts.hpp"
#include "../../../ast/GenericType.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../ast/nodes/expressions/ArrayLiteralNode.hpp"
#include "../../../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::types
{
    ast::MethodCallNode* TypeInferenceEngine::callOnThis(ast::FunctionCallNode* funcCall) const
    {
        if (!environment) {
            return nullptr;
        }
        if (UnqualifiedCallTarget::instanceMethod(currentClassNode, inInstanceMethod, funcCall->getFunctionName(),
                                                  funcCall->getArgumentCount())) {
            return &funcCall->asCallOnThis();
        }
        return UnqualifiedCallTarget::callOnThis(currentClassNode, inInstanceMethod, *environment, *funcCall);
    }

    value::ValueType TypeInferenceEngine::inferFunctionCallType(ast::FunctionCallNode* funcCall) const
    {
        if (auto* onThis = callOnThis(funcCall)) {
            return inferMethodCallType(onThis);
        }
        const auto* funcMetadata = findCallMetadata(funcCall);
        if (returnsOwnTypeParameter(funcMetadata)) {
            // `T` returned by `id<Apple>(x)` is an Apple, by `id(5)` an int.
            const std::string className = inferFunctionCallClassName(funcCall);
            return valueTypeOfName(className.empty() ? functionCallResult(funcCall, *funcMetadata) : className);
        }
        return funcMetadata ? valueTypeOfName(funcMetadata->returnType) : value::ValueType::VOID;
    }

    std::string TypeInferenceEngine::argumentTypeName(ast::ASTNode* argument) const
    {
        const value::ValueType type = inferExpressionType(argument);
        if (type == value::ValueType::VOID) {
            return "";
        }
        if (type != value::ValueType::OBJECT && type != value::ValueType::ARRAY) {
            return ::types::TypeConversionUtils::getTypeDisplayName(type);
        }
        // MYT-282: "int[]" or "Animal[]", not "array": that conflicts with
        // every type the array could be expected to have.
        const std::string className = inferExpressionClassName(argument);
        return className.empty() && type == value::ValueType::ARRAY
            ? ::types::TypeConversionUtils::getTypeDisplayName(type) : className;
    }

    namespace
    {
        using ast::nodes::expressions::ArrayLiteralNode;

        // The array literals that `argument` is, or that all branches of it
        // are when it is a conditional expression; else none.
        std::vector<ArrayLiteralNode*> arrayLiteralsOf(ast::ASTNode* argument)
        {
            if (const auto* conditional = dynamic_cast<ast::nodes::expressions::TernaryExpNode*>(argument)) {
                auto literals = arrayLiteralsOf(conditional->getTrueExpression());
                const auto others = arrayLiteralsOf(conditional->getFalseExpression());
                literals.insert(literals.end(), others.begin(), others.end());
                return others.empty() ? others : literals;
            }
            auto* literal = dynamic_cast<ArrayLiteralNode*>(argument);
            return literal ? std::vector<ArrayLiteralNode*>{literal} : std::vector<ArrayLiteralNode*>{};
        }
    }

    std::vector<std::string> TypeInferenceEngine::argumentTypeNames(
        const std::vector<std::unique_ptr<ast::ASTNode>>& arguments,
        const bytecode::BytecodeProgram::FunctionMetadata& callee) const
    {
        using ::types::TypeConversionUtils;
        std::vector<std::string> types;
        for (size_t i = 0; i < arguments.size(); ++i) {
            const std::string parameter =
                i < callee.parameterTypes.size() ? TypeConversionUtils::stripNullable(callee.parameterTypes[i]) : "";
            const bool isOpenArray = TypeConversionUtils::hasArraySuffix(parameter) &&
                mentionsAny(parameter, callee.genericTypeParameters);
            const auto literals = isOpenArray ? arrayLiteralsOf(arguments[i].get()) : std::vector<ArrayLiteralNode*>{};
            const std::string type = argumentTypeName(arguments[i].get());
            types.push_back(literals.empty() ? type : typeAsBoxes(literals, type));
        }
        return types;
    }

    std::string TypeInferenceEngine::typeAsBoxes(const std::vector<ArrayLiteralNode*>& literals,
                                                 const std::string& type)
    {
        const std::string element = ::types::TypeConversionUtils::arrayElementTypeName(type);
        if (!NullableSpelling::isPrimitive(element)) {
            return type;
        }
        bool isEmpty = true;
        bool hasNull = false;
        for (const auto* literal : literals) {
            for (const auto& value : literal->getElements()) {
                isEmpty = false;
                hasNull = hasNull || isEffectivelyNullLiteral(value.get());
            }
        }
        return isEmpty ? "" : boxOfPrimitive(valueTypeOfName(element)) + (hasNull ? "?" : "") + type.substr(element.size());
    }

    // MYT-600: type arguments substitute anywhere in the return type (`Bx<T>`);
    // a type parameter left unbound makes the type unknown. It is no class name
    // either: `<A> pick(A a): A` has no class A to offer, also when the program
    // declares one.
    std::string TypeInferenceEngine::functionCallResult(
        ast::FunctionCallNode* funcCall, const bytecode::BytecodeProgram::FunctionMetadata& function) const
    {
        const bool isInferred = !function.genericTypeParameters.empty() && !funcCall->hasGenericTypeArguments();
        const std::vector<std::string> typeArguments =
            isInferred ? inferredTypeArguments(funcCall->getArguments(), function, funcCall->getLocation())
                       : funcCall->getGenericTypeArguments();
        return typeSeenByCaller({function.returnType, "", function.genericTypeParameters}, "", typeArguments)
            .value_or("");
    }

    std::vector<std::string> TypeInferenceEngine::inferredTypeArguments(
        const std::vector<std::unique_ptr<ast::ASTNode>>& arguments,
        const bytecode::BytecodeProgram::FunctionMetadata& function, const ast::SourceLocation& location) const
    {
        if (!typeValidator) {
            return {};
        }
        TypeArgumentInference::Bindings bindings;
        try {
            bindings = TypeArgumentInference(*environment, *typeValidator)
                           .fromArguments(function, argumentTypeNames(arguments, function), location);
        } catch (const errors::TypeException&) {
            return {};  // Reported when the call itself is compiled.
        }
        // A primitive is the result of `id(5)`, but no type argument of a class:
        // what `Box::create(5)` makes depends on what is expected of it.
        const bool takesPrimitive = returnsOwnTypeParameter(&function) &&
            !::types::TypeConversionUtils::isNullableType(function.returnType);
        std::vector<std::string> typeArguments;
        for (const std::string& typeParameter : function.genericTypeParameters) {
            const std::string& bound = bindings[typeParameter];
            if (bound.empty() || (!takesPrimitive && NullableSpelling::isPrimitive(bound))) {
                return {};
            }
            typeArguments.push_back(bound);
        }
        return typeArguments;
    }

    bool TypeInferenceEngine::isVoidCall(ast::ASTNode* node) const
    {
        if (auto* funcCall = dynamic_cast<ast::FunctionCallNode*>(node)) {
            if (auto* onThis = callOnThis(funcCall)) {
                return isVoidCall(onThis);
            }
            const auto* metadata = findCallMetadata(funcCall);
            return metadata && metadata->returnType == "void";
        }
        if (auto* methodCall = ast::nodes::classes::methodCallOf(node)) {
            return declaredMethodCallReturnType(methodCall) == "void";
        }
        return false;
    }

    // MYT-611: the return type a method call is declared with: the program
    // metadata, then the environment's method definition, then the receiver's
    // interface signature; "" when the method is unknown. Metadata exists
    // only for a method already compiled under the receiver's own class, so
    // `x = this.later()` (declared further down the class), an inherited
    // method and an interface method were not seen as void calls.
    std::string TypeInferenceEngine::declaredMethodCallReturnType(ast::MethodCallNode* methodCall) const
    {
        const std::string seen = methodCallReturnType(methodCall);
        if (!seen.empty()) {
            return seen;
        }
        const auto member = calledMethod(methodCall, resolveMethodCallReceiverClassName(methodCall));
        return member ? member->type : "";
    }

    std::optional<TypeInferenceEngine::DeclaredMember> TypeInferenceEngine::calledMethod(
        ast::MethodCallNode* methodCall, const std::string& receiver) const
    {
        const auto* metadata = receiver.empty() ? nullptr : findInstanceMethodMetadata(receiver, methodCall);
        const bool typeArgumentsFit = metadata &&
            (!methodCall->hasGenericTypeArguments() ||
             metadata->genericTypeParameters.size() == methodCall->getGenericTypeArguments().size());
        if (typeArgumentsFit && !metadata->returnType.empty()) {
            DeclaredMember member{metadata->returnType, metadataOwnerClassName(metadata),
                                  metadata->genericTypeParameters, metadata->genericTypeParameterBounds};
            for (size_t i = 1; i < metadata->parameterTypes.size(); ++i) {
                member.parameterTypes.push_back(withNull(
                    metadata->parameterTypes[i], i < metadata->parameterNullable.size() && metadata->parameterNullable[i]));
            }
            return member;
        }
        const auto method = resolveEnvironmentMethodCall(methodCall);
        if (!method) {
            return calledInterfaceMethod(*methodCall, receiver);
        }
        return declaredMethod(*method, methodOwnerClassName(receiver, method));
    }

    TypeInferenceEngine::DeclaredMember TypeInferenceEngine::declaredMethod(
        const runtimeTypes::klass::MethodDefinition& method, std::string owner)
    {
        const auto returnType = method.getUnifiedReturnType();
        DeclaredMember member{
            withNull(returnType ? returnType->toString()
                                : ::types::TypeConversionUtils::getTypeDisplayName(method.getReturnType()),
                     method.isReturnNullable()),
            std::move(owner), {}};
        registration::recordTypeParameters(method.getGenericTypeParameters(), member.typeParameters,
                                           member.typeParameterBounds);
        const auto& parameters = method.getUnifiedParameters();
        for (size_t i = 0; i < parameters.size(); ++i) {
            const auto& type = parameters[i].second;
            member.parameterTypes.push_back(type ? withNull(type->toString(), method.isParameterNullable(i)) : "");
        }
        return member;
    }

    // MYT-608: a unified type drops the `?` it is declared with.
    std::string TypeInferenceEngine::withNull(std::string type, bool isNullable)
    {
        return isNullable && !::types::TypeConversionUtils::isNullableType(type) ? type + "?" : type;
    }

    std::string TypeInferenceEngine::methodCallReturnType(ast::MethodCallNode* methodCall) const
    {
        if (GetClassIntrinsic::isGetClassCall(*methodCall)) {
            return GetClassIntrinsic::RESULT_CLASS;  // MYT-547: for every receiver, with or without lib/Object.mt
        }
        if (resolvedTypes) {
            // As inferFunctionCallClassName: what the call was compiled with.
            if (const auto compiled = resolvedTypes->find(methodCall); compiled != resolvedTypes->end()) {
                return compiled->second;
            }
        }
        const std::string receiver = resolveMethodCallReceiverClassName(methodCall);
        const auto member = calledMethod(methodCall, receiver);
        return member
            ? typeSeenByCaller(*member, receiver, typeArgumentsOf(methodCall, *member, receiver)).value_or("") : "";
    }

    TypeInferenceEngine::ArrayShape TypeInferenceEngine::staticArrayShape(ast::ASTNode* expr) const
    {
        std::string typeName = inferExpressionClassName(expr);
        if (typeName.empty()) {
            if (auto* methodCall = ast::nodes::classes::methodCallOf(expr)) {
                typeName = declaredMethodCallReturnType(methodCall);
            }
        }
        typeName = ::types::TypeConversionUtils::stripNullable(typeName);
        if (typeName.empty()) {
            return ArrayShape::Unknown;
        }
        // The spellings valueTypeOfName takes for an array, and the
        // legacy `array` keyword.
        if (::types::TypeConversionUtils::hasArraySuffix(typeName) || typeName.rfind("Array<", 0) == 0 ||
            typeName == "Array" || typeName == "array") {
            return ArrayShape::Array;
        }
        const std::string baseName = ::types::TypeConversionUtils::extractBaseTypeName(typeName);
        if (baseName != "Object" && (environment->findClass(baseName) || environment->findInterface(baseName))) {
            return ArrayShape::NotArray;
        }
        return ArrayShape::Unknown;
    }

    value::ValueType TypeInferenceEngine::inferMethodCallType(ast::MethodCallNode* methodCall) const
    {
        return valueTypeOfName(methodCallReturnType(methodCall));
    }

    std::string TypeInferenceEngine::resolveMethodCallReceiverClassName(ast::MethodCallNode* methodCall) const
    {
        if (!methodCall)
        {
            return "";
        }

        auto* objectNode = methodCall->getObject();
        if (methodCall->getIsStaticCall())
        {
            if (auto* varNode = dynamic_cast<ast::VariableNode*>(objectNode))
            {
                std::string className = varNode->getName();
                if (className == "this" && currentClassNode)
                {
                    return currentClassNode->getClassName();
                }
                return className;
            }
        }

        if (auto* varNode = dynamic_cast<ast::VariableNode*>(objectNode))
        {
            if (varNode->getName() == "this" && currentClassNode && inInstanceMethod)
            {
                const std::string own = withOwnTypeArguments(currentClassNode->getClassName());
                return environment ? ObjectEqualsFallback::receiverTypeOf(*environment, *this, own,
                                                                          methodCall->getMethodName(),
                                                                          methodCall->getArguments())
                                   : own;
            }
        }

        // MYT-723, MYT-724: Object, for its methods on an interface, array or
        // promise receiver.
        if (!environment)
        {
            return inferExpressionClassName(objectNode);
        }
        std::string receiverType = inferExpressionClassName(objectNode);
        if (receiverType.empty())
        {
            // `"ab".length()` is the box's method, as the call is emitted.
            receiverType = boxOfPrimitive(inferExpressionType(objectNode));
        }
        receiverType = receiverByBound(receiverType, *methodCall);
        receiverType = ObjectMethodFallback::receiverTypeOf(*environment, receiverType, methodCall->getMethodName(),
                                                            methodCall->getArgumentCount());
        return ObjectEqualsFallback::receiverTypeOf(*environment, *this, receiverType, methodCall->getMethodName(),
                                                    methodCall->getArguments());
    }

    std::string TypeInferenceEngine::inferMethodCallClassName(ast::MethodCallNode* methodCall) const
    {
        const std::string name = ::types::TypeConversionUtils::stripNullable(methodCallReturnType(methodCall));
        const value::ValueType type = valueTypeOfName(name);
        const bool hasClass = type == value::ValueType::OBJECT || type == value::ValueType::ARRAY;
        return hasClass && name != "object" ? name : "";
    }
}
