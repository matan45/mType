#include "TypeInferenceEngine.hpp"
#include "UnqualifiedCallTarget.hpp"
#include "GetClassIntrinsic.hpp"
#include "BoxOperatorPlan.hpp"
#include "ObjectEqualsFallback.hpp"
#include "ObjectMethodFallback.hpp"
#include "../../../ast/GenericType.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"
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
        return UnqualifiedCallTarget::inheritedCall(currentClassNode, inInstanceMethod, *environment, *funcCall);
    }

    value::ValueType TypeInferenceEngine::inferFunctionCallType(ast::FunctionCallNode* funcCall) const
    {
        if (auto* onThis = callOnThis(funcCall)) {
            return inferMethodCallType(onThis);
        }
        const auto* funcMetadata = findCallMetadata(funcCall);
        if (isUnboundGenericReturn(funcMetadata)) {
            // `T` returned by `id<Apple>(x)` is an Apple; unknown until the
            // call is compiled when its type arguments are inferred.
            const std::string bound = inferFunctionCallClassName(funcCall);
            return bound.empty() ? value::ValueType::VOID : classifyReturnTypeName(bound);
        }
        if (funcMetadata && !funcMetadata->returnType.empty()) {
            const std::string& returnType = funcMetadata->returnType;
            if (returnType == "int") return value::ValueType::INT;
            if (returnType == "float") return value::ValueType::FLOAT;
            if (returnType == "string") return value::ValueType::STRING;
            if (returnType == "bool") return value::ValueType::BOOL;
            if (returnType == "void") return value::ValueType::VOID;
            if (::types::TypeConversionUtils::hasArraySuffix(returnType) ||
                returnType.find("Array<") == 0) {
                return value::ValueType::ARRAY;
            }
            return value::ValueType::OBJECT;
        }
        return value::ValueType::VOID;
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
        if (GetClassIntrinsic::isGetClassCall(*methodCall)) {
            return GetClassIntrinsic::RESULT_CLASS;  // MYT-547: every receiver
        }
        const std::string className = resolveMethodCallReceiverClassName(methodCall);
        if (!className.empty()) {
            const auto* metadata = findInstanceMethodMetadata(className, methodCall);
            if (metadata && !metadata->returnType.empty()) {
                return metadata->returnType;
            }
        }
        if (auto methodDef = resolveEnvironmentMethodCall(methodCall)) {
            return getMethodDefinitionReturnTypeName(methodDef, methodCall);
        }
        if (!className.empty()) {
            if (auto interfaceReturn = interfaceMethodReturnTypeName(className, methodCall)) {
                return *interfaceReturn;
            }
        }
        return "";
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
        // The spellings classifyReturnTypeName takes for an array, and the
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
        if (GetClassIntrinsic::isGetClassCall(*methodCall))
        {
            return value::ValueType::OBJECT;  // MYT-547: a Class, for every receiver
        }
        std::string className = resolveMethodCallReceiverClassName(methodCall);
        if (!className.empty()) {
            const auto* funcMetadata = findInstanceMethodMetadata(className, methodCall);

            bool genericArityMatches = funcMetadata &&
                (!methodCall->hasGenericTypeArguments() ||
                 funcMetadata->genericTypeParameters.size() == methodCall->getGenericTypeArguments().size());

            if (funcMetadata && genericArityMatches && !funcMetadata->returnType.empty()) {
                std::string returnType = applyReceiverTypeArguments(
                    applyGenericMethodReturnSubstitutions(
                        funcMetadata->returnType,
                        methodCall,
                        funcMetadata->genericTypeParameters),
                    className, metadataOwnerClassName(funcMetadata));
                if (isUnresolvedGenericReturnTypeName(returnType) ||
                    isReceiverTypeParameterName(returnType, className))
                {
                    return value::ValueType::VOID;
                }
                return classifyReturnTypeName(returnType);
            }
        }

        auto methodDef = resolveEnvironmentMethodCall(methodCall);
        if (methodDef)
        {
            // MYT-603: seen through the receiver, as in inferMethodCallClassName.
            std::string returnType = applyReceiverTypeArguments(
                getMethodDefinitionReturnTypeName(methodDef, methodCall),
                className, methodOwnerClassName(className, methodDef));
            if (isUnresolvedGenericReturnTypeName(returnType) || isReceiverTypeParameterName(returnType, className))
            {
                return value::ValueType::VOID;
            }
            return classifyReturnTypeName(returnType);
        }

        // MYT-603: an interface receiver, as in inferMethodCallClassName.
        if (!className.empty())
        {
            if (auto interfaceReturn = interfaceMethodReturnTypeName(className, methodCall))
            {
                return classifyReturnTypeName(*interfaceReturn);
            }
        }

        return value::ValueType::VOID;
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
                const std::string own = currentClassNode->getClassName();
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
        receiverType = ObjectMethodFallback::receiverTypeOf(*environment, receiverType, methodCall->getMethodName(),
                                                            methodCall->getArgumentCount());
        return ObjectEqualsFallback::receiverTypeOf(*environment, *this, receiverType, methodCall->getMethodName(),
                                                    methodCall->getArguments());
    }

    std::string TypeInferenceEngine::inferMethodCallClassName(ast::MethodCallNode* methodCall) const
    {
        if (GetClassIntrinsic::isGetClassCall(*methodCall)) {
            return GetClassIntrinsic::RESULT_CLASS;  // MYT-547: with or without lib/Object.mt
        }
        std::string className = resolveMethodCallReceiverClassName(methodCall);
        if (className.empty()) {
            return "";
        }

        const auto* funcMetadata = findInstanceMethodMetadata(className, methodCall);

        // Generic methods: substitute call-site type arguments into the return
        // type, anywhere in it ("T", "T[]", "Bx<T[]>" - MYT-600).
        if (methodCall->hasGenericTypeArguments() && funcMetadata && !funcMetadata->genericTypeParameters.empty())
        {
            if (auto substituted = substituteCallTypeArguments(
                    funcMetadata->returnType, funcMetadata->genericTypeParameters,
                    methodCall->getGenericTypeArguments()))
            {
                // MYT-603: "T?" substitutes to "Num?"; the class is "Num".
                // The receiver's class parameters are substituted too.
                return ::types::TypeConversionUtils::stripNullable(applyReceiverTypeArguments(
                    *substituted, className, metadataOwnerClassName(funcMetadata)));
            }
        }

        bool genericArityMatches = funcMetadata &&
            (!methodCall->hasGenericTypeArguments() ||
             funcMetadata->genericTypeParameters.size() == methodCall->getGenericTypeArguments().size());

        if (funcMetadata && genericArityMatches && !funcMetadata->returnType.empty()) {
            std::string returnType = applyReceiverTypeArguments(
                applyGenericMethodReturnSubstitutions(
                    funcMetadata->returnType,
                    methodCall,
                    funcMetadata->genericTypeParameters),
                className, metadataOwnerClassName(funcMetadata));
            if (isUnresolvedGenericReturnTypeName(returnType) ||
                isReceiverTypeParameterName(returnType, className)) {
                return "";
            }
            value::ValueType classifiedType = classifyReturnTypeName(returnType);
            std::string resolvedReturnType = ::types::TypeConversionUtils::stripNullable(resolveGenericType(returnType));
            if ((classifiedType == value::ValueType::OBJECT || classifiedType == value::ValueType::ARRAY) &&
                resolvedReturnType != "object") {
                return resolvedReturnType;
            }
        }

        auto methodDef = resolveEnvironmentMethodCall(methodCall);
        if (methodDef) {
            // MYT-603: seen through the receiver ("T" on a Bx<Num> is "Num").
            std::string returnType = applyReceiverTypeArguments(
                getMethodDefinitionReturnTypeName(methodDef, methodCall),
                className, methodOwnerClassName(className, methodDef));
            // MYT-534: a return typed by the receiver's own (or an ancestor's)
            // type parameter is unknown here, whatever the parameter's spelling.
            if (isUnresolvedGenericReturnTypeName(returnType) ||
                isReceiverTypeParameterName(returnType, className)) {
                return "";
            }
            value::ValueType classifiedType = classifyReturnTypeName(returnType);
            std::string resolvedReturnType = ::types::TypeConversionUtils::stripNullable(resolveGenericType(returnType));
            if ((classifiedType == value::ValueType::OBJECT || classifiedType == value::ValueType::ARRAY) &&
                resolvedReturnType != "object") {
                return resolvedReturnType;
            }
        }

        // MYT-603: an interface receiver (`List<Num> l; l.get(0)`).
        if (auto interfaceReturn = interfaceMethodReturnTypeName(className, methodCall)) {
            value::ValueType classifiedType = classifyReturnTypeName(*interfaceReturn);
            std::string resolvedReturnType = ::types::TypeConversionUtils::stripNullable(*interfaceReturn);
            if (classifiedType == value::ValueType::OBJECT || classifiedType == value::ValueType::ARRAY) {
                return resolvedReturnType;
            }
        }

        return "";
    }
}
