#include "TypeInferenceEngine.hpp"
#include "NullFactKey.hpp"
#include "GetClassIntrinsic.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../ast/nodes/expressions/IntegerNode.hpp"
#include "../../../ast/nodes/expressions/FloatNode.hpp"
#include "../../../ast/nodes/expressions/StringNode.hpp"
#include "../../../ast/nodes/expressions/BoolNode.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../ast/nodes/expressions/CastExpression.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/expressions/AwaitExpression.hpp"
#include "../../../ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../ast/nodes/expressions/ArrayLiteralNode.hpp"
#include "../../../ast/nodes/classes/NewNode.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"

namespace vm::compiler::types
{
    bool TypeInferenceEngine::inferVariableNullable(ast::VariableNode* varNode) const
    {
        const std::string& varName = varNode->getName();

        if (varName == "this")
        {
            return false;
        }

        if (nullNarrowingTracker && nullNarrowingTracker->isNarrowedNonNull(varName))
        {
            return false;
        }

        if (variableTracker.existsInFunction(varName))
        {
            return variableTracker.getLocalNullableByName(varName);
        }

        // MYT-608: a bare field name reads the field (as compileVariable
        // does, after locals); a check on it narrows `this.f` (canonicalNullKey).
        if (auto fieldNullable = currentClassFieldNullable(varName))
        {
            return *fieldNullable;
        }

        if (globalRegistry.exists(varName))
        {
            return globalRegistry.isNullable(varName);
        }

        return false;
    }

    bool TypeInferenceEngine::inferMethodCallNullable(ast::MethodCallNode* methodCall) const
    {
        // MYT-374: a safe-navigation call (obj?.method()) can short-circuit to
        // null, so its result is always nullable regardless of the method's
        // declared return type.
        if (methodCall->getIsSafe())
        {
            return true;
        }
        if (GetClassIntrinsic::isGetClassCall(*methodCall))
        {
            return false;  // MYT-547: every value has a Class
        }

        std::string className = resolveMethodCallReceiverClassName(methodCall);
        if (!className.empty())
        {
            std::string qualifiedName = className + "::" + methodCall->getMethodName();
            const auto* funcMeta = program.getFunction(qualifiedName);

            // Overload prefix-match: conservative — if any overload returns
            // nullable, treat the whole call as potentially-nullable.
            if (!funcMeta)
            {
                const auto& allFunctions = program.getFunctions();
                std::string prefix = qualifiedName + "/";
                for (const auto& [name, metadata] : allFunctions)
                {
                    if (name.find(prefix) == 0 || name == qualifiedName)
                    {
                        if (!funcMeta)
                        {
                            funcMeta = &metadata;
                        }
                        else if (!::types::TypeConversionUtils::isNullableType(funcMeta->returnType)
                                 && ::types::TypeConversionUtils::isNullableType(metadata.returnType))
                        {
                            funcMeta = &metadata;
                        }
                    }
                }
            }

            if (funcMeta && !funcMeta->returnType.empty())
            {
                return ::types::TypeConversionUtils::isNullableType(funcMeta->returnType);
            }
        }

        if (!className.empty())
        {
            auto methodDef = resolveEnvironmentMethodCall(methodCall);
            if (methodDef)
            {
                // MYT-608: the declared `?`, kept at registration whatever the
                // compile order (the unified return type drops it).
                if (methodDef->isReturnNullable())
                {
                    return true;
                }
                if (auto returnType = methodDef->getUnifiedReturnType())
                {
                    return returnType->isNullable();
                }
                return false;
            }
            if (auto signatureNullable = interfaceMethodReturnNullable(className, methodCall))
            {
                return *signatureNullable;
            }
        }

        return false;
    }

    std::optional<bool> TypeInferenceEngine::interfaceMethodReturnNullable(
        const std::string& interfaceName, ast::MethodCallNode* methodCall) const
    {
        if (!environment)
        {
            return std::nullopt;
        }
        // The interface and the ones it extends, nearest first.
        std::vector<std::string> pending{::types::TypeConversionUtils::extractBaseTypeName(
            ::types::TypeConversionUtils::stripNullable(interfaceName))};
        for (size_t i = 0; i < pending.size() && i < 64; ++i)
        {
            auto interfaceDef = environment->findInterface(pending[i]);
            if (!interfaceDef)
            {
                continue;
            }
            for (const auto& signature : interfaceDef->getMethodSignatures())
            {
                if (signature.name == methodCall->getMethodName() &&
                    signature.parameters.size() == methodCall->getArguments().size())
                {
                    if (signature.returnNullable || !signature.returnType)
                    {
                        return signature.returnNullable;
                    }
                    // MYT-499: `T last()` of a `Source<Apple?>` returns `Apple?`.
                    return ::types::TypeConversionUtils::isNullableType(applyReceiverTypeArguments(
                        signature.returnType->toString(), interfaceName, interfaceDef->getName()));
                }
            }
            for (const auto& parent : interfaceDef->getExtendedInterfaces())
            {
                pending.push_back(::types::TypeConversionUtils::extractBaseTypeName(parent));
            }
        }
        return std::nullopt;
    }

