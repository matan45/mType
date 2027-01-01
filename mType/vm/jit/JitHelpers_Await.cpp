#include "JitHelpers.hpp"
#include <cstddef>
#include <cstdint>
#include "../../value/PromiseValue.hpp"
#include "../../value/ValueShim.hpp"
#include "../runtime/VirtualMachine.hpp"

namespace vm::jit
{
    int64_t jit_await_settled(JitContext* ctx, value::Value* val)
    {
        // `val` is garbage when an earlier helper raised an exception.
        if (ctx->pendingException) return 1;

        if (value::isPromiseInt(*val))
        {
            *val = value::Value(value::asPromiseIntValue(*val));
            return 1;
        }
        if (value::isPromise(*val))
        {
            const auto& promise = value::asPromise(*val);
            if (promise && promise->isFulfilled())
            {
                *val = promise->getValue();
                return 1;
            }
        }
        return 0;
    }

    void jit_await_suspend(JitContext* ctx, value::Value* locals, size_t localCount,
                           value::Value* operands, size_t operandCount, uint64_t bytecodeOffset)
    {
        try
        {
            ctx->returnValue = ctx->vm->suspendCompiledCall({locals, localCount}, {operands, operandCount},
                                                            *ctx->program, static_cast<size_t>(bytecodeOffset));
            ctx->hasReturnValue = true;
        }
        catch (...)
        {
            // No exception may unwind through the compiled frame.
            keepPendingException(ctx);
        }
    }
}
