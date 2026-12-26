#pragma once
#include "SlotType.hpp"
#include "JitFrameExtent.hpp"
#include "JitHandlerPads.hpp"
#include "JitJoinState.hpp"
#include "JitOperandDepth.hpp"
#include <cstddef>
#include <cstdint>
#include "JitContext.hpp"
#include "JitHelpers.hpp"
#include "LoopProfiler.hpp"
#include "../bytecode/BytecodeProgram.hpp"
#include "../bytecode/LambdaCaptures.hpp"
#include "../bytecode/OpCode.hpp"
#include <asmjit/x86.h>
#include <map>
#include <set>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <functional>

namespace vm::jit
{
    class JitCodeCache;
    struct InlineDecisionCounters;
    struct JitPlaceNote;
    namespace ic { class TypeFeedbackCollector; }
    enum class CmpOp { EQ, NE, LT, GT, LE, GE };

    // MYT-163 (Phase F-a): one InlineFrame per active inlined call site on the
    // current emission path. F-a only ever pushes depth 1 (straight-line MONO
    // callees); the vector is kept so F-b can stack nested inlines without
    // further state-shape churn.
    struct InlineFrame
    {
        const bytecode::BytecodeProgram::FunctionMetadata* calleeMeta = nullptr;
        // First local slot, in the caller's locals[] layout, reserved for the
        // inlined callee's locals. The callee's slot N maps to caller slot
        // (N + localsBaseSlot).
        size_t localsBaseSlot = 0;
        // Where caller's emission resumes after the inlined body runs. Bound
        // at emit time by tryEmitInlinedMethodCall.
        asmjit::Label inlineEndLabel;
        // Runtime stack slot where the caller expects the inlined call's
        // return value to land (boxed operand stack index in both modes).
        int returnResultStackIdx = -1;
        // MYT-164 (Phase F-b): asmjit labels keyed by callee-local target IP,
        // populated by tryEmitInlinedMethodCall's pre-scan over the callee's
        // bytecode range. JUMP-family emitters in JitCompiler_ControlFlow.cpp
        // consult the top-of-stack frame's map before falling back to the
        // outer function's s.labels / onExit path.
        std::unordered_map<size_t, asmjit::Label> localJumpLabels;
        // As JitEmissionState::backwardTargets, for the callee.
        std::unordered_set<size_t> backwardTargets;
        // MYT-743: the callee's name in a stack trace, and the call it is
        // inlined for (noteInlinedCallee).
        bytecode::FunctionNameHandle calleeName = bytecode::INVALID_FN_HANDLE;
        const JitPlaceNote* calledAt = nullptr;
        // The instruction of that call.
        size_t callIP = 0;
    };

    // MYT-211: virtual-register operand-stack cache. The interpreter's JIT
    // historically materialized every push/pop through Mem(stackBase, depth*8),
    // which left the asmjit register allocator no liberty to coalesce adjacent
    // ops — every arithmetic instruction round-tripped through L1. A SlotHint
    // records that a stack slot's current value is also live in a virtreg so
    // the next consumer can skip the memory load. When `dirty == true` the
    // memory at the slot is stale relative to the register; the consumer must
    // either consume from the register or flushSlot(...) before reading
    // memory directly. When `isConstant == true`, the slot holds a known
    // immediate value (PUSH_INT / PUSH_BOOL); shift-range checks and other
    // peephole folds key off this. Hints are only published in the !boxed
    // path (s.usesBoxedTypes == false) — the boxed value-stack pipeline is
    // unchanged. Non-hint-aware emitters call flushAllHints(s) at entry to
    // make memory coherent, so they continue to read Mem(stackBase, ...)
    // exactly as before.
    struct SlotHint
    {
        asmjit::x86::Gp gp;            // Gp virtreg, valid when valid && !isXmm
        asmjit::x86::Vec xmm;          // Xmm virtreg, valid when valid && isXmm
        int64_t constValue = 0;        // populated when isConstant
        bool valid = false;            // true if gp/xmm holds the slot's value
        bool dirty = false;            // memory stale vs register
        bool isXmm = false;            // value is in xmm (FLOAT) rather than gp
        bool isConstant = false;       // constValue holds the slot's value
    };

    struct JitEmissionState;
    using ExitHandler = std::function<void(JitEmissionState& s, size_t target)>;