    bool TypeInferenceEngine::inferMemberAccessNullable(ast::MemberAccessNode* memberAccess) const
    {
        // MYT-374: a safe-navigation access (obj?.field) can short-circuit to
        // null, so its result is always nullable regardless of the field's
        // declared type.
        if (memberAccess->getIsSafe())
        {
            return true;
        }

        // MYT-608: a field path checked against null is non-null until it is assigned.
        if (nullNarrowingTracker)
        {
            if (auto key = NullFactKey::of(memberAccess); key && nullNarrowingTracker->isNarrowedNonNull(*key))
            {
                return false;
            }
        }
        std::string className = inferExpressionClassName(memberAccess->getObject());
        if (!className.empty() && environment)
        {
            auto classDef = environment->findClass(::types::TypeConversionUtils::extractBaseTypeName(
                ::types::TypeConversionUtils::stripNullable(className)));
            if (classDef)
            {
                // MYT-608: the field's declared `?` (own or inherited); the
                // unified field type drops it. Unknown (loaded from metadata)
                // reads as non-null.
                auto field = classDef->getFieldInHierarchy(memberAccess->getMemberName());
                return field &&
                       field->getDeclaredNullability() == runtimeTypes::klass::FieldNullability::Nullable;
            }
        }
        return false;
    }

    std::optional<bool> TypeInferenceEngine::currentClassFieldNullable(const std::string& name) const
    {
        if (!currentClassNode || !(inInstanceMethod || inStaticMethod) || !environment)
        {
            return std::nullopt;
        }
        auto classDef = environment->findClass(currentClassNode->getClassName());
        auto field = classDef ? classDef->getFieldInHierarchy(name) : nullptr;
        if (!field)
        {
            return std::nullopt;
        }
        return field->getDeclaredNullability() == runtimeTypes::klass::FieldNullability::Nullable;
    }

    std::string TypeInferenceEngine::canonicalNullKey(const std::string& key) const
    {
        const std::string root = key.substr(0, key.find('.'));
        if (root == "this" || variableTracker.existsInFunction(root) || !currentClassFieldNullable(root))
        {
            return key;
        }
        return "this." + key;
    }

    bool TypeInferenceEngine::inferExpressionNullable(ast::ASTNode* node) const
    {
        if (!node) return false;

        if (dynamic_cast<ast::NullNode*>(node))
        {
            return true;
        }

        if (dynamic_cast<ast::IntegerNode*>(node) ||
            dynamic_cast<ast::FloatNode*>(node) ||
            dynamic_cast<ast::StringNode*>(node) ||
            dynamic_cast<ast::BoolNode*>(node))
        {
            return false;
        }

        if (dynamic_cast<ast::NewNode*>(node) ||
            dynamic_cast<ast::LambdaNode*>(node) ||
            dynamic_cast<ast::ArrayLiteralNode*>(node) ||
            dynamic_cast<ast::SuperMemberAccessNode*>(node))
        {
            return false;
        }

        if (dynamic_cast<ast::BinaryOpNode*>(node) ||
            dynamic_cast<ast::UnaryOpNode*>(node))
        {
            return false;
        }

        if (auto* varNode = dynamic_cast<ast::VariableNode*>(node))
        {
            return inferVariableNullable(varNode);
        }

        // MYT-220: a cast cannot launder a literal null into a non-nullable
        // value; the literal-null path must always report nullable.
        if (auto* castExpr = dynamic_cast<ast::CastExpression*>(node))
        {
            if (isEffectivelyNullLiteral(castExpr->getExpression()))
            {
                return true;
            }
            if (castExpr->getTargetType())
            {
                return castExpr->getTargetType()->isNullable();
            }
            return false;
        }

        if (auto* funcCall = dynamic_cast<ast::FunctionCallNode*>(node))
        {
            if (auto* onThis = inheritedCall(funcCall))
            {
                return inferMethodCallNullable(onThis);
            }
            const std::string& funcName = funcCall->getFunctionName();
            const auto* funcMeta = program.getFunction(funcName);
            if (funcMeta && !funcMeta->returnType.empty())
            {
                return ::types::TypeConversionUtils::isNullableType(funcMeta->returnType);
            }
            return false;
        }

        if (auto* methodCall = dynamic_cast<ast::MethodCallNode*>(node))
        {
            return inferMethodCallNullable(methodCall);
        }

        if (auto* memberAccess = dynamic_cast<ast::MemberAccessNode*>(node))
        {
            return inferMemberAccessNullable(memberAccess);
        }

        if (auto* awaitExpr = dynamic_cast<ast::nodes::expressions::AwaitExpression*>(node))
        {
            auto* innerExpr = awaitExpr->getExpressionPtr();
            if (innerExpr)
            {
                return inferExpressionNullable(innerExpr);
            }
        }

        if (dynamic_cast<ast::nodes::expressions::IndexAccessNode*>(node))
        {
            return false;
        }

        return false;
    }
}
