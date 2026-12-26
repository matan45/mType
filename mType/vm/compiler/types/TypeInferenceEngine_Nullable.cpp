#include "TypeInferenceEngine.hpp"
#include <algorithm>
#include "NullFactKey.hpp"
#include "NullFlowPreview.hpp"
#include "NullableSpelling.hpp"
#include "GetClassIntrinsic.hpp"
#include "../overload/StaticMemberOwner.hpp"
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

        // `S::f`, which used to count as never null.
        if (const size_t scope = varName.rfind("::"); scope != std::string::npos)
        {
            const std::string className = varName.substr(0, scope);
            const auto classDef = environment ? environment->findClass(className) : nullptr;
            return classDef && fieldNullable(classDef, className, varName.substr(scope + 2));
        }

        return globalRegistry.exists(varName) && globalRegistry.isNullable(varName);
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

        const std::string receiver = resolveMethodCallReceiverClassName(methodCall);
        if (receiver.empty())
        {
            return false;
        }
        if (const auto method = calledMethod(methodCall, receiver))
        {
            return memberTypeNullable(*method, receiver, typeArgumentsOf(methodCall, *method, receiver));
        }
        return interfaceMethodReturnNullable(receiver, methodCall).value_or(false);
    }

    bool TypeInferenceEngine::memberTypeNullable(const DeclaredMember& member, const std::string& receiverType,
                                                 const std::vector<std::string>& typeArguments) const
    {
        return ::types::TypeConversionUtils::isNullableType(
            typeSeenByCaller(member, receiverType, typeArguments).value_or(member.type));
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
               memberTypeNullable({field->getUnifiedType()->toString(), owner->getName(), {}}, receiverType);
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
        std::unordered_set<std::string> seen;
        for (size_t i = 0; i < pending.size(); ++i)
        {
            auto interfaceDef = seen.insert(pending[i]).second ? environment->findInterface(pending[i]) : nullptr;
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
                    return memberTypeNullable({signature.returnType->toString(), interfaceDef->getName(),
                                               namesOf(signature.genericParameters)},
                                              interfaceName, methodCall->getGenericTypeArguments());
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
        if (root == "super")
        {
            return canonicalSuperKey(key);
        }
        if (root == "this")
        {
            return key == root ? key : fieldNullKey(key.substr(root.size() + 1));
        }
        if (root.find("::") != std::string::npos && environment)
        {
            return overload::StaticMemberOwner::qualifiedStaticField(*environment, root) + key.substr(root.size());
        }
        // MYT-749: a variable that hides another of its name is another key.
        if (const auto* local = variableTracker.findLocalByName(root))
        {
            return root + "#" + std::to_string(local->declaration) + key.substr(root.size());
        }
        return currentClassFieldNullable(root) ? fieldNullKey(key) : key;
    }

    std::string TypeInferenceEngine::fieldNullKey(const std::string& path) const
    {
        const std::string name = path.substr(0, path.find('.'));
        const auto classDef = currentClassNode && environment
            ? environment->findClass(currentClassNode->getClassName()) : nullptr;
        const auto field = classDef ? classDef->getFieldInHierarchy(name) : nullptr;
        return field && field->isStatic()
            ? overload::StaticMemberOwner::qualifiedStaticField(*environment, classDef->getName() + "::" + name) +
                  path.substr(name.size())
            : "this." + path;
    }

    bool TypeInferenceEngine::inferFunctionCallNullable(ast::FunctionCallNode* funcCall) const
    {
        if (auto* onThis = callOnThis(funcCall))
        {
            return inferMethodCallNullable(onThis);
        }
        const auto* funcMeta = findCallMetadata(funcCall);
        if (!funcMeta || funcMeta->returnType.empty())
        {
            return false;
        }
        // `T` returned by `id<Apple?>(x)` is an `Apple?`, by `first(a)` with an
        // `Int?[] a` an `Int?`.
        return memberTypeNullable({funcMeta->returnType, "", funcMeta->genericTypeParameters}, "",
                                  typeArgumentsOf(funcCall, *funcMeta));
    }

    bool TypeInferenceEngine::mayHoldNull(const std::vector<std::unique_ptr<ast::ASTNode>>& elements) const
    {
        NullFlowPreview flow(nullNarrowingTracker, *this);
        return std::any_of(elements.begin(), elements.end(), [&](const auto& element) {
            const bool mayBeNull = inferExpressionNullable(element.get());
            flow.evaluate(element.get());
            return mayBeNull;
        });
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

    bool TypeInferenceEngine::inferCallNullable(ast::ASTNode* call) const
    {
        // Once per outermost inference: finding an overload asks for the
        // arguments again.
        if (const auto known = callNullableMemo.find(call); known != callNullableMemo.end())
        {
            return known->second;
        }
        auto* funcCall = dynamic_cast<ast::FunctionCallNode*>(call);
        const bool nullable = funcCall ? inferFunctionCallNullable(funcCall)
                                       : inferMethodCallNullable(ast::nodes::classes::methodCallOf(call));
        callNullableMemo.emplace(call, nullable);
        return nullable;
    }

    bool TypeInferenceEngine::inferExpressionNullable(ast::ASTNode* node) const
    {
        if (!node) return false;
        if (const auto kept = keptNullness.find(node); kept != keptNullness.end()) return kept->second.mayBeNull;
        InferenceScope scope(*this);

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

        if (auto* superField = dynamic_cast<ast::SuperMemberAccessNode*>(node))
        {
            return inferSuperFieldNullable(superField);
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

        if (dynamic_cast<ast::FunctionCallNode*>(node) || ast::nodes::classes::methodCallOf(node))
        {
            return inferCallNullable(node);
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

        if (auto* element = dynamic_cast<ast::nodes::expressions::IndexAccessNode*>(node))
        {
            // MYT-749: an element of an `Int?[]`.
            const std::string array = inferExpressionClassName(element->getCollection());
            return ::types::TypeConversionUtils::hasArraySuffix(array) &&
                   ::types::TypeConversionUtils::isNullableType(::types::TypeConversionUtils::peelArrayDimension(array));
        }

        return inferAssignmentNullable(node);
    }
}