    struct JitEmissionState
    {
        asmjit::x86::Compiler& cc;

        asmjit::x86::Gp ctxPtr;
        asmjit::x86::Gp localsBase;
        asmjit::x86::Gp stackBase;
        asmjit::x86::Gp boxedBase;
        asmjit::x86::Gp progPtr;

        bool usesBoxedTypes;
        size_t localCount;
        size_t localStride;

        JitOperandDepth stackDepth;
        std::vector<SlotType> slotTypes;
        // MYT-211: per-stack-slot hint cache, sized in lockstep with stackDepth.
        // Only populated when !usesBoxedTypes; in boxed mode left empty so all
        // accesses go through memory exactly as before.
        std::vector<SlotHint> slotHints;
        // MYT-211: read-only locals hoisted to virtregs at OSR-prologue end.
        // emitLoadLocal short-circuits to slotHints with the cached reg when
        // the slot index is present here. STORE_LOCAL to a hoisted slot is
        // a programming error (the slot would not have been hoisted) — guarded
        // by an explicit check at population time.
        std::unordered_map<size_t, asmjit::x86::Gp> invariantIntLocals;
        std::unordered_map<size_t, asmjit::x86::Vec> invariantFloatLocals;
        std::unordered_map<size_t, SlotType> localTypes;
        bool compileFailed = false;
        // The opcode being emitted: when compileFailed is set, the one that
        // failed, for --jit-stats (MYT-148, MYT-738).
        uint8_t emittedOpcode = 0;
        size_t currentIP = 0;
        std::unordered_map<size_t, asmjit::Label> labels;

        const bytecode::BytecodeProgram& program;

        ic::TypeFeedbackCollector* typeFeedback = nullptr;

        struct CachedArrayInfo {
            asmjit::x86::Gp dataPtr;
            asmjit::x86::Gp length;
        };
        std::unordered_map<int, CachedArrayInfo> arrayInfoCache;
        std::unordered_set<size_t> backEdgeTargets;

        // MYT-172 AC #3: counters bumped from emitted code on the inline
        // field-IC fast path (hits) and slow path (misses). Pointers are
        // baked as immediates by tryEmitInlinedFieldGet; the counters
        // themselves live on JitCompiler. Placed after backEdgeTargets so
        // the existing positional brace-init in JitCompiler_Core/_OSR.cpp
        // stays untouched (these get default-initialized to nullptr and
        // are then assigned via s.inlineFieldICHits = &this->...).
        uint64_t* inlineFieldICHits = nullptr;
        uint64_t* inlineFieldICMisses = nullptr;

        // MYT-191: separate SET-site counters, plumbed the same way.
        uint64_t* inlineFieldSetICHits = nullptr;
        uint64_t* inlineFieldSetICMisses = nullptr;

        // MYT-210 (fills MYT-179 stub): per-decision inline-eligibility
        // counters, bumped at compile time inside tryEmitInlinedMethodCall
        // after checkInlineEligibility returns. Pointer-to-shared instance
        // owned by JitCompiler.
        InlineDecisionCounters* inlineDecisions = nullptr;

        // Instructions of callees this body may still inline: with its own
        // they stay near JitCompiler::MAX_COMPILED_INSTRUCTIONS.
        size_t inlineBudget = 0;

        // MYT-163: name of the top-level function currently being compiled.
        // Used by InlineAnalysis::checkInlineEligibility to reject self-recursive
        // inline candidates. Empty for OSR emission (self-recursion already
        // guarded by loop-specific logic).
        std::string currentCompilingFn;

        // MYT-251: explicit OSR-context signal. Replaces the prior
        // `currentCompilingFn.empty()` heuristic — set true by
        // setupOSRFrame's caller (compileLoopOSR) and false (default) for
        // function-level emission via setupCompilationFrame. Sites that
        // need to vary behavior between OSR and function-level should read
        // this directly instead of testing currentCompilingFn for emptiness.
        bool isOSRCompilation = false;

        // MYT-163: active inline frames on the current emission path. Size 0
        // when emitting top-level caller code. LOAD_LOCAL / STORE_LOCAL consult
        // inlineLocalsBase (mirroring inlineStack.back().localsBaseSlot during
        // an active inline) to remap the callee's local indices.
        std::vector<InlineFrame> inlineStack;
        size_t inlineLocalsBase = 0;

