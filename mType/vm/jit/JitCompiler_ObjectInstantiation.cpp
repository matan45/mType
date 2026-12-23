#include "JitEmissionState.hpp"
#include "JitCompiler_Objects.hpp"
#include "JitHelpers.hpp"
#include "../bytecode/OpCode.hpp"
#include <asmjit/x86.h>
#include <cstddef>
#include <cstdint>

namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;
    using OpCode = bytecode::OpCode;

    namespace
    {
        // MYT-721: a `new` that names its constructor (third operand).
        void emitNewWithConstructor(JitEmissionState& s, const bytecode::BytecodeProgram::Instruction& instr,
                                    const Gp& dest, const Gp& classIndex, const Gp& argCount)
        {
            auto& cc = s.cc;
            Gp signature = cc.new_gp64();
            cc.mov(signature, static_cast<int64_t>(instr.inlineOperands[2]));
            Gp opcode = cc.new_gp64();
            cc.mov(opcode, static_cast<int64_t>(instr.opcode));
            InvokeNode* inv;
            cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_new_with_constructor),
                      FuncSignature::build<void, value::Value*, JitContext*,
                          uint32_t, size_t, uint32_t, uint32_t>());
            inv->set_arg(0, dest);
            inv->set_arg(1, s.ctxPtr);
            inv->set_arg(2, classIndex);
            inv->set_arg(3, argCount);
            inv->set_arg(4, signature);
            inv->set_arg(5, opcode);
        }
    }

    bool emitNewObjectOp(JitEmissionState& s,
                         const bytecode::BytecodeProgram::Instruction& instr)
    {
        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        uint32_t classIndex = static_cast<uint32_t>(instr.inlineOperands[0]);
        size_t argCount = instr.inlineOperands[1];
        if (argCount > JitContext::MAX_CALL_ARGS)
        {
            s.compileFailed = true;
            return true;
        }
        emitBoxCallArgs(s, argCount);
        emitPopAndDestroyArgs(s, argCount);
        Gp dest = cc.new_gp64();
        cc.lea(dest, Mem(s.boxedBase, static_cast<int32_t>(s.stackDepth * valueSize)));
        Gp ciReg = cc.new_gp64();
        cc.mov(ciReg, static_cast<int64_t>(classIndex));
        Gp acReg = cc.new_gp64();
        cc.mov(acReg, static_cast<int64_t>(argCount));
        if (instr.numOperands() > 2)
        {
            emitNewWithConstructor(s, instr, dest, ciReg, acReg);
        }
        else
        {
            InvokeNode* inv;
            const uint64_t helper =
                (instr.opcode == OpCode::NEW_VALUE_OBJECT)
                    ? reinterpret_cast<uint64_t>(jit_new_value_object)
                    : reinterpret_cast<uint64_t>(jit_new_object);
            cc.invoke(Out(inv), helper,
                      FuncSignature::build<void, value::Value*, JitContext*,
                          uint32_t, size_t>());
            inv->set_arg(0, dest);
            inv->set_arg(1, s.ctxPtr);
            inv->set_arg(2, ciReg);
            inv->set_arg(3, acReg);
        }
        s.slotTypes.push_back(instr.opcode == OpCode::NEW_VALUE_OBJECT
                                  ? SlotType::VALUE_OBJECT
                                  : SlotType::OBJECT);
        s.stackDepth++;
        return true;
    }

    // Dedicated emitter for NEW_STACK. Calls jit_new_stack instead of
    // jit_new_object so the produced Value carries STACK_OBJECT (when the VM
    // hits the trivial-ctor fast path) and avoids the shared_ptr control block
    // + GC register costs.
    bool emitNewStackOp(JitEmissionState& s,
                         const bytecode::BytecodeProgram::Instruction& instr)
    {
        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        uint32_t classIndex = static_cast<uint32_t>(instr.inlineOperands[0]);
        size_t argCount = instr.inlineOperands[1];
        if (argCount > JitContext::MAX_CALL_ARGS)
        {
            s.compileFailed = true;
            return true;
        }
        emitBoxCallArgs(s, argCount);
        emitPopAndDestroyArgs(s, argCount);
        Gp dest = cc.new_gp64();
        cc.lea(dest, Mem(s.boxedBase, static_cast<int32_t>(s.stackDepth * valueSize)));
        Gp ciReg = cc.new_gp64();
        cc.mov(ciReg, static_cast<int64_t>(classIndex));
        Gp acReg = cc.new_gp64();
        cc.mov(acReg, static_cast<int64_t>(argCount));
        if (instr.numOperands() > 2)
        {
            emitNewWithConstructor(s, instr, dest, ciReg, acReg);
        }
        else
        {
            InvokeNode* inv;
            cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_new_stack),
                      FuncSignature::build<void, value::Value*, JitContext*,
                          uint32_t, size_t>());
            inv->set_arg(0, dest);
            inv->set_arg(1, s.ctxPtr);
            inv->set_arg(2, ciReg);
            inv->set_arg(3, acReg);
        }
        s.slotTypes.push_back(SlotType::STACK_OBJECT);
        s.stackDepth++;
        return true;
    }

    // Per-scope NEW_STACK release. Both are single cc.invoke ops — keeps the
    // emit site cheap and lets the runtime helper handle the cold cases
    // (full scope-stack, empty slice, etc.).
    bool emitStackScopeEnterOp(JitEmissionState& s)
    {
        auto& cc = s.cc;
        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_stack_scope_enter),
                  FuncSignature::build<void, JitContext*>());
        inv->set_arg(0, s.ctxPtr);
        return true;
    }

    bool emitStackScopeLeaveOp(JitEmissionState& s)
    {
        auto& cc = s.cc;
        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_stack_scope_leave),
                  FuncSignature::build<void, JitContext*>());
        inv->set_arg(0, s.ctxPtr);
        return true;
    }

    bool emitCreatePromiseOp(JitEmissionState& s)
    {
        if (!s.usesBoxedTypes || s.stackDepth <= 0)
        {
            s.compileFailed = true;
            return true;
        }

        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        flushAllHints(s);

        const int stackIdx = s.stackDepth - 1;
        SlotType valueType = popType(s);
        Gp valueAddr = cc.new_gp64();
        cc.lea(valueAddr, Mem(s.boxedBase, static_cast<int32_t>(stackIdx * valueSize)));
        emitBoxOrCopy(s, valueAddr, stackIdx, valueType);

        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_create_promise),
                  FuncSignature::build<void, JitContext*, value::Value*>());
        inv->set_arg(0, s.ctxPtr);
        inv->set_arg(1, valueAddr);

        s.slotTypes.push_back(SlotType::BOXED);
        return true;
    }

    bool emitObjectToValueCreatePromiseOp(JitEmissionState& s)
    {
        if (!s.usesBoxedTypes || s.stackDepth <= 0)
        {
            s.compileFailed = true;
            return true;
        }

        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        flushAllHints(s);

        const int stackIdx = s.stackDepth - 1;
        SlotType valueType = popType(s);
        Gp valueAddr = cc.new_gp64();
        cc.lea(valueAddr, Mem(s.boxedBase, static_cast<int32_t>(stackIdx * valueSize)));
        emitBoxOrCopy(s, valueAddr, stackIdx, valueType);

        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_object_to_value_create_promise),
                  FuncSignature::build<void, JitContext*, value::Value*>());
        inv->set_arg(0, s.ctxPtr);
        inv->set_arg(1, valueAddr);

        s.slotTypes.push_back(SlotType::BOXED);
        return true;
    }

    // MYT-601: post-invoke exit for helpers that stash an error on
    // ctx->pendingException (failed calls, INSTANCEOF_TYPEPARAM /
    // CAST_TYPEPARAM). Without it compiled code ran on with the failed
    // call's placeholder result and crashed on the next dereference. Lazily
    // allocates the shared exit label; emitFunctionBody / emitOSRBody bind it
    // after the codegen loop with a state-independent cleanup epilogue, so
    // the caller (or OSRManager, which rethrows before any write-back) sees
    // the pending exception on return.
    asmjit::Label pendingExceptionExitLabel(JitEmissionState& s)
    {
        if (!s.hasAwaitDeoptExit)
        {
            s.functionDeoptExitLabel = s.cc.new_label();
            s.hasAwaitDeoptExit = true;
        }
        return s.functionDeoptExitLabel;
    }

    void emitStatusExit(JitEmissionState& s, Gp status)
    {
        s.cc.test(status, status);
        s.cc.jnz(pendingExceptionExitLabel(s));
    }

    void emitRuntimeErrorExit(JitEmissionState& s, JitRuntimeError kind)
    {
        auto& cc = s.cc;
        Gp ip = cc.new_gp64();
        cc.mov(ip, static_cast<int64_t>(s.currentIP));
        Gp kindReg = cc.new_gp64();
        cc.mov(kindReg, static_cast<int64_t>(kind));
        InvokeNode* inv = nullptr;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_raise_runtime_error),
                  FuncSignature::build<int64_t, JitContext*, uint64_t, uint32_t>());
        inv->set_arg(0, s.ctxPtr);
        inv->set_arg(1, ip);
        inv->set_arg(2, kindReg);
        cc.jmp(pendingExceptionExitLabel(s));
    }

    // MYT-625: THROW. The exception stays in its boxed stack slot:
    // jit_throw_value copies it into the UserException it stores on
    // ctx->pendingException, and the shared exit's emitCleanup destroys every
    // boxed slot, so the slot is released exactly once and not here. Only an
    // OBJECT or unknown boxed Value can be an Exception; anything else (a
    // stack-promoted object must never escape) leaves the function to the VM.
    bool emitThrowOp(JitEmissionState& s)
    {
        const SlotType thrown = topType(s);
        if (!s.usesBoxedTypes || (thrown != SlotType::OBJECT && thrown != SlotType::BOXED))
        {
            s.compileFailed = true;
            return true;
        }
        auto& cc = s.cc;
        flushAllHints(s);
        Gp addr = cc.new_gp64();
        cc.lea(addr, Mem(s.boxedBase,
                         static_cast<int32_t>((s.stackDepth - 1) * JitEmissionState::VALUE_SIZE)));
        Gp ip = cc.new_gp64();
        cc.mov(ip, static_cast<int64_t>(s.currentIP));
        InvokeNode* inv = nullptr;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_throw_value),
                  FuncSignature::build<int64_t, JitContext*, const value::Value*, uint64_t>());
        inv->set_arg(0, s.ctxPtr);
        inv->set_arg(1, addr);
        inv->set_arg(2, ip);
        cc.jmp(pendingExceptionExitLabel(s));
        // The interpreter pops the exception; keep the emitter's model in step
        // for the (unreachable from here) code that follows.
        popType(s);
        s.stackDepth--;
        s.unreachable = true;
        return true;
    }

    void emitPendingExceptionExit(JitEmissionState& s)
    {
        emitJumpIfPendingException(s, pendingExceptionExitLabel(s));
    }

    // MYT-613: this test runs after every helper that can fail and at the
    // head of every OSR-compiled loop iteration. It was a call to
    // jit_has_pending_exception each time: in a loop of plain integer
    // arithmetic that call was a large part of the iteration, and its cost
    // moved with where the linker happened to put the helper, so such
    // benchmarks shifted by several percent between builds that changed
    // nothing in the JIT.
    void emitJumpIfPendingException(JitEmissionState& s, const Label& target, bool whenPending)
    {
        auto& cc = s.cc;
        if (pendingExceptionReadsAsFirstWord())
        {
            cc.cmp(qword_ptr(s.ctxPtr, offsetof(JitContext, pendingException)), 0);
            if (whenPending) cc.jne(target); else cc.je(target);
            return;
        }
        InvokeNode* checkInv = nullptr;
        cc.invoke(Out(checkInv),
                  reinterpret_cast<uint64_t>(jit_has_pending_exception),
                  FuncSignature::build<int64_t, const JitContext*>());
        checkInv->set_arg(0, s.ctxPtr);
        Gp pendingResult = cc.new_gp64();
        checkInv->set_ret(0, pendingResult);
        cc.test(pendingResult, pendingResult);
        if (whenPending) cc.jnz(target); else cc.jz(target);
    }

    namespace
    {
        void emitFunctionAwait(JitEmissionState& s, const Gp& valueAddr)
        {
            auto& cc = s.cc;
            Gp ipReg = cc.new_gp64();
            cc.mov(ipReg, static_cast<int64_t>(s.currentIP));

            InvokeNode* inv;
            cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_await),
                      FuncSignature::build<void, JitContext*, value::Value*, uint64_t>());
            inv->set_arg(0, s.ctxPtr);
            inv->set_arg(1, valueAddr);
            inv->set_arg(2, ipReg);
            emitPendingExceptionExit(s);
        }

        // In an OSR loop a promise that is pending or rejected goes back to
        // the interpreter with the operands below it, and the interpreter runs
        // this AWAIT. (The loop used to run on to its end and then to resume
        // at the AWAIT without its operand.)
        void emitOsrAwait(JitEmissionState& s, const Gp& valueAddr, int valueSlot, const Label& settled)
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

            for (int slot = 0; slot < valueSlot; ++slot)
                emitOsrPushSlot(s, slot, s.slotTypes[static_cast<size_t>(slot)]);
            emitOsrPushSlot(s, valueSlot, SlotType::BOXED);
            (*s.osrExit)(s, s.currentIP);
        }
    }

    // AWAIT is shaped like CREATE_PROMISE: TOS holds the Value to resolve,
    // helper rewrites it in place. The Phase 2a fast path inlines the
    // PROMISE_INT unwrap (the dominant bench case) so it skips both cc.invoke
    // sites. Any non-PROMISE_INT tag falls through to the helper, which still
    // handles fulfilled heap promises and the deopt-stash path.
    //
    // jit_await stashes OSRDeoptException on ctx->pendingException instead of
    // throwing (the throw form crashed silently on Windows x64 — no PE unwind
    // data registered for the asmjit frame). After the cc.invoke we emit a
    // jit_has_pending_exception check and jump to the per-function deopt-exit
    // label on hit. executeCallWithJit / executeCallFastWithJit detect the
    // stashed exception after jitCode returns and route to the interpreter.
    bool emitAwaitOp(JitEmissionState& s)
    {
        if (!s.usesBoxedTypes || s.stackDepth <= 0)
        {
            s.compileFailed = true;
            return true;
        }

        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        flushAllHints(s);

        const int stackIdx = s.stackDepth - 1;
        SlotType valueType = popType(s);
        Gp valueAddr = cc.new_gp64();
        cc.lea(valueAddr, Mem(s.boxedBase, static_cast<int32_t>(stackIdx * valueSize)));
        emitBoxOrCopy(s, valueAddr, stackIdx, valueType);

        Label slowLabel = cc.new_label();
        Label joinLabel = cc.new_label();

        // Phase 2a inline fast path. Load the tag byte at offset 0 and compare
        // to PROMISE_INT. Match: rewrite the tag byte to INT in place — the
        // int64 payload at offset 8 is already the resolved value, no further
        // mutation required. Miss: fall through to the helper.
        Gp tagReg = cc.new_gp32();
        cc.movzx(tagReg, byte_ptr(valueAddr, 0));
        cc.cmp(tagReg, static_cast<int32_t>(value::ValueType::PROMISE_INT));
        cc.jne(slowLabel);
        cc.mov(byte_ptr(valueAddr, 0),
               static_cast<int32_t>(value::ValueType::INT));
        cc.jmp(joinLabel);

        cc.bind(slowLabel);
        if (s.osrExit)
            emitOsrAwait(s, valueAddr, stackIdx, joinLabel);
        else
            emitFunctionAwait(s, valueAddr);
        cc.bind(joinLabel);

        s.slotTypes.push_back(SlotType::BOXED);
        return true;
    }
}
