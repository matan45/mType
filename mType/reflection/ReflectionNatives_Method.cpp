#include "ReflectionNatives.hpp"
#include <cctype>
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
#include "../value/ValueShim.hpp"
#include "../vm/runtime/VirtualMachine.hpp"

namespace reflection
{
    using namespace value;
    using namespace runtimeTypes::klass;
    using Kind = ReflectionErrors::Kind;

    Value ReflectionNatives::__reflect_getMethod(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 4, "__reflect_getMethod");
        int64_t classHandle = extractInt(args[0], "__reflect_getMethod", "classHandle");
        const std::string& methodName = extractString(args[1], "__reflect_getMethod", "methodName");
        // args[2] is paramTypes array - for simplicity, we'll use argCount-based lookup
        bool declaredOnly = extractBool(args[3], "__reflect_getMethod", "declaredOnly");

        // Get param count from array
        size_t paramCount = 0;
        if (isNativeArray(args[2]))
        {
            auto paramArray = asNativeArray(args[2]);
            paramCount = paramArray->size();
        }

        return ReflectionContext::of(userData, ctx).methodMirror(ctx.env, classHandle, methodName, paramCount, declaredOnly);
    }

    Value ReflectionNatives::__reflect_getMethodByArity(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 4, "__reflect_getMethodByArity");
        int64_t classHandle = extractInt(args[0], "__reflect_getMethodByArity", "classHandle");
        const std::string& methodName = extractString(args[1], "__reflect_getMethodByArity", "methodName");
        int64_t rawParamCount = extractInt(args[2], "__reflect_getMethodByArity", "paramCount");
        bool declaredOnly = extractBool(args[3], "__reflect_getMethodByArity", "declaredOnly");

        if (rawParamCount < 0)
        {
            ReflectionErrors::raise(ctx.env, Kind::IllegalArgument, "__reflect_getMethodByArity requires paramCount to be non-negative");
        }

        return ReflectionContext::of(userData, ctx).methodMirror(
            ctx.env, classHandle, methodName, static_cast<size_t>(rawParamCount), declaredOnly);
    }

    Value ReflectionNatives::__reflect_getMethods(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__reflect_getMethods");
        int64_t classHandle = extractInt(args[0], "__reflect_getMethods", "classHandle");
        bool declaredOnly = extractBool(args[1], "__reflect_getMethods", "declaredOnly");

        // MYT-213 / MYT-274 / MYT-542: see MemberLookup::methods.
        return toHandleArray(ReflectionContext::of(userData, ctx).methodMirrors(ctx.env, classHandle, declaredOnly));
    }

    Value ReflectionNatives::__reflect_getMethodReturnType(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getMethodReturnType");
        int64_t methodHandle = extractInt(args[0], "__reflect_getMethodReturnType", "methodHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto methodInfo = registry.getMethod(methodHandle);
        if (!methodInfo.method)
        {
            throw errors::RuntimeException("Invalid method handle");
        }

        // MYT-546: the declared type's canonical name, not its value type ("Object").
        return MemberTypes::nameOf(MemberTypes::returnType(*methodInfo.method));
    }

    Value ReflectionNatives::__reflect_getMethodParamTypes(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getMethodParamTypes");
        int64_t methodHandle = extractInt(args[0], "__reflect_getMethodParamTypes", "methodHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto methodInfo = registry.getMethod(methodHandle);
        if (!methodInfo.method)
        {
            throw errors::RuntimeException("Invalid method handle");
        }

        // MYT-546: canonical names of the declared types, `this` excluded.
        std::vector<std::string> names;
        for (const auto& type : MemberTypes::parameterTypes(*methodInfo.method))
        {
            names.push_back(MemberTypes::nameOf(type));
        }
        return type_mirror::stringArray(names);
    }

    Value ReflectionNatives::__reflect_getMethodParamCount(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getMethodParamCount");
        int64_t methodHandle = extractInt(args[0], "__reflect_getMethodParamCount", "methodHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        const MethodHandleInfo* methodInfo = registry.getMethodInfo(methodHandle);
        if (!methodInfo || !methodInfo->method)
        {
            throw errors::RuntimeException("Invalid method handle");
        }

        return static_cast<int>(methodInfo->userParamCount);
    }

    Value ReflectionNatives::__reflect_getMethodDeclaringClass(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getMethodDeclaringClass");
        int64_t methodHandle = extractInt(args[0], "__reflect_getMethodDeclaringClass", "methodHandle");

        // MYT-542: the class that declares the method, however it was reached.
        const MethodHandleInfo* methodInfo = ReflectionContext::of(userData, ctx).getMethodInfo(methodHandle);
        if (!methodInfo)
        {
            throw errors::RuntimeException("Invalid method handle");
        }
        return methodInfo->declaringClass;
    }

    Value ReflectionNatives::__reflect_getMethodModifiers(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getMethodModifiers");
        int64_t methodHandle = extractInt(args[0], "__reflect_getMethodModifiers", "methodHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto methodInfo = registry.getMethod(methodHandle);
        if (!methodInfo.method)
        {
            throw errors::RuntimeException("Invalid method handle");
        }

        return methodInfo.method->getModifierFlags();
    }

    Value ReflectionNatives::__reflect_isMethodAsync(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_isMethodAsync");
        int64_t methodHandle = extractInt(args[0], "__reflect_isMethodAsync", "methodHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto methodInfo = registry.getMethod(methodHandle);
        if (!methodInfo.method)
        {
            throw errors::RuntimeException("Invalid method handle");
        }

        return methodInfo.method->getIsAsync();
    }

    Value ReflectionNatives::__reflect_isMethodGeneric(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_isMethodGeneric");
        int64_t methodHandle = extractInt(args[0], "__reflect_isMethodGeneric", "methodHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto methodInfo = registry.getMethod(methodHandle);
        if (!methodInfo.method)
        {
            throw errors::RuntimeException("Invalid method handle");
        }

        // MYT-546: declares type parameters (`<U>`); MethodDefinition::isGeneric()
        // only says it has unified type data.
        return methodInfo.method->declaresTypeParameters();
    }

    Value ReflectionNatives::__reflect_invokeMethod(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 4, "__reflect_invokeMethod");
        auto instance = extractReceiver(ctx, args[0], "__reflect_invokeMethod");
        int64_t methodHandle = extractInt(args[1], "__reflect_invokeMethod", "methodHandle");
        bool accessible = extractBool(args[3], "__reflect_invokeMethod", "accessible");

        const MethodHandleInfo* methodInfo = ReflectionContext::of(userData, ctx).getMethodInfo(methodHandle);
        if (!methodInfo)
        {
            throw errors::RuntimeException("Invalid method handle");
        }
        return invokeChecked(ctx, *methodInfo, instance, args[2], accessible, "__reflect_invokeMethod");
    }

    Value ReflectionNatives::__reflect_invokeStaticMethod(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 4, "__reflect_invokeStaticMethod");

        if (!ctx.vm) {
            throw errors::RuntimeException("VM not initialized for reflection static method invocation");
        }

        int64_t classHandle = extractInt(args[0], "__reflect_invokeStaticMethod", "classHandle");
        int64_t methodHandle = extractInt(args[1], "__reflect_invokeStaticMethod", "methodHandle");
        bool accessible = extractBool(args[3], "__reflect_invokeStaticMethod", "accessible");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            // MYT-544: "Array class 'Num[]' has no static methods" (and alike).
            std::string kind = type_mirror::kindName(registry, classHandle);
            kind[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(kind[0])));
            ReflectionErrors::raise(ctx.env, Kind::NoSuchMethod,
                                    kind + " '" + registry.canonicalClassName(classHandle) + "' has no static methods");
        }

        const MethodHandleInfo* methodInfo = registry.getMethodInfo(methodHandle);
        if (!methodInfo)
        {
            throw errors::RuntimeException("Invalid method handle");
        }

        // MYT-542: the class may be the declaring class or a subclass of it
        // (an inherited static); the call goes to the declaring class. The
        // common case passes the declaring class's own handle.
        auto declaringDef = classDef;
        if (methodInfo->declaringClass != classHandle)
        {
            declaringDef = registry.getClass(methodInfo->declaringClass);
            if (!declaringDef || !MemberLookup::isSameOrSubclass(classDef, declaringDef.get()))
            {
                ReflectionErrors::raise(ctx.env, Kind::IllegalArgument, "Method '" + methodInfo->methodName +
                    "' does not belong to class '" + classDef->getName() + "'");
            }
        }

        if (!accessible && methodInfo->method->getAccessModifier() != ast::AccessModifier::PUBLIC)
        {
            ReflectionErrors::raise(ctx.env, Kind::IllegalAccess, "Cannot invoke non-public static method '" + methodInfo->methodName +
                "' without setting accessible to true");
        }

        std::vector<Value> argsVec = argumentList(ctx, args[2], "__reflect_invokeStaticMethod");
        return ctx.vm->invokeStaticMethod(declaringDef->getName(), methodInfo->methodName, argsVec);
    }

    Value ReflectionNatives::__reflect_getMethodName(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getMethodName");
        int64_t methodHandle = extractInt(args[0], "__reflect_getMethodName", "methodHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto methodInfo = registry.getMethod(methodHandle);
        if (!methodInfo.method)
        {
            throw errors::RuntimeException("Invalid method handle");
        }

        return methodInfo.methodName;
    }


} // namespace reflection