        // MYT-185/186/187: snapshot of the popped slotTypes top at every
        // RETURN_VALUE emission, set BEFORE emitReturnValueOp calls popType,
        // so inline onExit handlers can tell whether the return value lives
        // in boxedBase (isBoxedSlotType true) or stackBase (INT/FLOAT/BOOL).
        // The materialize helper boxes the latter, so that the fast path ends
        // as the slow path's emitReturnValueCopyBoxed does.
        SlotType lastReturnSlotType = SlotType::BOXED;

        // Self-recursive tail-call optimization: entry label for the function
        // body, bound in emitFunctionBody right before emitCodegenLoop begins.
        // CALL / CALL_FAST emitters detect `return self(...)` shapes and lower
        // them to an argument-overwrite + jmp to this label, collapsing
        // tail recursion into a tight loop (e.g. gcd in recursive.mt). OSR-
        // compiled frames leave this unbound and set selfTailCallEnabled=false
        // so the emitter falls through to the generic helper invoke.
        asmjit::Label functionEntryLabel;
        asmjit::x86::Gp tailCallCounter;  // MYT-226: per-frame depth counter
        bool selfTailCallEnabled = true;

        // MYT-601: also the pending-exception exit for failed calls and
        // type-parameter helpers (emitPendingExceptionExit), in function and
        // OSR loop compiles; emitOSRBody binds it too.
        // MYT-268: AWAIT leaves through it when jit_await stashed the
        // promise's rejection. Allocated lazily by the first check that needs
        // it; emitFunctionBody binds it after emitCodegenLoop and emits
        // emitCleanup + cc.ret. Only one cleanup epilogue per function,
        // mirroring the OSR path's single osrExit lambda. hasAwaitDeoptExit is true once
        // the label has been created (not yet bound — cc.bind happens
        // later in emitFunctionBody).
        asmjit::Label functionDeoptExitLabel;
        bool hasAwaitDeoptExit = false;

        // MYT-207: self-recursive direct-call optimization for NON-tail sites.
        // selfFuncCallLabel == FuncNode->label() of the currently compiling
        // function — emitted by `cc.invoke(label, ...)` in tryEmitSelfDirectCall
        // to skip jit_call_function's dispatch overhead (CallFrame push,
        // JitContext zero-init, exception-frame setup). The recursive depth is
        // not bounded by the CallFrame stack, nor is it in a tail-call loop.
        // OSR frames disable this (their func->label() points at the OSR
        // prelude, not the function prologue).
        asmjit::Label selfFuncCallLabel;
        bool selfDirectCallEnabled = true;

        // MYT-207: counters bumped at compile time inside tryEmitSelfTailCall
        // and tryEmitSelfDirectCall. Pointers owned by JitCompiler; assigned
        // in emitFunctionBody. Default null so OSR / unit tests that don't
        // wire them stay safe via a null guard at the increment site.
        uint64_t* tailCallsOptimized = nullptr;
        uint64_t* selfDirectCalls = nullptr;

        // MYT-315: JitCodeCache reference so the emitter can do a fresh
        // lookup of a callee's JIT pointer at JIT compile time. The IC-fill
        // populator (InlineCacheExecutor.cpp / JitHelpers_Objects.cpp) sets
        // entry.cachedJit at populate time, but that's typically before the
        // callee tiers up — so the field is null forever on hot benchmarks.
        // Reading freshly from JitCodeCache at compile time catches callees
        // JIT'd later via MYT-314 function-entry tier-up. Assigned by
        // emitFunctionBody / emitOSRBody after JitEmissionState construction.
        // Placed at the end of the struct so the positional brace-init at
        // the two construction sites (JitCompiler_Core.cpp / _OSR.cpp) is
        // unaffected and the field default-inits to nullptr.
        JitCodeCache* codeCache = nullptr;

