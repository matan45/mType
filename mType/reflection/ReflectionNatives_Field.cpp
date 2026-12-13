#include "ReflectionNatives.hpp"
#include <cstddef>
#include <cstdint>
#include "ReflectionArrayMirror.hpp"
#include "core/ReflectionContext.hpp"
#include "core/ReflectionErrors.hpp"
#include "../errors/RuntimeException.hpp"
#include "../value/ObjectInstance.hpp"
#include "../value/NativeArray.hpp"
#include "../value/InternedString.hpp"

namespace reflection
{
    using namespace value;
    using namespace runtimeTypes::klass;
    using Kind = ReflectionErrors::Kind;


    Value ReflectionNatives::__reflect_getField(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 3, "__reflect_getField");
        int64_t classHandle = extractInt(args[0], "__reflect_getField", "classHandle");
        const std::string& fieldName = extractString(args[1], "__reflect_getField", "fieldName");
        bool declaredOnly = extractBool(args[2], "__reflect_getField", "declaredOnly");

        return ReflectionContext::of(userData, ctx).fieldMirror(ctx.env, classHandle, fieldName, declaredOnly);
    }

    Value ReflectionNatives::__reflect_getFields(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__reflect_getFields");
        int64_t classHandle = extractInt(args[0], "__reflect_getFields", "classHandle");
        bool declaredOnly = extractBool(args[1], "__reflect_getFields", "declaredOnly");

        // MYT-542: the public listing includes inherited public fields.
        return toHandleArray(ReflectionContext::of(userData, ctx).fieldMirrors(classHandle, declaredOnly));
    }

    Value ReflectionNatives::__reflect_getFieldType(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getFieldType");
        int64_t fieldHandle = extractInt(args[0], "__reflect_getFieldType", "fieldHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto fieldInfo = registry.getField(fieldHandle);
        if (!fieldInfo.field)
        {
            throw errors::RuntimeException("Invalid field handle");
        }

        if (fieldInfo.field->hasUnifiedType())
        {
            auto unifiedType = fieldInfo.field->getUnifiedType();
            if (unifiedType)
            {
                std::string typeName = unifiedType->toString();
                if (!typeName.empty())
                {
                    return typeName;
                }
            }
        }

        return valueTypeToTypeName(fieldInfo.field->getType());
    }

    Value ReflectionNatives::__reflect_getFieldDeclaringClass(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getFieldDeclaringClass");
        int64_t fieldHandle = extractInt(args[0], "__reflect_getFieldDeclaringClass", "fieldHandle");

        // MYT-542: the class that declares the field, however it was reached.
        const FieldHandleInfo* fieldInfo = ReflectionContext::of(userData, ctx).getFieldInfo(fieldHandle);
        if (!fieldInfo)
        {
            throw errors::RuntimeException("Invalid field handle");
        }
        return fieldInfo->declaringClass;
    }

    Value ReflectionNatives::__reflect_getFieldModifiers(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getFieldModifiers");
        int64_t fieldHandle = extractInt(args[0], "__reflect_getFieldModifiers", "fieldHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto fieldInfo = registry.getField(fieldHandle);
        if (!fieldInfo.field)
        {
            throw errors::RuntimeException("Invalid field handle");
        }

        return fieldInfo.field->getModifierFlags();
    }

    Value ReflectionNatives::__reflect_getFieldValue(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 3, "__reflect_getFieldValue");
        auto instance = extractReceiver(ctx, args[0], "__reflect_getFieldValue");
        int64_t fieldHandle = extractInt(args[1], "__reflect_getFieldValue", "fieldHandle");
        bool accessible = extractBool(args[2], "__reflect_getFieldValue", "accessible");

        const FieldHandleInfo* fieldInfo = ReflectionContext::of(userData, ctx).getFieldInfo(fieldHandle);
        if (!fieldInfo)
        {
            throw errors::RuntimeException("Invalid field handle");
        }
        return readFieldChecked(ctx, *fieldInfo, *instance, accessible);
    }

    Value ReflectionNatives::__reflect_setFieldValue(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 4, "__reflect_setFieldValue");
        auto instance = extractReceiver(ctx, args[0], "__reflect_setFieldValue");
        int64_t fieldHandle = extractInt(args[1], "__reflect_setFieldValue", "fieldHandle");
        bool accessible = extractBool(args[3], "__reflect_setFieldValue", "accessible");

        const FieldHandleInfo* fieldInfo = ReflectionContext::of(userData, ctx).getFieldInfo(fieldHandle);
        if (!fieldInfo)
        {
            throw errors::RuntimeException("Invalid field handle");
        }
        writeFieldChecked(ctx, *fieldInfo, *instance, args[2], accessible);
        return std::monostate{};
    }

    Value ReflectionNatives::__reflect_getStaticFieldValue(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__reflect_getStaticFieldValue");
        int64_t classHandle = extractInt(args[0], "__reflect_getStaticFieldValue", "classHandle");
        int64_t fieldHandle = extractInt(args[1], "__reflect_getStaticFieldValue", "fieldHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto fieldInfo = registry.getField(fieldHandle);
        if (!fieldInfo.field)
        {
            throw errors::RuntimeException("Invalid field handle");
        }

        if (!fieldInfo.field->isStatic())
        {
            ReflectionErrors::raise(ctx.env, Kind::IllegalArgument, "Field is not static");
        }

        return fieldInfo.field->getValue();
    }

    Value ReflectionNatives::__reflect_setStaticFieldValue(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 3, "__reflect_setStaticFieldValue");
        int64_t classHandle = extractInt(args[0], "__reflect_setStaticFieldValue", "classHandle");
        int64_t fieldHandle = extractInt(args[1], "__reflect_setStaticFieldValue", "fieldHandle");
        const Value& newValue = args[2];

        auto& registry = ReflectionContext::of(userData, ctx);
        auto fieldInfo = registry.getField(fieldHandle);
        if (!fieldInfo.field)
        {
            throw errors::RuntimeException("Invalid field handle");
        }

        if (!fieldInfo.field->isStatic())
        {
            ReflectionErrors::raise(ctx.env, Kind::IllegalArgument, "Field is not static");
        }

        fieldInfo.field->setValue(newValue);
        return std::monostate{};
    }

    Value ReflectionNatives::__reflect_getFieldName(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getFieldName");
        int64_t fieldHandle = extractInt(args[0], "__reflect_getFieldName", "fieldHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto fieldInfo = registry.getField(fieldHandle);
        if (!fieldInfo.field)
        {
            throw errors::RuntimeException("Invalid field handle");
        }

        return fieldInfo.fieldName;
    }


} // namespace reflection



