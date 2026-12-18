#include "ReflectionNatives.hpp"
#include <cstddef>
#include <cstdint>
#include "ReflectionTypeMirror.hpp"
#include "core/MemberTypes.hpp"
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
        return toHandleArray(ReflectionContext::of(userData, ctx).fieldMirrors(ctx.env, classHandle, declaredOnly));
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

        // MYT-546: the canonical name of the declared type (Field.getTypeName()).
        return MemberTypes::nameOf(MemberTypes::fieldType(*fieldInfo.field));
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


} // namespace reflection