        // Control-flow joins (JitCompiler_Joins.hpp): what the jumps emitted so
        // far left for their targets, and the operand types that labels which
        // are jumped back to were bound with. `unreachable`: the code above
        // ended in a jump, a return or a throw. Appended last, like codeCache.
        std::map<JoinKey, JitJoinState> pendingJoins;
        std::map<JoinKey, std::vector<SlotType>> boundJoins;
        // Labels that were bound for a jump of code that is still to come.
        std::set<JoinKey> awaitedJumps;
        std::unordered_set<size_t> backwardTargets;
        JitJoinFacts* joinFacts = nullptr;
        bool unreachable = false;
        // The compiled function returns void: callers discard its result.
        bool returnsVoid = false;
        bool isAsyncFunction = false;
        // OSR only: leaves the loop for the interpreter at a bytecode offset.
        const ExitHandler* osrExit = nullptr;
        // What the frame is cut down to once the body is emitted.
        JitFrameExtent frameExtent;
        // Compiled `try`: where a failed instruction goes on.
        JitHandlerPads handlerPads;
        // What the lambdas of the function (or of the one around the loop) do
        // with its variables.
        bytecode::LambdaCaptures lambdas;
        // OSR only: the frame slots the loop was handed, in order (LoopLocals.hpp).
        std::vector<size_t> loopLocals;

        // MYT-251 step 2: constants widened (64 → 256, 32 → 96) alone, with
        // the MYT-248/249/250 workaround (s.currentCompilingFn.empty() bail
        // in tryEmitInlinedMethodCall) still active. While the workaround
        // is in place OSR-loop inlining doesn't fire — these wider budgets
        // only affect frame sizing in setupOSRFrame and
        // setupCompilationFrame. Step 3 plumbs in the peak-scan guards on
        // function-level inlining; step 4 removes the workaround and lets
        // OSR-emitted bodies inline again.
        static constexpr size_t MAX_OP_STACK = 256;
        static constexpr size_t VALUE_SIZE = sizeof(value::Value);

        // MYT-251 step 2: see MAX_OP_STACK comment.
        static constexpr size_t INLINE_LOCALS_SLACK = 96;
    };

    // MYT-251: bounds-check stackDepth bumps in JIT emit. Belt-and-suspenders
    // against the bug class fixed by MYT-248/249/250 — if a future emit path
    // would push past MAX_OP_STACK, mark compileFailed so the JIT bails
    // cleanly instead of emitting code that overrun cc.new_stack at runtime.
    // Out-of-bounds writes into the asmjit-allocated frame trip MSVC /GS
    // instrumentation and surface as __fastfail; this guard prevents the
    // operand-stack class of that overrun. MYT-184's separate /GS report
    // (errorLargeExceptionData_pass.mt) was a different root cause — unary
    // INT on a boxed slot, fixed in MYT-321.
    // Returns true when there is room, false (and sets compileFailed) when
    // the push would overflow. Callers must respect the false return —
    // typically by skipping the optimization that prompted the push (e.g.
    // bailing an inline candidate).
    inline bool checkOpStackHeadroom(JitEmissionState& s, int additionalPushes = 1)
    {
        if (static_cast<size_t>(s.stackDepth) + additionalPushes
            > JitEmissionState::MAX_OP_STACK)
        {
            s.compileFailed = true;
            return false;
        }
        return true;
    }

    // MYT-646: the underflow side of checkOpStackHeadroom. A stack model below
    // its base emits writes outside the frame, and slotAt would index
    // slotHints[-1] (a heap write while compiling). Every codegen loop checks
    // it before each instruction, so a future imbalance bails to the
    // interpreter instead of corrupting memory. Returns false (and sets
    // compileFailed) on underflow.
    inline bool checkOpStackFloor(JitEmissionState& s)
    {
        if (s.stackDepth < 0)
        {
            s.compileFailed = true;
            return false;
        }
        return true;
    }

