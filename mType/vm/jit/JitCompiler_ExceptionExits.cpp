#include "JitEmissionState.hpp"
#include "JitCompiler_Objects.hpp"
#include "JitHelpers.hpp"
#include "../bytecode/OpCode.hpp"
#include <asmjit/x86.h>
#include <cstddef>
#include <cstdint>

// How compiled code goes on when an instruction has raised an exception.
namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;

    // MYT-601: post-invoke exit for helpers that stash an error on
    // ctx->pendingException (failed calls, INSTANCEOF_TYPEPARAM /
    // CAST_TYPEPARAM). Without it compiled code ran on with the failed
    // call's placeholder result and crashed on the next dereference. Lazily
    // allocates the shared exit label; emitFunctionBody / emitOSRBody bind it
    // after the codegen loop with a state-independent cleanup epilogue, so
    // the caller (or OSRManager, which rethrows before any write-back) sees
    // the pending exception on return.
    asmjit::Label exceptionLeaveLabel(JitEmissionState& s)
    {
        if (!s.hasAwaitDeoptExit)
        {
            s.functionDeoptExitLabel = s.cc.new_label();
            s.hasAwaitDeoptExit = true;
        }
        return s.functionDeoptExitLabel;
    }

    asmjit::Label pendingExceptionExitLabel(JitEmissionState& s)
    {
        if (const auto pad = s.handlerPads.padFor(s)) return *pad;
        return exceptionLeaveLabel(s);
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
        InvokeNode* inv = nullptr;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_throw_value),
                  FuncSignature::build<int64_t, JitContext*, const value::Value*>());
        inv->set_arg(0, s.ctxPtr);
        inv->set_arg(1, addr);
        cc.jmp(pendingExceptionExitLabel(s));
        // The interpreter pops the exception; keep the emitter's model in step
        // for the (unreachable from here) code that follows.
        popType(s);
        s.stackDepth--;
        s.unreachable = true;
        return true;
    }

    // An exception that was stored on any way here makes the slot boxed. With
    // another type nothing in the `try` can raise one in compiled code, and the
    // test of the exit kind in front of this never leads here.
    static void emitRethrowOfNothing(JitEmissionState& s)
    {
        s.cc.jmp(exceptionLeaveLabel(s));
        popType(s);
        s.stackDepth--;
        s.unreachable = true;
    }

    bool emitRethrowOp(JitEmissionState& s)
    {
        if (!isBoxedSlotType(topType(s)))
        {
            emitRethrowOfNothing(s);
            return true;
        }
        if (!s.usesBoxedTypes)
        {
            s.compileFailed = true;
            return true;
        }
        auto& cc = s.cc;
        flushAllHints(s);
        Gp addr = cc.new_gp64();
        cc.lea(addr, Mem(s.boxedBase,
                         static_cast<int32_t>((s.stackDepth - 1) * JitEmissionState::VALUE_SIZE)));
        InvokeNode* inv = nullptr;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_rethrow_value),
                  FuncSignature::build<int64_t, JitContext*, const value::Value*>());
        inv->set_arg(0, s.ctxPtr);
        inv->set_arg(1, addr);
        cc.jmp(pendingExceptionExitLabel(s));
        popType(s);
        s.stackDepth--;
        s.unreachable = true;
        return true;
    }

    namespace
    {
#ifdef NDEBUG
        constexpr bool kFindMissedExits = false;
#else
        constexpr bool kFindMissedExits = true;
#endif
    }

    void emitMissedExitCheck(JitEmissionState& s)
    {
        if (!kFindMissedExits || s.compileFailed || s.unreachable) return;
        auto& cc = s.cc;
        Label nothingPending = cc.new_label();
        emitJumpIfPendingException(s, nothingPending, false);
        Gp instruction = cc.new_gp64();
        cc.mov(instruction, static_cast<int64_t>(s.currentIP));
        InvokeNode* inv = nullptr;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_missed_exit),
                  FuncSignature::build<void, const JitContext*, uint64_t>());
        inv->set_arg(0, s.ctxPtr);
        inv->set_arg(1, instruction);
        cc.bind(nothingPending);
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
}
