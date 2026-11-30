#include "FieldStoreCheck.hpp"
#include <cctype>
#include <cstddef>
#include <unordered_map>
#include "ArrayLiteralRetype.hpp"
#include "GenericScopeHelper.hpp"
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
        if (!value || receiverType.empty())
        {
            return;
        }
        auto target = resolveField(receiverType, fieldName);
        if (!target || mentionsTypeParameter(target->typeName, target->owner))
        {
            return;
        }

        value::ValueType valueType = ctx.typeInference.inferExpressionType(value);
        if (valueType == value::ValueType::VOID)
        {
            return; // unknown value type
        }
        std::string valueClassName = ctx.typeInference.inferExpressionClassName(value);
        if (mentionsTypeParameter(valueClassName, target->owner))
        {
            return;
        }

        valueClassName = retypeArrayLiteralForTarget(ctx.typeValidator, value, target->typeName,
                                                     valueClassName, location);
        ctx.typeValidator.validateAssignment(target->type, target->typeName,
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

        std::string declared = ::types::TypeConversionUtils::stripNullable(
            field->getUnifiedType()->toCanonicalString());
        declared = substituteOwnerParameters(receiver, owner, declared);
        // The value type comes from the declared name: a field loaded from
        // library (.mtcLib) metadata can report OBJECT for an `int` field.
        // Arrays and classes are OBJECT here; validateAssignment recognizes
        // arrays by their `[]` suffix.
        const value::ValueType type = ::types::TypeConversionUtils::stringToValueType(declared);
        if (type == value::ValueType::VOID)
        {
            return std::nullopt;
        }
        return FieldTarget{type, declared, owner};
    }

    std::string FieldStoreCheck::substituteOwnerParameters(const std::string& receiverType,
                                                           const ClassPtr& owner,
                                                           const std::string& declaredType) const
    {
        const auto& params = owner->getGenericParameters();
        if (params.empty())
        {
            return declaredType;
        }
        // View the receiver as the owning class (Child -> Base<Num>) and bind
        // the owner's parameters to that view's arguments.
        auto projected = types::SupertypeProjector(*ctx.env).project(receiverType, owner->getName());
        if (!projected)
        {
            return declaredType; // raw `this` / raw receiver: stays unsubstituted
        }
        ::types::TypeSubstitutionService service;
        const std::vector<std::string> args = service.extractTypeArguments(*projected);
        if (args.size() != params.size())
        {
            return declaredType;
        }
        std::unordered_map<std::string, std::string> bindings;
        for (size_t i = 0; i < params.size(); ++i)
        {
            bindings[params[i].name] = args[i];
        }
        return service.resolveGenericType(declaredType, bindings);
    }

    bool FieldStoreCheck::mentionsTypeParameter(const std::string& typeName, const ClassPtr& owner) const
    {
        std::string token;
        for (size_t i = 0; i <= typeName.size(); ++i)
        {
            const char c = (i < typeName.size()) ? typeName[i] : ' ';
            if (std::isalnum(static_cast<unsigned char>(c)) || c == '_')
            {
                token += c;
                continue;
            }
            if (!token.empty())
            {
                if (::types::TypeConversionUtils::isGenericTypeParameter(token) ||
                    isTypeParamInScope(ctx, token))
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
            token.clear();
        }
        return false;
    }
}