    // MYT-211: virtual-register operand-stack helpers. See SlotHint for the
    // model. All functions are no-ops in boxed mode (s.usesBoxedTypes == true)
    // so the boxed pipeline keeps its memory-only behavior unchanged.
    void publishGpHint(JitEmissionState& s, int stackIdx,
                       asmjit::x86::Gp reg);
    void publishXmmHint(JitEmissionState& s, int stackIdx,
                        asmjit::x86::Vec reg, bool dirty);
    // Record-only variants for emitters that have already written stackBase
    // memory themselves (e.g. emitUnbox in the boxed-mode LOAD_LOCAL path).
    // These ONLY update the hint cache — they don't emit any cc.* instruction.
    void recordGpHint(JitEmissionState& s, int stackIdx, asmjit::x86::Gp reg);
    void recordXmmHint(JitEmissionState& s, int stackIdx, asmjit::x86::Vec reg);
    void publishConstHint(JitEmissionState& s, int stackIdx, int64_t value);
    // consumeGpHint: returns a Gp virtreg holding the slot value. If a hint
    // is published, reuses its register (or materializes a constant). Else
    // emits cc.mov(reg, Mem(stackBase, idx*8)). Always clears the slot's
    // hint after the call so subsequent writes don't believe the slot is
    // still cached.
    asmjit::x86::Gp consumeGpHint(JitEmissionState& s, int stackIdx);
    asmjit::x86::Vec consumeXmmHint(JitEmissionState& s, int stackIdx);
    void flushSlot(JitEmissionState& s, int stackIdx);
    void flushAllHints(JitEmissionState& s);
    void invalidateAllHints(JitEmissionState& s);
    // MYT-611: a hint describes a live operand-stack slot. dropDeadHints drops
    // the hints at and above the stack top (popped slots); every codegen loop
    // calls it before each instruction. clearSlotHint is for an emitter that
    // writes a slot's memory without publishing the register it came from.
    void dropDeadHints(JitEmissionState& s);

    void clearSlotHint(JitEmissionState& s, int stackIdx);
    // MYT-646: PUSH_NULL's emission: a boxed null. The unboxed operand stack
    // has no null; there it is an int 0 that must be discarded (a POP, the
    // return of a void function), and any other use needs boxed mode.
    // Also the result of a call to a void function: the bytecode contract is
    // that every call leaves one value (a void body ends PUSH_NULL;
    // RETURN_VALUE, and a call statement is followed by POP).
    void emitPushNull(JitEmissionState& s);
    void emitBox(JitEmissionState& s, asmjit::x86::Gp destAddr,
                 int stackOff, SlotType type);
    // The raw value of an operand slot into the slot's own place on the boxed stack.
    void emitBoxInPlace(JitEmissionState& s, int stackIdx, SlotType type);
    void emitUnbox(JitEmissionState& s, asmjit::x86::Gp srcAddr,
                   int stackOff, SlotType type);
    void emitEnsureUnboxed(JitEmissionState& s, int stackIdx,
                           SlotType type, SlotType targetType);
    // MYT-738: the int or the bool in an operand slot, whatever the slot's
    // type. The payload of a BOXED slot is in its Value only; it is also left
    // in stackBase, where the target of a short-circuit jump reads a BOOL.
    asmjit::x86::Gp emitOperandPayload(JitEmissionState& s, int stackIdx,
                                       SlotType type, SlotType targetType);
    void emitBoxOrCopy(JitEmissionState& s, asmjit::x86::Gp destAddr,
                       int stackOff, SlotType type);
    SlotType popType(JitEmissionState& s);
    SlotType topType(const JitEmissionState& s);
    void emitCleanup(JitEmissionState& s);
    // MYT-601: post-invoke jump to the compile's pending-exception exit
    // (function and OSR loop compiles; defined in
    // JitCompiler_ExceptionExits.cpp). Used after helpers that stash an
    // error on ctx->pendingException.
    void emitPendingExceptionExit(JitEmissionState& s);
    // MYT-754: debug builds stop after an instruction that raised an exception
    // and went on, because its emitter has no exit after the helper.
    void emitMissedExitCheck(JitEmissionState& s);
    // MYT-613: jumps to `target` when ctx->pendingException is set
    // (`whenPending`) or when it is not. One compare against the context
    // where the exception pointer's layout allows it
    // (pendingExceptionReadsAsFirstWord), the helper call otherwise.
    void emitJumpIfPendingException(JitEmissionState& s, const asmjit::Label& target,
                                    bool whenPending = true);
    // Where the instruction being emitted goes when it has failed: the pad of
    // the `try` around it, else exceptionLeaveLabel. MYT-606: jumped to
    // directly by helpers that report an error through their return value.
    asmjit::Label pendingExceptionExitLabel(JitEmissionState& s);
    // The exit for an exception that the compiled code does not handle (created
    // on first use; bound by the function and OSR compiles).
    asmjit::Label exceptionLeaveLabel(JitEmissionState& s);
    bool emitLambdaOp(JitEmissionState& s);
    // After a store to local `slot`: lambdas that read it by reference see the
    // new value.
    void emitShareLocal(JitEmissionState& s, size_t slot);
    // MYT-608: leave through the pending-exception exit when a helper's
    // returned status is kJitFault (it already stored the error).
    void emitStatusExit(JitEmissionState& s, asmjit::x86::Gp status);

