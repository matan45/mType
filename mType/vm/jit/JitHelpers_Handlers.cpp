#include "JitHandlerPads.hpp"

#include <algorithm>
#include <exception>
#include <memory>
#include <span>
#include "JitContext.hpp"
#include "JitHelpers.hpp"
#include "../bytecode/OpCode.hpp"
#include "../runtime/VirtualMachine.hpp"
#include "../../errors/UserException.hpp"

namespace vm::jit
{
    using OpCode = bytecode::OpCode;

    namespace
    {
        void clearSlots(std::span<value::Value> slots)
        {
            for (auto& slot : slots) slot = value::Value(std::monostate{});
        }

        // CATCH and FINALLY name the scopes of stack objects that are open
        // around their `try`.
        void leaveStackScopes(const JitContext& ctx, size_t handler)
        {
            const auto& entry = ctx.program->getInstruction(handler);
            const size_t depth = entry.inlineOperands[entry.opcode == OpCode::CATCH ? 1 : 0];
            auto& callStack = ctx.vm->getCallStackMutable();
            if (!callStack.empty()) callStack.back().unwindStackObjectScopes(ctx.stackScopeBase + depth);
        }
    }

    uint64_t jit_enter_handler(JitContext* ctx, const bytecode::ExceptionTable* table, uint64_t instruction,
                               uint64_t end, value::Value* operands, size_t operandCount,
                               value::Value* inlined, size_t inlinedCount)
    {
        value::Value thrown;
        uint64_t handler = kNoHandler;
        try
        {
            std::rethrow_exception(ctx->pendingException);
        }
        catch (const errors::UserException& e)
        {
            const auto* entry = table->findHandler(instruction, e.getExceptionTypeName(), e.getExceptionValue());
            if (entry) handler = entry->hasCatchHandler() ? entry->catchIP : entry->finallyIP;
            thrown = e.getExceptionValue();
        }
        catch (...)
        {
            return kNoHandler;
        }
        if (handler >= end) return kNoHandler;

        ctx->pendingException = nullptr;
        ctx->inlinedCallingClassDepth = 0;
        clearSlots({operands, operandCount});
        clearSlots({inlined, inlinedCount});
        leaveStackScopes(*ctx, handler);
        operands[0] = thrown;
        return handler;
    }
}
