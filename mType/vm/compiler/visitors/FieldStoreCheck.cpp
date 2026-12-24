#include "FieldStoreCheck.hpp"
#include "NullableValueCheck.hpp"
#include "VoidValueCheck.hpp"
#include <cstddef>
#include <unordered_map>
#include "ArrayLiteralRetype.hpp"
#include "BoxUnboxing.hpp"
#include "ExpectedTypeScope.hpp"
#include "GenericScopeHelper.hpp"
#include "NumericWidening.hpp"
#include "../../../ast/nodes/expressions/ArrayLiteralNode.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../errors/AccessViolationException.hpp"
#include "../../../errors/TypeException.hpp"
#include "../types/SupertypeProjector.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

namespace vm::compiler::visitors
{
    FieldStoreCheck::FieldStoreCheck(CompilerContext& context)
        : ctx(context)
    {
    }

    void FieldStoreCheck::checkStore(const std::string& receiverType,
                                     const std::string& fieldName,
                                     ast::ASTNode* value,
                                     const ast::SourceLocation& location) const
    {
        VoidValueCheck::requireValue(ctx, value);  // MYT-612
        validateStore(receiverType, fieldName, value, location);
        emitUnboxing(receiverType, fieldName, value);  // MYT-649
        emitWidening(receiverType, fieldName, value);
    }

    void FieldStoreCheck::checkFinal(const std::string& receiverType,
                                     const std::string& fieldName,
                                     bool throughThis,
                                     const ast::SourceLocation& location) const
    {
        if (receiverType.empty())
        {
            return;
        }
        const std::string receiver = ::types::TypeConversionUtils::stripNullable(receiverType);
        auto receiverClass = ctx.env->findClass(::types::TypeConversionUtils::extractBaseTypeName(receiver));
        ClassPtr owner = receiverClass ? receiverClass->getFieldOwnerInHierarchy(fieldName, receiverClass) : nullptr;
        auto field = owner ? owner->getField(fieldName) : nullptr;
        if (!field || !field->isFinal() || field->isStatic())
        {
            return;
        }
        const auto& frames = ctx.functionFrameManager;
        const bool inOwnersConstructor = frames.isInFunction() && frames.currentFrame().isConstructor &&
                                         ctx.currentClassNode &&
                                         ctx.currentClassNode->getClassName() == owner->getName();
        if (throughThis && inOwnersConstructor)
        {
            return;
        }
        const std::string what = "Cannot assign to final field '" + fieldName + "' of class '" + owner->getName() + "'";
        throw errors::TypeException(
            inOwnersConstructor ? what + " of another object: a constructor assigns final fields through 'this' only"
                                : what + " outside a constructor of '" + owner->getName() + "'",
            location);
    }

    void FieldStoreCheck::checkStaticAccessFromGlobalScope(const std::string& className,
                                                           const std::string& fieldName,
                                                           const ast::SourceLocation& location) const
    {
        if (ctx.currentClassNode)
        {
            return;
        }
        auto named = ctx.env->findClass(::types::TypeConversionUtils::extractBaseTypeName(className));
        ClassPtr owner = named ? named->getFieldOwnerInHierarchy(fieldName, named) : nullptr;
        auto field = owner ? owner->getField(fieldName) : nullptr;
        if (field && field->isStatic() && field->getAccessModifier() != ast::AccessModifier::PUBLIC)
        {
            throw errors::AccessViolationException(fieldName, "field", field->getAccessModifier(),
                                                   owner->getName(), "global scope", location);
        }
    }

    bool FieldStoreCheck::isThisReceiver(const ast::ASTNode* receiver)
    {
        const auto* variable = dynamic_cast<const ast::nodes::expressions::VariableNode*>(receiver);
        return variable && variable->getName() == "this";
    }

    void FieldStoreCheck::emitUnboxing(const std::string& receiverType,
                                       const std::string& fieldName,
                                       ast::ASTNode* value) const
    {
        if (!value || receiverType.empty())
        {
            return;
        }
        if (auto target = resolveField(receiverType, fieldName))
        {
            BoxUnboxing::unboxTo(ctx, target->type, value);
        }
    }

    void FieldStoreCheck::emitWidening(const std::string& receiverType,
                                       const std::string& fieldName,
                                       ast::ASTNode* value) const
    {
        if (!value || receiverType.empty())
        {
            return;
        }
        if (auto target = resolveField(receiverType, fieldName))
        {
            NumericWidening::widenTo(ctx, target->type, value);
        }
    }

    std::string FieldStoreCheck::fieldTypeName(const std::string& receiverType,
                                               const std::string& fieldName) const
    {
        if (receiverType.empty())
        {
            return "";
        }
        auto target = resolveField(receiverType, fieldName);
        return target ? target->typeName : "";
    }

    types::ExpectedTypeContext FieldStoreCheck::literalContext(const std::string& receiverType,
                                                               const std::string& fieldName,
                                                               ast::ASTNode* value) const
    {
        if (!dynamic_cast<ast::nodes::expressions::ArrayLiteralNode*>(value) &&
            !dynamic_cast<ast::nodes::expressions::LambdaNode*>(value))
        {
            return types::ExpectedTypeContext::none();
        }
        return ExpectedTypeScope::forOwnTarget(ctx, value, fieldTypeName(receiverType, fieldName));
    }