    // MYT-609: the unbox of a boxed operand of a typed arithmetic op (ADD_INT,
    // MUL_FLOAT, ...) or of an INVOKE_INT_* / INVOKE_FLOAT_* op, exactly as the
    // interpreter does it (jit_arith_unbox_*, jit_invoke_unbox_*): the payload
    // into stackBase[stackIdx], an operand of another type to the
    // pending-exception exit. A non-boxed slot is left as it is.
    void emitArithUnboxed(JitEmissionState& s, int stackIdx, SlotType type, SlotType targetType, bool isLeft);
    void emitInvokeUnboxed(JitEmissionState& s, int stackIdx, SlotType type, SlotType targetType,
                           bool isReceiver);
    // MYT-616: an INVOKE_BOOL_* / INVOKE_STRING_* operand that is null leaves
    // through the pending-exception exit with the interpreter's
    // NullPointerException (the Int and Float intrinsics check in their unbox
    // helper). Only a slot on the boxed stack can hold null; `onBoxedStack`
    // says so for an emitter that reads the boxed stack whatever the type.
    void emitInvokeNullCheck(JitEmissionState& s, int stackIdx, SlotType type, bool isReceiver,
                             bool onBoxedStack = false);
    // MYT-609: the interpreter quickened this generic op to a typed one
    // (trySpecializeArithmetic): its operands are not typed, so it compiles as
    // the generic op.
    bool isQuickenedSite(const JitEmissionState& s);
    // MYT-608: raise an interpreter-worded runtime error (JitRuntimeError) at
    // s.currentIP and leave through the pending-exception exit. Emitted on
    // the failing branch of an inline check; control does not come back.
    void emitRuntimeErrorExit(JitEmissionState& s, JitRuntimeError kind);
    void emitGenericBinop(JitEmissionState& s, uint64_t helperFn,
                          SlotType lType, SlotType rType);
    void emitCmp(JitEmissionState& s, CmpOp kind);

    bool emitCoreOps(JitEmissionState& s,
                     const bytecode::BytecodeProgram::Instruction& instr);

    bool emitArithmeticOps(JitEmissionState& s,
                           const bytecode::BytecodeProgram::Instruction& instr);

    bool emitControlFlowOps(JitEmissionState& s,
                            const bytecode::BytecodeProgram::Instruction& instr,
                            const ExitHandler& onExit);

    bool emitArrayOps(JitEmissionState& s,
                      const bytecode::BytecodeProgram::Instruction& instr);

    bool emitObjectOps(JitEmissionState& s,
                       const bytecode::BytecodeProgram::Instruction& instr);

    // Emits one instruction with the emitter that takes it. The compile fails
    // when none does.
    void emitInstruction(JitEmissionState& s,
                         const bytecode::BytecodeProgram::Instruction& instr,
                         const ExitHandler& onExit);

    void emitOsrPushSlot(JitEmissionState& s, int slot, SlotType type);
    void emitValueDestroy(JitEmissionState& s, int slotOffset);
    void emitReturnValueCopyBoxed(JitEmissionState& s);
    // The address of an operand as a Value: its slot, or the argument area of a
    // frame without boxed slots, where `scratchIndex` tells the operands of one
    // instruction apart (JitCompiler_CallArguments.cpp).
    asmjit::x86::Gp emitGetBoxedValueAddr(JitEmissionState& s, int stackIdx, SlotType type, size_t scratchIndex = 0);

    // MYT-163 Phase F-a inline-emission helpers.
    void emitInlineShapeGuard(JitEmissionState& s, int receiverStackIdx,
                              const void* expectedShape, asmjit::Label slowLabel);
    // MYT-346: when `materialiseValueReceiver` is true, the receiver param
    // (i == 0) is materialised from a VALUE_OBJECT source into a fresh temp
    // ObjectInstance written to local-0 via jit_materialise_value_receiver_into_local.
    // The donation tag-reset on the caller's slot still fires. All other
    // parameters take the standard raw-memcpy / primitive-box path.
    void emitInlineLocalCopy(JitEmissionState& s, int receiverStackIdx,
                             size_t localsBaseSlot,
                             const bytecode::BytecodeProgram::FunctionMetadata& callee,
                             bool materialiseValueReceiver = false);

