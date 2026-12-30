#include "ReflectionNatives.hpp"
#include <cstdint>
#include "core/ArrayAccessor.hpp"
#include "core/ReflectionContext.hpp"
#include "../environment/registry/NativeRegistry.hpp"

// MYT-557: the natives behind lib/reflect/Array.mt (Java's
// java.lang.reflect.Array). The component Class is a mirror, resolved (and
// checked against forgery) as every mirror argument is; every array check is
// in core/ArrayAccessor.
namespace reflection
{
    using namespace value;

    namespace
    {
        using NativeFn = environment::registry::NativeFunctionSignature;
    }

    Value ReflectionNatives::__reflect_arrayNewInstance(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 2, "__reflect_arrayNewInstance");
        auto& context = ReflectionContext::of(userData, ctx);
        const auto component = context.resolveMirror(ctx.env, args[0], HandleType::CLASS);
        const int64_t length = extractInt(args[1], "__reflect_arrayNewInstance", "length");
        return ArrayAccessor::newInstance(ctx, context, component.handle, length);
    }

    Value ReflectionNatives::__reflect_arrayGetLength(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        (void)userData;
        validateArgCount(args, 1, "__reflect_arrayGetLength");
        return ArrayAccessor::length(ctx, args[0]);
    }

    Value ReflectionNatives::__reflect_arrayGet(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        (void)userData;
        validateArgCount(args, 2, "__reflect_arrayGet");
        return ArrayAccessor::read(ctx, args[0], extractInt(args[1], "__reflect_arrayGet", "index"));
    }

    Value ReflectionNatives::__reflect_arraySet(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        (void)userData;
        validateArgCount(args, 3, "__reflect_arraySet");
        ArrayAccessor::write(ctx, args[0], extractInt(args[1], "__reflect_arraySet", "index"), args[2]);
        return std::monostate{};
    }

    void ReflectionNatives::registerArrayNatives(environment::registry::NativeRegistry& registry, void* context)
    {
        auto add = [&](const char* name, NativeFn fn) { registry.registerNativeFunction(name, { context, fn }); };
        add("__reflect_arrayNewInstance", __reflect_arrayNewInstance);
        add("__reflect_arrayGetLength", __reflect_arrayGetLength);
        add("__reflect_arrayGet", __reflect_arrayGet);
        add("__reflect_arraySet", __reflect_arraySet);
    }
}
