#include "TypeInferenceEngine.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::types
{
    value::ValueType TypeInferenceEngine::inferFunctionCallType(ast::FunctionCallNode* funcCall) const
    {
        const auto* funcMetadata = findCallMetadata(
            callNameInContext(funcCall),
            funcCall->getArgumentCount(),
            funcCall->getArguments());
        if (isUnboundGenericReturn(funcMetadata)) {
            return value::ValueType::VOID;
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
            const auto* metadata = findCallMetadata(
                callNameInContext(funcCall), funcCall->getArgumentCount(), funcCall->getArguments());
            return metadata && metadata->returnType == "void";
        }
        if (auto* methodCall = dynamic_cast<ast::MethodCallNode*>(node)) {
            const std::string className = resolveMethodCallReceiverClassName(methodCall);
            const auto* metadata = className.empty() ? nullptr : findInstanceMethodMetadata(className, methodCall);
            return metadata && metadata->returnType == "void";
        }
        return false;
    }

    value::ValueType TypeInferenceEngine::inferMethodCallType(ast::MethodCallNode* methodCall) const
    {
        std::string className = resolveMethodCallReceiverClassName(methodCall);
        if (!className.empty()) {
            std::string methodName = className + "::" + methodCall->getMethodName();
            const auto* funcMetadata = findOverloadMetadata(
                methodName,
                methodCall->getArgumentCount(),
                methodCall->getArguments());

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
                if (isUnresolvedGenericReturnTypeName(returnType))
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
            if (isUnresolvedGenericReturnTypeName(returnType))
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
                return currentClassNode->getClassName();
            }
        }

        return inferExpressionClassName(objectNode);
    }
}
