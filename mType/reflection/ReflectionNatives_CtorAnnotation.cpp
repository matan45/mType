#include "ReflectionNatives.hpp"
#include <cstddef>
#include <cstdint>
#include "ReflectionTypeMirror.hpp"
#include "core/MemberTypes.hpp"
#include "core/ReflectionContext.hpp"
#include "core/ReflectionErrors.hpp"
#include "../errors/RuntimeException.hpp"
#include "../value/InternedString.hpp"
#include "../value/NativeArray.hpp"
#include "../value/ObjectInstance.hpp"
#include "../value/ValueShim.hpp"

namespace reflection
{
    using namespace value;
    using namespace runtimeTypes::klass;
    using Kind = ReflectionErrors::Kind;

    Value ReflectionNatives::__reflect_getConstructor(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 3, "__reflect_getConstructor");
        int64_t classHandle = extractInt(args[0], "__reflect_getConstructor", "classHandle");
        bool declaredOnly = extractBool(args[2], "__reflect_getConstructor", "declaredOnly");

        // MYT-551: by parameter types (Class objects or class handles).
        auto& registry = ReflectionContext::of(userData, ctx);
        const std::vector<int64_t> types = classHandles(ctx, registry, args[1], "__reflect_getConstructor");
        return registry.constructorMirrorBySignature(ctx.env, classHandle, types, declaredOnly);
    }

    Value ReflectionNatives::__reflect_getConstructorByArity(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 3, "__reflect_getConstructorByArity");
        int64_t classHandle = extractInt(args[0], "__reflect_getConstructorByArity", "classHandle");
        int64_t rawParamCount = extractInt(args[1], "__reflect_getConstructorByArity", "paramCount");
        bool declaredOnly = extractBool(args[2], "__reflect_getConstructorByArity", "declaredOnly");

        if (rawParamCount < 0)
        {
            ReflectionErrors::raise(ctx.env, Kind::IllegalArgument, "__reflect_getConstructorByArity requires paramCount to be non-negative");
        }

        return ReflectionContext::of(userData, ctx).constructorMirror(
            ctx.env, classHandle, static_cast<size_t>(rawParamCount), declaredOnly);
    }

    Value ReflectionNatives::__reflect_getConstructors(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__reflect_getConstructors");
        int64_t classHandle = extractInt(args[0], "__reflect_getConstructors", "classHandle");
        bool declaredOnly = extractBool(args[1], "__reflect_getConstructors", "declaredOnly");

        return toHandleArray(ReflectionContext::of(userData, ctx).constructorMirrors(classHandle, declaredOnly));
    }

    Value ReflectionNatives::__reflect_getConstructorParamTypes(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getConstructorParamTypes");
        int64_t ctorHandle = extractInt(args[0], "__reflect_getConstructorParamTypes", "ctorHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto ctorInfo = registry.getConstructor(ctorHandle);
        if (!ctorInfo.constructor)
        {
            throw errors::RuntimeException("Invalid constructor handle");
        }

        // MYT-546: canonical names of the declared types ("Box<Int>", "int[]").
        std::vector<std::string> names;
        for (const auto& type : MemberTypes::parameterTypes(*ctorInfo.constructor))
        {
            names.push_back(MemberTypes::nameOf(type));
        }
        return type_mirror::stringArray(names);
    }

    Value ReflectionNatives::__reflect_getConstructorParamCount(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getConstructorParamCount");
        int64_t ctorHandle = extractInt(args[0], "__reflect_getConstructorParamCount", "ctorHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto ctorInfo = registry.getConstructor(ctorHandle);
        if (!ctorInfo.constructor)
        {
            throw errors::RuntimeException("Invalid constructor handle");
        }

        return static_cast<int>(ctorInfo.constructor->getParameterCount());
    }

    Value ReflectionNatives::__reflect_getConstructorModifiers(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getConstructorModifiers");
        int64_t ctorHandle = extractInt(args[0], "__reflect_getConstructorModifiers", "ctorHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto ctorInfo = registry.getConstructor(ctorHandle);
        if (!ctorInfo.constructor)
        {
            throw errors::RuntimeException("Invalid constructor handle");
        }

        return ctorInfo.constructor->getModifierFlags();
    }

    Value ReflectionNatives::__reflect_getConstructorDeclaringClass(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getConstructorDeclaringClass");
        int64_t ctorHandle = extractInt(args[0], "__reflect_getConstructorDeclaringClass", "ctorHandle");

        // MYT-542: the class that declares the constructor.
        const ConstructorHandleInfo* ctorInfo = ReflectionContext::of(userData, ctx).getConstructorInfo(ctorHandle);
        if (!ctorInfo)
        {
            throw errors::RuntimeException("Invalid constructor handle");
        }
        return ctorInfo->declaringClass;
    }
}
