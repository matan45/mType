#include "JitEmissionState.hpp"
#include "JitCompiler_Objects.hpp"
#include "JitHelpers.hpp"
#include <asmjit/x86.h>
#include <cstddef>
#include <cstdint>

// AWAIT in compiled code. A settled promise is replaced by its value; for any
// other a loop goes back to the interpreter, and a function hands its call
// over to a continuation and returns.
namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;

    namespace
    {
        // To `settled` when the promise at `valueAddr` had a value to give.
        void emitJumpIfSettled(JitEmissionState& s, const Gp& valueAddr, const Label& settled)
        {
            auto& cc = s.cc;
            InvokeNode* inv;
            cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_await_settled),
                      FuncSignature::build<int64_t, JitContext*, value::Value*>());
            inv->set_arg(0, s.ctxPtr);
            inv->set_arg(1, valueAddr);
            Gp isSettled = cc.new_gp64();
            inv->set_ret(0, isSettled);
            cc.test(isSettled, isSettled);
            cc.jnz(settled);
        }

        // In an OSR loop a promise that is pending or rejected goes back to
        // the interpreter with the operands below it, and the interpreter runs
        // this AWAIT. (The loop used to run on to its end and then to resume
        // at the AWAIT without its operand.)
        void emitLoopExit(JitEmissionState& s, int valueSlot)
        {
            for (int slot = 0; slot < valueSlot; ++slot)
                emitOsrPushSlot(s, slot, s.slotTypes[static_cast<size_t>(slot)]);
            emitOsrPushSlot(s, valueSlot, SlotType::BOXED);
            (*s.osrExit)(s, s.currentIP);
        }

        // Leaves the function: with the promise of its call when it has to
        // wait, or through the exception exit when the awaited promise is
        // rejected. It never comes back to the settled path, so the operands
        // can be boxed where they are.
        void emitFunctionSuspend(JitEmissionState& s, int valueSlot)
        {
            auto& cc = s.cc;
            for (int slot = 0; slot < valueSlot; ++slot)
            {
                const SlotType type = s.slotTypes[static_cast<size_t>(slot)];
                if (!isBoxedSlotType(type)) emitBoxInPlace(s, slot, type);
            }
            Gp locals = cc.new_gp64();
            cc.mov(locals, s.localsBase);
            Gp localCount = cc.new_gp64();
            cc.mov(localCount, static_cast<int64_t>(s.localCount));
            Gp operands = cc.new_gp64();
            cc.mov(operands, s.boxedBase);
            Gp operandCount = cc.new_gp64();
            cc.mov(operandCount, static_cast<int64_t>(valueSlot + 1));
            Gp ipReg = cc.new_gp64();
            cc.mov(ipReg, static_cast<int64_t>(s.currentIP));

            InvokeNode* inv;
            cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_await_suspend),
                      FuncSignature::build<void, JitContext*, value::Value*, size_t, value::Value*, size_t, uint64_t>());
            inv->set_arg(0, s.ctxPtr);
            inv->set_arg(1, locals);
            inv->set_arg(2, localCount);
            inv->set_arg(3, operands);
            inv->set_arg(4, operandCount);
            inv->set_arg(5, ipReg);
            emitPendingExceptionExit(s);
            if (!s.hasSuspendExit)
            {
                s.suspendExitLabel = cc.new_label();
                s.hasSuspendExit = true;
            }
            cc.jmp(s.suspendExitLabel);
        }
    }

    bool emitAwaitOp(JitEmissionState& s)
    {
        if (!s.usesBoxedTypes || s.stackDepth <= 0)
        {
            s.compileFailed = true;
            return true;
        }

        auto& cc = s.cc;
        flushAllHints(s);

        const int stackIdx = s.stackDepth - 1;
        const SlotType valueType = popType(s);
        Gp valueAddr = cc.new_gp64();
        cc.lea(valueAddr, Mem(s.boxedBase, static_cast<int32_t>(stackIdx * JitEmissionState::VALUE_SIZE)));
        emitBoxOrCopy(s, valueAddr, stackIdx, valueType);

        // The settled Promise<Int>, by far the most frequent: its payload is
        // the value, only the tag changes.
        Label other = cc.new_label();
        Label settled = cc.new_label();
        Gp tag = cc.new_gp32();
        cc.movzx(tag, byte_ptr(valueAddr, 0));
        cc.cmp(tag, static_cast<int32_t>(value::ValueType::PROMISE_INT));
        cc.jne(other);
        cc.mov(byte_ptr(valueAddr, 0), static_cast<int32_t>(value::ValueType::INT));
        cc.jmp(settled);

        cc.bind(other);
        emitJumpIfSettled(s, valueAddr, settled);
        if (s.osrExit)
            emitLoopExit(s, stackIdx);
        else
            emitFunctionSuspend(s, stackIdx);
        cc.bind(settled);

        s.slotTypes.push_back(SlotType::BOXED);
        return true;
    }
}
