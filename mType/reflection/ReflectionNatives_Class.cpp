#include "ReflectionNatives.hpp"
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <utility>
#include "ReflectionArrayMirror.hpp"
#include "core/ClassNameResolver.hpp"
#include "core/ReflectionContext.hpp"
#include "core/ReflectionErrors.hpp"
#include "../environment/registry/ClassRegistry.hpp"
#include "../errors/RuntimeException.hpp"
#include "../types/ReifiedTypeRegistry.hpp"
#include "../types/TypeConversionUtils.hpp"
#include "../types/TypeDescriptors.hpp"
#include "../types/UnifiedType.hpp"
#include "../value/InternedString.hpp"
#include "../value/NativeArray.hpp"
#include "../value/ObjectInstance.hpp"
#include "../value/ObjectInstancePool.hpp"
#include "../value/ValueShim.hpp"
#include "../vm/runtime/executors/TypeExecutor.hpp"

namespace reflection
{
    using namespace value;
    using namespace runtimeTypes::klass;

    Value ReflectionNatives::__reflect_forName(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_forName");
        // MYT-541: Class::forName(null) reaches here through lib/reflect.
        if (!isAnyString(args[0]))
        {
            ReflectionErrors::raise(ctx.env, ReflectionErrors::Kind::IllegalArgument,
                                    "__reflect_forName requires className to be a string");
        }
        std::string className = extractString(args[0], "__reflect_forName", "className");

        if (!ctx.env)
        {
            throw errors::RuntimeException("Reflection environment not initialized");
        }

        return ClassNameResolver::resolve(ReflectionContext::of(userData, ctx), ctx.env, className);
    }

    Value ReflectionNatives::__reflect_getSimpleName(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getSimpleName");
        int64_t classHandle = extractInt(args[0], "__reflect_getSimpleName", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            if (auto arrayType = array_mirror::typeOf(registry, classHandle)) return array_mirror::rawName(arrayType);
            throw errors::RuntimeException("Invalid class handle");
        }

        return classDef->getName();
    }

    Value ReflectionNatives::__reflect_getSuperclass(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getSuperclass");
        int64_t classHandle = extractInt(args[0], "__reflect_getSuperclass", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            if (array_mirror::typeOf(registry, classHandle)) return static_cast<int64_t>(array_mirror::objectHandle(registry, ctx.env));
            throw errors::RuntimeException("Invalid class handle");
        }

        auto parentClass = classDef->getParentClass();
        if (!parentClass)
        {
            return 0;
        }

        int64_t parentHandle = registry.getOrCreateClassHandle(parentClass);
        return static_cast<int64_t>(parentHandle);
    }

    Value ReflectionNatives::__reflect_isInterface(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_isInterface");
        return false;
    }

    Value ReflectionNatives::__reflect_isAbstract(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_isAbstract");
        int64_t classHandle = extractInt(args[0], "__reflect_isAbstract", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            if (array_mirror::typeOf(registry, classHandle)) return true;
            throw errors::RuntimeException("Invalid class handle");
        }

        return classDef->isAbstract();
    }

    Value ReflectionNatives::__reflect_isFinal(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_isFinal");
        int64_t classHandle = extractInt(args[0], "__reflect_isFinal", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            if (array_mirror::typeOf(registry, classHandle)) return true;
            throw errors::RuntimeException("Invalid class handle");
        }

        return classDef->isFinal();
    }

    Value ReflectionNatives::__reflect_isInstance(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__reflect_isInstance");
        int64_t classHandle = extractInt(args[0], "__reflect_isInstance", "classHandle");

        if (isVoid(args[1]) || isNullType(args[1]))
        {
            return false;
        }

        // MYT-600: an array mirror answers with the runtime's array isClassOf
        // (rank and element type), before the object-only early return.
        if (auto arrayType = array_mirror::typeOf(ReflectionContext::of(userData, ctx), classHandle))
        {
            return vm::runtime::TypeExecutor::checkInstanceOfByName(args[1], array_mirror::name(arrayType), ctx.env);
        }

        if (!isObject(args[1]))
        {
            return false;
        }

        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            throw errors::RuntimeException("Invalid class handle");
        }

        auto instance = asObject(args[1]);
        return instance->isInstanceOf(classDef->getName());
    }

    Value ReflectionNatives::__reflect_isAssignableFrom(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__reflect_isAssignableFrom");
        int64_t thisHandle = extractInt(args[0], "__reflect_isAssignableFrom", "thisClassHandle");
        int64_t otherHandle = extractInt(args[1], "__reflect_isAssignableFrom", "otherClassHandle");

        if (array_mirror::typeOf(ReflectionContext::of(userData, ctx), thisHandle) || array_mirror::typeOf(ReflectionContext::of(userData, ctx), otherHandle))
        {
            return array_mirror::isAssignableFrom(ReflectionContext::of(userData, ctx), thisHandle, otherHandle);
        }

        auto& registry = ReflectionContext::of(userData, ctx);
        auto thisClass = registry.getClass(thisHandle);
        auto otherClass = registry.getClass(otherHandle);

        if (!thisClass || !otherClass)
        {
            throw errors::RuntimeException("Invalid class handle");
        }

        if (thisClass->getName() == otherClass->getName())
        {
            return true;
        }

        return otherClass->isSubclassOf(thisClass->getName());
    }

    Value ReflectionNatives::__reflect_newInstance(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_newInstance");
        int64_t classHandle = extractInt(args[0], "__reflect_newInstance", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            if (auto arrayType = array_mirror::typeOf(registry, classHandle)) ReflectionErrors::raise(ctx.env, ReflectionErrors::Kind::Instantiation, "Cannot instantiate array class: " + array_mirror::name(arrayType));
            throw errors::RuntimeException("Invalid class handle");
        }

        if (classDef->isAbstract())
        {
            ReflectionErrors::raise(ctx.env, ReflectionErrors::Kind::Instantiation, "Cannot instantiate abstract class: " + classDef->getName());
        }

        auto instance = value::ObjectInstancePool::getInstance().acquire(classDef);
        const auto& instanceFields = classDef->getInstanceFields();
        for (const auto& name : classDef->getInstanceFieldOrder())
        {
            auto it = instanceFields.find(name);
            if (it == instanceFields.end()) continue;
            const auto& fieldDef = it->second;
            instance->setField(name, fieldDef->getValue());
        }

        return instance;
    }
}
