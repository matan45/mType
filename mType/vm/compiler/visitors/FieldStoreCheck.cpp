#include "FieldStoreCheck.hpp"
#include "NullableValueCheck.hpp"
#include "VoidValueCheck.hpp"
#include <cstddef>
#include "ArrayLiteralRetype.hpp"
#include "BoxUnboxing.hpp"
#include "ConditionalBranches.hpp"
#include "ExpectedTypeScope.hpp"
#include "GenericScopeHelper.hpp"
#include "NumericWidening.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../errors/AccessViolationException.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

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
        emitConversion(receiverType, fieldName, value);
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

    void FieldStoreCheck::emitConversion(const std::string& receiverType,
                                         const std::string& fieldName,
                                         ast::ASTNode* value) const
    {
        if (!value || receiverType.empty())
        {
            return;
        }
        const auto target = resolveField(receiverType, fieldName);
        if (target && !BoxUnboxing::boxTo(ctx, target->typeName, value))
        {
            BoxUnboxing::unboxTo(ctx, target->type, value);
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

    types::ExpectedTypeContext FieldStoreCheck::valueContext(const std::string& receiverType,
                                                             const std::string& fieldName,
                                                             ast::ASTNode* value) const
    {
        auto expected = ExpectedTypeScope::forOwnTarget(ctx, value, fieldTypeName(receiverType, fieldName));
        expected.takesNull = takesNull(receiverType, fieldName);
        return expected;
    }

    bool FieldStoreCheck::takesNull(const std::string& receiverType, const std::string& fieldName) const
    {
        const auto target = receiverType.empty() ? std::nullopt : resolveField(receiverType, fieldName);
        return target && acceptsNull(*target);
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
        if (const auto target = resolveField(receiverType, fieldName))
        {
            ConditionalBranches::forEach(ctx, value, location, [&](ast::ASTNode* stored, const auto& place) {
                validateValue(*target, stored, place);
            });
        }
    }

    void FieldStoreCheck::validateValue(const FieldTarget& target, ast::ASTNode* value,
                                        const ast::SourceLocation& location) const
    {
        // MYT-604: before the type-parameter skip, so `Node<T> next = null`
        // is checked too.
        if (target.type == value::ValueType::OBJECT && ctx.typeInference.isEffectivelyNullLiteral(value))
        {
            ctx.typeValidator.validateAssignment(target.type, target.typeName,
                                                 value::ValueType::NULL_TYPE, "",
                                                 /*isNullValue*/ true, location,
                                                 /*isNullableTarget*/ acceptsNull(target));
            return;
        }
        validateStoredClass(target, value, location);
        // MYT-624: a nullable value into a field declared without `?`. Not
        // subject to the type-parameter skips of the class check (like the
        // literal null above), and after it, so a value of the wrong class
        // is reported as that.
        if (!acceptsNull(target))
        {
            NullableValueCheck::requireNonNull(ctx, value, target.typeName, location);
        }
    }

    void FieldStoreCheck::validateStoredClass(const FieldTarget& target, ast::ASTNode* value,
                                              const ast::SourceLocation& location) const
    {
        if (!target.bound)
        {
            return;
        }

        value::ValueType valueType = ctx.typeInference.inferExpressionType(value);
        if (valueType == value::ValueType::VOID ||
            (target.type == value::ValueType::OBJECT && ctx.typeInference.givesBoxFor(value, target.typeName)))
        {
            return; // unknown value type, or one that is boxed
        }
        std::string valueClassName = ctx.typeInference.classNameFor(value, target.typeName);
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
        const auto seen = ctx.typeInference.typeSeenByCaller({declaredName, owner->getName(), {}}, receiver, {});
        const std::string declared = ::types::TypeConversionUtils::stripNullable(seen.value_or(declaredName));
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
                           seen && ::types::TypeConversionUtils::isNullableType(*seen), seen.has_value()};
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
}
