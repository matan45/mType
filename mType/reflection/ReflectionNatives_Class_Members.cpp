#include "ReflectionNatives.hpp"
#include <cstddef>
#include <cstdint>
#include "ReflectionArrayMirror.hpp"
#include "core/ReflectionContext.hpp"
#include "../errors/RuntimeException.hpp"
#include "../types/UnifiedType.hpp"
#include "../value/InternedString.hpp"
#include "../value/NativeArray.hpp"
#include "../value/ValueShim.hpp"

namespace reflection
{
    using namespace value;
    using namespace runtimeTypes::klass;

    Value ReflectionNatives::__reflect_getInterfaces(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getInterfaces");
        int64_t classHandle = extractInt(args[0], "__reflect_getInterfaces", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            if (array_mirror::typeOf(registry, classHandle)) return array_mirror::emptyStringArray();
            throw errors::RuntimeException("Invalid class handle");
        }

        const auto& interfaces = classDef->getImplementedInterfaces();
        auto result = std::make_shared<NativeArray>(interfaces.size(), ValueType::STRING);
        for (size_t i = 0; i < interfaces.size(); ++i)
        {
            result->set(static_cast<int>(i), interfaces[i]);
        }

        return result;
    }

    Value ReflectionNatives::__reflect_isGenericClass(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_isGenericClass");
        int64_t classHandle = extractInt(args[0], "__reflect_isGenericClass", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            if (array_mirror::typeOf(registry, classHandle)) return false;
            throw errors::RuntimeException("Invalid class handle");
        }

        return classDef->isGeneric();
    }

    Value ReflectionNatives::__reflect_getTypeParameters(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getTypeParameters");
        int64_t classHandle = extractInt(args[0], "__reflect_getTypeParameters", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            if (array_mirror::typeOf(registry, classHandle)) return array_mirror::emptyStringArray();
            throw errors::RuntimeException("Invalid class handle");
        }

        const auto& params = classDef->getGenericParameters();
        auto result = std::make_shared<NativeArray>(params.size(), ValueType::STRING);

        for (size_t i = 0; i < params.size(); ++i)
        {
            result->set(i, params[i].name);
        }

        return result;
    }

    Value ReflectionNatives::__reflect_getTypeArguments(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getTypeArguments");
        int64_t classHandle = extractInt(args[0], "__reflect_getTypeArguments", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            if (array_mirror::typeOf(registry, classHandle)) return array_mirror::emptyHandleArray();
            throw errors::RuntimeException("Invalid class handle");
        }

        // Open template handles and non-generic classes return an empty array.
        auto reified = registry.getReifiedType(classHandle);
        if (!reified || reified->getTypeArguments().empty())
        {
            return std::make_shared<NativeArray>(0, ValueType::INT);
        }

        const auto& typeArgs = reified->getTypeArguments();
        auto result = std::make_shared<NativeArray>(typeArgs.size(), ValueType::INT);

        for (size_t i = 0; i < typeArgs.size(); ++i)
        {
            const auto& arg = typeArgs[i];
            if (!arg)
            {
                throw errors::RuntimeException("Invalid null type argument in reified type");
            }
            // MYT-600: an array argument ("Box<Num[]>") gets an array mirror; a
            // nested closed form gets a closed handle (array_mirror::mirrorHandleFor).
            result->set(static_cast<int>(i), static_cast<int64_t>(array_mirror::mirrorHandleFor(registry, arg, ctx.env)));
        }

        return result;
    }