    void FieldStoreCheck::validateStore(const std::string& receiverType,
                                        const std::string& fieldName,
                                        ast::ASTNode* value,
                                        const ast::SourceLocation& location) const
    {
        if (!value || receiverType.empty())
        {
            return;
        }
        auto target = resolveField(receiverType, fieldName);
        if (!target)
        {
            return;
        }
        // MYT-604: before the type-parameter skip, so `Node<T> next = null`
        // is checked too.
        if (target->type == value::ValueType::OBJECT && ctx.typeInference.isEffectivelyNullLiteral(value))
        {
            ctx.typeValidator.validateAssignment(target->type, target->typeName,
                                                 value::ValueType::NULL_TYPE, "",
                                                 /*isNullValue*/ true, location,
                                                 /*isNullableTarget*/ acceptsNull(*target));
            return;
        }
        validateStoredClass(*target, value, location);
        // MYT-624: a nullable value into a field declared without `?`. Not
        // subject to the type-parameter skips of the class check (like the
        // literal null above), and after it, so a value of the wrong class
        // is reported as that.
        if (!acceptsNull(*target))
        {
            NullableValueCheck::requireNonNull(ctx, value, target->typeName, location);
        }
    }

    void FieldStoreCheck::validateStoredClass(const FieldTarget& target, ast::ASTNode* value,
                                              const ast::SourceLocation& location) const
    {
        if (mentionsTypeParameter(target.typeName, target.owner))
        {
            return;
        }

        value::ValueType valueType = ctx.typeInference.inferExpressionType(value);
        if (valueType == value::ValueType::VOID)
        {
            return; // unknown value type
        }
        std::string valueClassName = ctx.typeInference.inferExpressionClassName(value);
        // MYT-649: a type-parameter value is unchecked only for a class or
        // array field; into a primitive field (`string s = this.t`) it is an
        // object that is not a box, and is rejected.
        const bool referenceTarget = target.type == value::ValueType::OBJECT ||
                                     target.type == value::ValueType::ARRAY;
        if (referenceTarget && mentionsTypeParameter(valueClassName, target.owner))
        {
            return;
        }

        valueClassName = retypeArrayLiteralForTarget(ctx, value, target.typeName,
                                                     valueClassName, location);
        ctx.typeValidator.validateAssignment(target.type, target.typeName,
                                             valueType, valueClassName,
                                             ctx.typeInference.isEffectivelyNullLiteral(value),
                                             location, /*isNullableTarget*/ true);
    }

    std::optional<FieldStoreCheck::FieldTarget> FieldStoreCheck::resolveField(
        const std::string& receiverType,
        const std::string& fieldName) const
    {
        const std::string receiver = ::types::TypeConversionUtils::stripNullable(receiverType);
        auto receiverClass = ctx.env->findClass(::types::TypeConversionUtils::extractBaseTypeName(receiver));
        if (!receiverClass)
        {
            return std::nullopt;
        }
        ClassPtr owner = receiverClass->getFieldOwnerInHierarchy(fieldName, receiverClass);
        auto field = owner ? owner->getField(fieldName) : nullptr;
        if (!field || !field->getUnifiedType())
        {
            return std::nullopt;
        }

        const std::string declaredName = ::types::TypeConversionUtils::stripNullable(
            field->getUnifiedType()->toCanonicalString());
        const std::string bound = substituteOwnerParameters(receiver, owner, declaredName);
        const std::string declared = ::types::TypeConversionUtils::stripNullable(bound);
        // The value type comes from the declared name: a field loaded from
        // library (.mtcLib) metadata can report OBJECT for an `int` field.
        // Arrays and classes are OBJECT here; validateAssignment recognizes
        // arrays by their `[]` suffix.
        const value::ValueType type = ::types::TypeConversionUtils::stringToValueType(declared);
        if (type == value::ValueType::VOID)
        {
            return std::nullopt;
        }
        return FieldTarget{type, declared, owner, declaredName, field->getDeclaredNullability(),
                           ::types::TypeConversionUtils::isNullableType(bound)};
    }

    bool FieldStoreCheck::acceptsNull(const FieldTarget& target) const
    {
        if (target.nullability != runtimeTypes::klass::FieldNullability::NonNull || target.boundNullable)
        {
            return true; // declared `?`, bound to `X?`, or declaration unknown
        }
        // MYT-280: `T item` may hold null when T may be instantiated nullable.
        // MYT-735: not where the receiver binds T, as `Box<Num>` does.
        if (typeParamNullability(target.owner->getGenericParameters(), target.declaredName) != 1)
        {
            return false;
        }
        return isTypeParamInScope(ctx, target.typeName) ? typeParamInScopeMayBeNullable(ctx, target.typeName)
                                                        : target.typeName == target.declaredName;
    }

    std::string FieldStoreCheck::substituteOwnerParameters(const std::string& receiverType,
                                                           const ClassPtr& owner,
                                                           const std::string& declaredType) const
    {
        if (owner->getGenericParameters().empty())
        {
            return declaredType;
        }
        // View the receiver as the owning class (Child -> Base<Num>) and bind
        // the owner's parameters to that view's arguments.
        auto bindings = types::SupertypeProjector(*ctx.env).ownerBindings(receiverType, owner->getName());
        if (!bindings)
        {
            return declaredType; // raw `this` / raw receiver: stays unsubstituted
        }
        return ::types::TypeSubstitutionService().resolveGenericType(declaredType, *bindings);
    }

    bool FieldStoreCheck::mentionsTypeParameter(const std::string& typeName, const ClassPtr& owner) const
    {
        for (const auto& token : ::types::TypeConversionUtils::typeIdentifiers(typeName))
        {
            const bool leaked = ::types::TypeConversionUtils::isGenericTypeParameter(token) &&
                                !ctx.env->findClass(token) && !ctx.env->findInterface(token);
            if (leaked || isTypeParamInScope(ctx, token))
            {
                return true;
            }
            for (auto cls = owner; cls; cls = cls->getParentClass())
            {
                if (cls->hasGenericParameter(token))
                {
                    return true;
                }
            }
        }
        return false;
    }
}
