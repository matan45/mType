#include "ReflectionNatives.hpp"
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <utility>
#include "ReflectionTypeMirror.hpp"
#include "core/Assignability.hpp"
#include "core/ReflectionContext.hpp"
#include "core/ReflectionErrors.hpp"
#include "core/TypeMirrorFactory.hpp"
#include "../constants/StdlibContract.hpp"
#include "../environment/registry/ClassRegistry.hpp"
#include "../errors/RuntimeException.hpp"
#include "../value/InternedString.hpp"
#include "../value/NativeArray.hpp"
#include "../value/ObjectInstance.hpp"
#include "../value/ValueShim.hpp"

namespace reflection
{
    using namespace value;
    using namespace runtimeTypes::klass;

    Value ReflectionNatives::__reflect_abiVersion(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 0, "__reflect_abiVersion");
        // MYT-555: lib/reflect's Class.mt compares this with its REFLECT_ABI.
        return static_cast<int64_t>(constants::stdlib::reflect::ABI_VERSION);
    }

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

        // MYT-544: classes, interfaces, arrays, primitives, closed generics.
        return TypeMirrorFactory::forName(ReflectionContext::of(userData, ctx), ctx.env, className);
    }

    Value ReflectionNatives::__reflect_getSimpleName(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getSimpleName");
        int64_t classHandle = extractInt(args[0], "__reflect_getSimpleName", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            return type_mirror::rawName(registry, classHandle);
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
            return static_cast<int64_t>(type_mirror::superclass(registry, classHandle, ctx.env));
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
        int64_t classHandle = extractInt(args[0], "__reflect_isInterface", "classHandle");

        // MYT-544: an interface handle, open or closed.
        auto& registry = ReflectionContext::of(userData, ctx);
        if (registry.getClass(classHandle))
        {
            return false;
        }
        return type_mirror::recordOf(registry, classHandle).kind == TypeMirrorKind::Interface;
    }

    Value ReflectionNatives::__reflect_isAbstract(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_isAbstract");
        int64_t classHandle = extractInt(args[0], "__reflect_isAbstract", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            return (type_mirror::modifiers(registry, classHandle) & type_mirror::ABSTRACT) != 0;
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
            return (type_mirror::modifiers(registry, classHandle) & type_mirror::FINAL) != 0;
        }

        return classDef->isFinal();
    }

    Value ReflectionNatives::__reflect_isInstance(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__reflect_isInstance");
        int64_t classHandle = extractInt(args[0], "__reflect_isInstance", "classHandle");

        // MYT-544: every kind, the INSTANCEOF opcode's own test (value
        // objects, primitives, arrays, interfaces included).
        return Assignability::isInstance(ReflectionContext::of(userData, ctx), classHandle, args[1], ctx.env);
    }

    Value ReflectionNatives::__reflect_isAssignableFrom(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__reflect_isAssignableFrom");
        int64_t thisHandle = extractInt(args[0], "__reflect_isAssignableFrom", "thisClassHandle");
        int64_t otherHandle = extractInt(args[1], "__reflect_isAssignableFrom", "otherClassHandle");

        // MYT-544: interfaces (transitively), arrays, closed generics,
        // primitives, type parameters.
        return Assignability::isAssignableFrom(ReflectionContext::of(userData, ctx), thisHandle, otherHandle, ctx.env);
    }

    Value ReflectionNatives::__reflect_newInstance(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_newInstance");
        int64_t classHandle = extractInt(args[0], "__reflect_newInstance", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            type_mirror::rejectInstantiation(registry, classHandle, ctx.env);
        }

        // MYT-551: Class.newInstance() runs the no-argument constructor as
        // Java does: a non-public one is an IllegalAccessException, none an
        // InstantiationException; a closed Box<Int> keeps its type arguments.
        const auto& constructors = classDef->getConstructors();
        if (constructors.empty())
        {
            return constructDefault(ctx, registry, classHandle);  // Object, a native class
        }
        const bool hasNoArg = std::any_of(constructors.begin(), constructors.end(), [](const auto& ctor) {
            return ctor->getParametersWithTypes().empty();
        });
        if (!hasNoArg)
        {
            ReflectionErrors::raise(ctx.env, ReflectionErrors::Kind::Instantiation,
                                    "Class " + registry.canonicalClassName(classHandle) +
                                    " has no constructor without parameters");
        }
        const int64_t ctorHandle = registry.constructorMirror(ctx.env, classHandle, 0, true);
        return constructChecked(ctx, registry, *registry.getConstructorInfo(ctorHandle), Value(), false,
                                "__reflect_newInstance");
    }
}
