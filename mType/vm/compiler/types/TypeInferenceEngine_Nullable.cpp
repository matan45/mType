#include "TypeInferenceEngine.hpp"
#include "DeclaredParent.hpp"
#include "NullConditionFacts.hpp"
#include "NullFactKey.hpp"
#include "NullableSpelling.hpp"
#include "GetClassIntrinsic.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"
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
#include "../../../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../ast/nodes/classes/NewNode.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../../ast/nodes/classes/SuperMethodCallNode.hpp"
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

        const std::string className = resolveMethodCallReceiverClassName(methodCall);
        if (className.empty())
        {
            return false;
        }
        const auto* funcMeta = nullableOverloadMetadata(className + "::" + methodCall->getMethodName());
        if (funcMeta && !funcMeta->returnType.empty())
        {
            return memberTypeNullable(
                applyGenericMethodReturnSubstitutions(funcMeta->returnType, methodCall, funcMeta->genericTypeParameters),
                className, metadataOwnerClassName(funcMeta));
        }
        if (auto methodDef = resolveEnvironmentMethodCall(methodCall))
        {
            const std::string ownerClass = methodOwnerClassName(className, methodDef);
            return methodResultNullable(*methodDef, className, ownerClass) ||
                   memberTypeNullable(getMethodDefinitionReturnTypeName(methodDef, methodCall), className, ownerClass);
        }
        return interfaceMethodReturnNullable(className, methodCall).value_or(false);
    }

    const bytecode::BytecodeProgram::FunctionMetadata* TypeInferenceEngine::nullableOverloadMetadata(
        const std::string& qualifiedName) const
    {
        if (const auto* exact = program.getFunction(qualifiedName))
        {
            return exact;
        }
        // Overload prefix-match: conservative — if any overload returns
        // nullable, treat the whole call as potentially-nullable.
        const bytecode::BytecodeProgram::FunctionMetadata* found = nullptr;
        const std::string prefix = qualifiedName + "/";
        for (const auto& [name, metadata] : program.getFunctions())
        {
            if (name.find(prefix) != 0)
            {
                continue;
            }
            if (!found || (!::types::TypeConversionUtils::isNullableType(found->returnType) &&
                           ::types::TypeConversionUtils::isNullableType(metadata.returnType)))
            {
                found = &metadata;
            }
        }
        return found;
    }

    bool TypeInferenceEngine::memberTypeNullable(const std::string& declaredType, const std::string& receiverType,
                                                 const std::string& ownerClass) const
    {
        return ::types::TypeConversionUtils::isNullableType(
            applyReceiverTypeArguments(declaredType, receiverType, ownerClass));
    }

    bool TypeInferenceEngine::methodResultNullable(const runtimeTypes::klass::MethodDefinition& method,
                                                   const std::string& receiverType,
                                                   const std::string& ownerClass) const
    {
        // MYT-608: the declared `?`, kept at registration whatever the
        // compile order (the unified return type drops it).
        if (method.isReturnNullable())
        {
            return true;
        }
        const auto returnType = method.getUnifiedReturnType();
        return returnType &&
               (returnType->isNullable() || memberTypeNullable(returnType->toString(), receiverType, ownerClass));
    }

    bool TypeInferenceEngine::fieldNullable(const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
                                            const std::string& receiverType, const std::string& fieldName) const
    {
        auto owner = classDef->getFieldOwnerInHierarchy(fieldName, classDef);
        auto field = owner ? owner->getField(fieldName) : nullptr;
        if (!field)
        {
            return false;
        }
        // MYT-608: the field's declared `?` (own or inherited); the unified
        // field type drops it. Unknown (loaded from metadata) reads as non-null.
        if (field->getDeclaredNullability() == runtimeTypes::klass::FieldNullability::Nullable)
        {
            return true;
        }
        return field->getUnifiedType() &&
               memberTypeNullable(field->getUnifiedType()->toString(), receiverType, owner->getName());
    }

    bool TypeInferenceEngine::superMemberNullable(const ast::ASTNode* node) const
    {
        auto parent = currentClassNode && environment ? declaredParentClass(*environment, *currentClassNode) : nullptr;
        if (!parent)
        {
            return false;
        }
        const std::string self = currentClassNode->getClassName();
        if (const auto* access = dynamic_cast<const ast::SuperMemberAccessNode*>(node))
        {
            return fieldNullable(parent, self, access->getMemberName());
        }
        const auto* call = dynamic_cast<const ast::nodes::classes::SuperMethodCallNode*>(node);
        for (auto cls = parent; call && cls; cls = cls->getParentClass())
        {
            // The overload is not resolved here, so all of the arity must agree.
            bool found = false;
            for (const auto& method : cls->getAllInstanceMethodOverloads(call->getMethodName()))
            {
                if (method->getParameters().size() != call->getArgumentCount() + 1)
                {
                    continue;
                }
                if (!methodResultNullable(*method, self, cls->getName()))
                {
                    return false;
                }
                found = true;
            }
            if (found)
            {
                return true;
            }
        }
        return false;
    }

    bool TypeInferenceEngine::awaitedValueNullable(ast::ASTNode* promise) const
    {
        if (inferExpressionNullable(promise))
        {
            return true;
        }
        const auto promised = ::types::TypeSubstitutionService().extractTypeArguments(inferExpressionClassName(promise));
        return promised.size() == 1 && ::types::TypeConversionUtils::isNullableType(promised.front());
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
                    std::vector<std::string> typeParameters;
                    for (const auto& parameter : signature.genericParameters)
                    {
                        typeParameters.push_back(parameter.name);
                    }
                    return memberTypeNullable(
                        applyGenericMethodReturnSubstitutions(signature.returnType->toString(), methodCall,
                                                              typeParameters),
                        interfaceName, interfaceDef->getName());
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
                return fieldNullable(classDef, className, memberAccess->getMemberName());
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
        if (!classDef || !classDef->getFieldInHierarchy(name))
        {
            return std::nullopt;
        }
        return fieldNullable(classDef, currentClassNode->getClassName(), name);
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

    bool TypeInferenceEngine::inferFunctionCallNullable(ast::FunctionCallNode* funcCall) const
    {
        if (auto* onThis = callOnThis(funcCall))
        {
            return inferMethodCallNullable(onThis);
        }
        const auto* funcMeta = program.getFunction(callNameInContext(funcCall));
        if (!funcMeta || funcMeta->returnType.empty())
        {
            return false;
        }
        // `T` returned by `id<Apple?>(x)` is an `Apple?`.
        const auto bound = substituteCallTypeArguments(
            funcMeta->returnType, funcMeta->genericTypeParameters, funcCall->getGenericTypeArguments());
        return ::types::TypeConversionUtils::isNullableType(bound.value_or(funcMeta->returnType));
    }

    bool TypeInferenceEngine::inferCastNullable(ast::CastExpression* castExpr) const
    {
        const auto* target = castExpr->getTargetType();
        if (target && target->isNullable())
        {
            return true;
        }
        // `(int) null` is not a null: the cast itself fails.
        return !(target && NullableSpelling::isPrimitive(target->toString())) &&
               inferExpressionNullable(castExpr->getExpression());
    }

    bool TypeInferenceEngine::inferTernaryNullable(ast::nodes::expressions::TernaryExpNode* ternary) const
    {
        const NullConditionFacts facts = analyzeNullCondition(ternary->getCondition());
        const auto armNullable = [this](ast::ASTNode* arm, const std::vector<std::string>& nonNull) {
            if (!nullNarrowingTracker)
            {
                return inferExpressionNullable(arm);
            }
            ScopedNullNarrowing narrowing(*nullNarrowingTracker, nonNull);
            return inferExpressionNullable(arm);
        };
        return armNullable(ternary->getTrueExpression(), facts.whenTrueNonNull) ||
               armNullable(ternary->getFalseExpression(), facts.whenFalseNonNull);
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
            dynamic_cast<ast::ArrayLiteralNode*>(node))
        {
            return false;
        }

        if (dynamic_cast<ast::SuperMemberAccessNode*>(node) ||
            dynamic_cast<ast::nodes::classes::SuperMethodCallNode*>(node))
        {
            return superMemberNullable(node);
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

        if (auto* castExpr = dynamic_cast<ast::CastExpression*>(node))
        {
            return inferCastNullable(castExpr);
        }

        if (auto* ternary = dynamic_cast<ast::nodes::expressions::TernaryExpNode*>(node))
        {
            return inferTernaryNullable(ternary);
        }

        if (auto* funcCall = dynamic_cast<ast::FunctionCallNode*>(node))
        {
            return inferFunctionCallNullable(funcCall);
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
                return awaitedValueNullable(innerExpr);
            }
        }

        if (dynamic_cast<ast::nodes::expressions::IndexAccessNode*>(node))
        {
            return false;
        }

        return inferAssignmentNullable(node);
    }
}