    Value ReflectionNatives::__reflect_isClosed(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_isClosed");
        int64_t classHandle = extractInt(args[0], "__reflect_isClosed", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        if (!registry.getClass(classHandle))
        {
            if (array_mirror::typeOf(registry, classHandle)) return false;
            throw errors::RuntimeException("Invalid class handle");
        }

        // MYT-599: answered from the reified type alone, so a closed handle with
        // an array argument (Box<Num[]>) is closed without minting argument handles.
        auto reified = registry.getReifiedType(classHandle);
        return reified != nullptr && !reified->getTypeArguments().empty();
    }

    Value ReflectionNatives::__reflect_getClassModifiers(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getClassModifiers");
        int64_t classHandle = extractInt(args[0], "__reflect_getClassModifiers", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            if (array_mirror::typeOf(registry, classHandle)) return array_mirror::ARRAY_CLASS_MODIFIERS;
            throw errors::RuntimeException("Invalid class handle");
        }

        return classDef->getModifierFlags();
    }

    Value ReflectionNatives::__reflect_getName(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getName");
        int64_t classHandle = extractInt(args[0], "__reflect_getName", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            if (auto arrayType = array_mirror::typeOf(registry, classHandle)) return array_mirror::name(arrayType);
            throw errors::RuntimeException("Invalid class handle");
        }

        // Closed-form handles render the parameterized canonical string
        // (e.g. "Box<Int>"); open-form handles return the raw class name.
        auto reified = registry.getReifiedType(classHandle);
        if (reified)
        {
            return reified->toCanonicalString();
        }
        return classDef->getName();
    }

    Value ReflectionNatives::__reflect_getRawName(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getRawName");
        int64_t classHandle = extractInt(args[0], "__reflect_getRawName", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            if (auto arrayType = array_mirror::typeOf(registry, classHandle)) return array_mirror::rawName(arrayType);
            throw errors::RuntimeException("Invalid class handle");
        }

        // Raw name ALWAYS comes from the ClassDefinition, never rendered with
        // type arguments — matches ValueObject::getClassName().
        return classDef->getName();
    }

    Value ReflectionNatives::__reflect_getClassAnnotations(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getClassAnnotations");
        int64_t classHandle = extractInt(args[0], "__reflect_getClassAnnotations", "classHandle");

        auto& handleRegistry = ReflectionContext::of(userData, ctx);
        auto classDef = handleRegistry.getClass(classHandle);
        if (!classDef)
        {
            if (array_mirror::typeOf(handleRegistry, classHandle)) return array_mirror::emptyHandleArray();
            throw errors::RuntimeException("Invalid class handle");
        }

        const auto& annotations = classDef->getAnnotations();
        std::vector<int64_t> annotationHandles;

        for (const auto& annotation : annotations)
        {
            int64_t handle = handleRegistry.registerAnnotation(annotation, annotation->getName(), classHandle);
            annotationHandles.push_back(static_cast<int64_t>(handle));
        }

        auto result = std::make_shared<NativeArray>(annotationHandles.size(), ValueType::INT);
        for (size_t i = 0; i < annotationHandles.size(); ++i)
        {
            result->set(static_cast<int>(i), annotationHandles[i]);
        }

        return result;
    }

    Value ReflectionNatives::__reflect_getClassAnnotation(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__reflect_getClassAnnotation");
        int64_t classHandle = extractInt(args[0], "__reflect_getClassAnnotation", "classHandle");
        std::string annotationName = extractString(args[1], "__reflect_getClassAnnotation", "annotationName");

        auto& handleRegistry = ReflectionContext::of(userData, ctx);
        auto classDef = handleRegistry.getClass(classHandle);
        if (!classDef)
        {
            if (array_mirror::typeOf(handleRegistry, classHandle)) return static_cast<int>(0);
            throw errors::RuntimeException("Invalid class handle");
        }

        auto annotation = classDef->getAnnotation(annotationName);
        if (!annotation)
        {
            return static_cast<int>(0);
        }

        int64_t handle = handleRegistry.registerAnnotation(annotation, annotationName, classHandle);
        return static_cast<int64_t>(handle);
    }

    Value ReflectionNatives::__reflect_hasClassAnnotation(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__reflect_hasClassAnnotation");
        int64_t classHandle = extractInt(args[0], "__reflect_hasClassAnnotation", "classHandle");
        std::string annotationName = extractString(args[1], "__reflect_hasClassAnnotation", "annotationName");

        auto& handleRegistry = ReflectionContext::of(userData, ctx);
        auto classDef = handleRegistry.getClass(classHandle);
        if (!classDef)
        {
            if (array_mirror::typeOf(handleRegistry, classHandle)) return false;
            throw errors::RuntimeException("Invalid class handle");
        }

        return classDef->hasAnnotation(annotationName);
    }

    Value ReflectionNatives::__reflect_isArray(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_isArray");
        int64_t classHandle = extractInt(args[0], "__reflect_isArray", "classHandle");

        if (array_mirror::typeOf(ReflectionContext::of(userData, ctx), classHandle))
        {
            return true;
        }
        if (!ReflectionContext::of(userData, ctx).getClass(classHandle))
        {
            throw errors::RuntimeException("Invalid class handle");
        }
        return false;
    }

    Value ReflectionNatives::__reflect_getComponentType(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getComponentType");
        int64_t classHandle = extractInt(args[0], "__reflect_getComponentType", "classHandle");

        auto arrayType = array_mirror::typeOf(ReflectionContext::of(userData, ctx), classHandle);
        if (!arrayType)
        {
            if (!ReflectionContext::of(userData, ctx).getClass(classHandle))
            {
                throw errors::RuntimeException("Invalid class handle");
            }
            return 0; // not an array: Class.getComponentType() returns null
        }
        return static_cast<int64_t>(array_mirror::mirrorHandleFor(ReflectionContext::of(userData, ctx), arrayType->getElementType(), ctx.env));
    }
}
