#include "BuiltinAsyncNatives.hpp"
#include "../NativeBinder.hpp"
#include "../../NativeContext.hpp"
#include "../../../errors/RuntimeException.hpp"
#include "../../../runtime/EventLoop.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/PromiseValue.hpp"
#include "../../../value/ValueShim.hpp"
#include "../../../vm/runtime/VirtualMachine.hpp"
#include <chrono>
#include <memory>
#include <span>
#include <string>
#include <utility>

namespace environment::registry::builtin
{
    using ::value::Value;

    static Value delay_fn(::environment::NativeContext& ctx,
                          std::span<const Value> args)
    {
        if (args.size() != 1)
        {
            throw errors::RuntimeException("delay: expected 1 argument(s)");
        }
        if (!value::isInt(args[0]))
        {
            throw errors::RuntimeException("delay: ms argument must be int");
        }
        if (!ctx.vm)
        {
            throw errors::RuntimeException("delay: VM context is not available");
        }

        auto promise = std::make_shared<value::PromiseValue>();
        ctx.vm->ensureEventLoop()->addTimer(std::chrono::milliseconds(value::asInt(args[0])),
                                            [promise] { promise->resolve(std::monostate{}); });
        return promise;
    }

    static std::string exceptionTypeName(const Value& exceptionValue)
    {
        if (value::isAnyObject(exceptionValue))
        {
            if (auto* obj = value::asObjectInstanceRaw(exceptionValue))
            {
                return obj->getTypeName();
            }
        }
        return "RuntimeException";
    }

    static std::string exceptionMessage(const Value& exceptionValue)
    {
        if (value::isAnyObject(exceptionValue))
        {
            if (auto* obj = value::asObjectInstanceRaw(exceptionValue))
            {
                try
                {
                    Value message = obj->getFieldValue("message");
                    if (value::isString(message)) return value::asString(message);
                    if (value::isInternedString(message)) return value::asInternedString(message).getString();
                }
                catch (...)
                {
                }
            }
        }
        return "delayed rejection";
    }

    static Value delayReject_fn(::environment::NativeContext& ctx,
                                std::span<const Value> args)
    {
        if (args.size() != 2)
        {
            throw errors::RuntimeException("delayReject: expected 2 argument(s)");
        }
        if (!value::isInt(args[0]))
        {
            throw errors::RuntimeException("delayReject: ms argument must be int");
        }
        if (!ctx.vm)
        {
            throw errors::RuntimeException("delayReject: VM context is not available");
        }

        auto promise = std::make_shared<value::PromiseValue>();
        value::PromiseRejection reason;
        reason.exceptionValue = args[1];
        reason.exceptionTypeName = exceptionTypeName(args[1]);
        reason.message = exceptionMessage(args[1]);
        ctx.vm->ensureEventLoop()->addTimer(std::chrono::milliseconds(value::asInt(args[0])),
                                            [promise, reason = std::move(reason)] { promise->reject(reason); });
        return promise;
    }

    static Value blockOn_fn(::environment::NativeContext& ctx, std::span<const Value> args)
    {
        if (args.size() != 1)
        {
            throw errors::RuntimeException("blockOn: expected 1 argument(s)");
        }
        if (!ctx.vm)
        {
            throw errors::RuntimeException("blockOn: VM context is not available");
        }
        return ctx.vm->blockOn(args[0]);
    }

    void registerAsyncNatives(NativeRegistry& registry)
    {
        registry.registerNativeFunction("delay",       NativeBinder::bind(&delay_fn));
        registry.registerNativeFunction("delayReject", NativeBinder::bind(&delayReject_fn));
        registry.registerNativeFunction("blockOn",     NativeBinder::bind(&blockOn_fn));
    }
}
