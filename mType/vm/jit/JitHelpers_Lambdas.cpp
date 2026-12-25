#include "JitHelpers.hpp"

#include <cstdint>
#include "JitContext.hpp"
#include "../bytecode/BytecodeProgram.hpp"
#include "../runtime/VirtualMachine.hpp"
#include "../runtime/executors/LambdaExecutor.hpp"

namespace vm::jit
{
    void jit_make_lambda(JitContext* ctx, uint64_t instruction, const value::Value* locals, value::Value* dest)
    {
        try
        {
            *dest = value::Value(ctx->vm->getLambdaExecutor()->create(
                *ctx->program, ctx->program->getInstruction(instruction), locals));
        }
        catch (...)
        {
            keepPendingException(ctx);
        }
    }

    void jit_share_local(JitContext* ctx, uint64_t slot, const value::Value* local)
    {
        auto& callStack = ctx->vm->getCallStackMutable();
        if (!callStack.empty() && callStack.back().sharedFrame)
            callStack.back().sharedFrame->mirrorLocal(slot, *local);
    }
}