    // MYT-169 (Phase F-a follow-up) Fix B: destroy the boxed inline-local
    // slots that emitInlineLocalCopy aliased via raw memcpy. Emitted at each
    // inline body's exit so the donated shared_ptr ownership is correctly
    // released and the slot is reset to monostate before the next iteration
    // (or the final emitCleanup) runs.
    void emitInlineLocalDestroy(JitEmissionState& s, size_t localsBaseSlot,
                                const bytecode::BytecodeProgram::FunctionMetadata& callee);

    // MYT-185/186/187: at every inline fast-path RETURN_VALUE, converge the
    // runtime physical state with the slow path's emitReturnValueCopyBoxed
    // output (a Value in boxedBase) so the join at endLabel is consistent
    // regardless of which path executed. Dispatch by the snapshotted return
    // SlotType:
    //   - INT/BOOL/FLOAT: value is in stackBase (LOAD_LOCAL/PUSH_INT/ADD_INT
    //     etc. in boxed-mode emission leave primitives raw in stackBase);
    //     box into boxedBase.
    //   - BOXED family: value is in boxedBase already.
    void emitInlineReturnMaterialize(JitEmissionState& s, int receiverStackIdx,
                                     SlotType returnSlotType);

    // MYT-165 Phase F-c inline-emission helpers for POLY guard chains.
    asmjit::x86::Gp emitExtractReceiverClassDef(JitEmissionState& s,
                                                 int receiverStackIdx);
    void emitInlineShapeGuardReusingClassDef(JitEmissionState& s,
                                              asmjit::x86::Gp classDefReg,
                                              const void* expectedShape,
                                              asmjit::Label missLabel);

    // The top `count` operands become the arguments of a call: Values in a row
    // that ctx->callArgs points to. They leave the emitter's operand stack; the
    // callee and JitCallArguments end their life.
    void emitCallArguments(JitEmissionState& s, size_t count);
    // MYT-611: the receiver of a method call with `argCount` arguments is
    // held as a raw primitive (`x.toString()` on an int): it has no Value in
    // the boxed operand stack.
    bool receiverIsPrimitiveSlot(const JitEmissionState& s, size_t argCount);

    void emitLocalsWriteBack(JitEmissionState& s);

    // The declared return type of the function a CALL or CALL_FAST names. Empty
    // when this program does not know the function, one of the embedding
    // program, a plugin or another loaded program: the result can be any Value.
    std::string calledReturnType(const bytecode::BytecodeProgram& program,
                                 const bytecode::BytecodeProgram::Instruction& instr);
    // Whether a frame without boxed slots can take a result of this type.
    bool isUnboxedResult(const std::string& returnType);

    // MYT-316: `selfFnName` lets the scan ask "would the inliner reject
    // self-recursive calls in this function?" Pass the function being
    // compiled (mangled name preferred, plain name fallback) at function-
    // level emit; pass empty in OSR (no static caller identity).
    bool scanOpcodesForBoxedTypes(const bytecode::BytecodeProgram& program,
                                  size_t startOffset, size_t endOffset,
                                  const std::string& selfFnName = std::string());

    std::unordered_map<size_t, asmjit::Label> createJumpLabels(
        asmjit::x86::Compiler& cc, const bytecode::BytecodeProgram& program,
        size_t startOffset, size_t endOffset,
        size_t rangeStart = 0, size_t rangeEnd = SIZE_MAX);

    std::unordered_set<size_t> collectBackEdgeTargets(
        const bytecode::BytecodeProgram& program,
        size_t startOffset, size_t endOffset);

    void emitMemoryInit(asmjit::x86::Compiler& cc, JitFrameExtent& extent,
                        asmjit::x86::Gp localsBase, asmjit::x86::Gp boxedBase);

    // Allocates the registers, writes the code of `func` and stores it under
    // `key`. NONE when that worked (JitCompiler_Finalize.cpp).
    OSRBailoutReason finalizeAndStore(asmjit::x86::Compiler& cc, asmjit::CodeHolder& code,
                                      asmjit::FuncNode* func, JitCodeCache& codeCache,
                                      uint32_t programId, const std::string& key);
}
