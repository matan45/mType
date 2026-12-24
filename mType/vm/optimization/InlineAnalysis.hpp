#pragma once

#include "../bytecode/BytecodeProgram.hpp"
#include "../jit/ic/InlineCacheTypes.hpp"

#include <array>
#include <cstddef>
#include <string>

namespace vm::jit::ic {
    struct MethodICEntry;
    struct MethodInlineCache;
}

namespace vm::optimization
{
    // MYT-163 (Phase F-a) — speculative JIT inlining eligibility.
    //
    // The check is pure: given a callee's FunctionMetadata, the IC state at the
    // call site, and the caller's current inlining depth, returns one of the
    // Decision values. INLINE means every rule passed; any other value is a
    // fall-through signal that lets the emitter continue with the generic
    // jit_call_method_ic path unchanged.
    //
    // F-a restricts to straight-line MONO callees with ObjectInstance
    // receivers. F-b adds internal jumps + nested inlining. F-c (MYT-165)
    // accepts POLYMORPHIC IC state: every entry in cache.entries[0..entryCount)
    // must pass the per-entry checks AND the combined instructionCount across
    // entries must not exceed INLINE_SIZE_LIMIT * IC_MAX_POLYMORPHIC_ENTRIES
    // (= 64 ops). The emitter reads cache.state to choose MONO vs POLY
    // emission paths; the eligibility function is unchanged for callers.

    enum class InlineDecision
    {
        INLINE,
        CALLEE_TOO_BIG,
        HAS_TRY_CATCH,
        HAS_ASYNC,
        HAS_UPVALUES,
        HAS_SUPER_CALL,
        HAS_NESTED_CALL,
        HAS_INTERNAL_JUMPS,          // legacy: every jump has an emitter now; kept for log stability
        SELF_RECURSIVE,
        DEPTH_EXCEEDED,
        IC_NOT_MONOMORPHIC,
        UNKNOWN_SHAPE,
        VALUE_OBJECT_RECEIVER,       // MYT-167 (F-e): legacy — no longer emitted; kept for log stability
        VALUE_OBJECT_WRITES_FIELDS,  // MYT-167 (F-e): legacy — superseded by INLINE_VALUE_REQUIRES_MATERIALISATION (MYT-346); kept for log stability
        // MYT-346: value-class receiver whose callee writes its own field(s).
        // Inlineable, but the emitter MUST first materialise a temp
        // ObjectInstance into the inlined callee's local-0 so the inlined body's
        // GET_FIELD / SET_FIELD ops operate on a normal OBJECT-tagged receiver
        // rather than the VALUE_OBJECT-tagged caller slot. Without
        // materialisation the inlined SET_FIELD_CACHED routes through
        // setFieldOnValueObject's CoW path which writes to the operand-stack
        // slot of the second LOAD_LOCAL, not to local-0 — so subsequent
        // LOAD_LOCAL 0 reads stale state and the method returns a bogus value.
        INLINE_VALUE_REQUIRES_MATERIALISATION,
        CALLEE_NATIVE,
        CALLEE_NOT_FOUND,
        // MYT-185: emitted for callee bodies containing opcodes the JIT
        // inliner's codegen loop does not handle (e.g. LAMBDA). The
        // slow-path generic dispatch honours these opcodes via the interpreter
        // bailout, so rejecting inlining is safe and correct.
        HAS_UNSUPPORTED_OPCODE,
        // MYT-719: the callee's code is in another loaded program.
        CALLEE_IN_OTHER_PROGRAM,
        // An `equals(Point other)` reached through Object or a type
        // parameter: the argument's class is checked per call.
        ARGUMENT_NEEDS_CHECK,
        // The caller has reached JitCompiler::MAX_COMPILED_INSTRUCTIONS with
        // what it inlined before.
        CALLER_TOO_BIG
    };

    // Size gate — callee bytecode instruction count. MYT-210: bumped from
    // 16 to 32 so multi-statement leaves (e.g. distanceSq with 4 args + two
    // intermediate locals + a sum-of-squares return) clear the gate. The
    // tighter 16 was set in MYT-163 for one-liner getters; plain functions
    // and non-trivial methods routinely run 17-30 ops.
    constexpr size_t INLINE_SIZE_LIMIT = 32;

    // MYT-352: scope-managed NEW_STACK callees grow by a few structural
    // ENTER/LEAVE instructions. Keep the global budget conservative, but give
    // these leaf allocation helpers enough room to inline.
    constexpr size_t INLINE_SCOPE_STACK_SIZE_LIMIT = 48;

    // Max nested inline depth. The caller tracks depth in JitEmissionState
    // (inlineStack.size()). F-a originally shipped depth 1; F-b raised to
    // 2 for nested-inline support.
    //
    // MYT-254: at depth 2 a stream pipeline of 6 or more elements could hang
    // once count()'s loop and FilteringIterator::advance()'s were both compiled
    // by OSR: the inlined hasNextElement read as permanently true. It does not
    // hang any more (jitStreamPipelineSizes.mt runs those sizes).
    constexpr size_t INLINE_DEPTH_LIMIT = 2;

    // MYT-251: `isOSRCompilation` makes the OSR-context signal explicit.
    // Previously the self-recursion check below short-circuited silently
    // when currentCompilingFn was empty (i.e. in OSR), which meant every
    // method passed the self-recursion guard in OSR. The check is still a
    // no-op in OSR (there is no static caller name to compare against),
    // but the call site now communicates intent rather than relying on the
    // emptiness of an unrelated string.
    // MYT-173 follow-up: `perEntryDecisions` out-param. When non-null, each
    // slot [0..cache.entryCount) receives the per-entry eligibility result.
    // The site-level return is INLINE if at least one entry was inlineable
    // (the emitter routes each shape independently — inlineable entries
    // emit inline bodies, the rest route through the per-shape helper
    // branch in emitInlinedMethodCallPoly). Slots beyond entryCount are
    // left at the caller's default-initialised value.
    InlineDecision checkInlineEligibility(
        const vm::bytecode::BytecodeProgram& program,
        const vm::jit::ic::MethodInlineCache& cache,
        const std::string& currentCompilingFn,
        size_t currentInlineDepth,
        bool isOSRCompilation = false,
        std::array<InlineDecision, vm::jit::ic::IC_MAX_POLYMORPHIC_ENTRIES>*
            perEntryDecisions = nullptr);

    // MYT-210: plain-CALL / CALL_FAST inlining eligibility. Mirrors
    // checkInlineEligibility but the callee is statically known (no IC, no
    // receiver shape, no MONO/POLY split). Reuses the same per-callee gate
    // helpers — size, opcode scan, recursion, native, void-return.
    InlineDecision checkFunctionInlineEligibility(
        const vm::bytecode::BytecodeProgram& program,
        const vm::bytecode::BytecodeProgram::FunctionMetadata& callee,
        const std::string& currentCompilingFn,
        size_t currentInlineDepth);

    // MYT-210: human-readable name for telemetry / --jit-stats output. Mirrors
    // osrBailoutReasonName in shape. One-to-one with the InlineDecision enum;
    // returns "UNKNOWN" for out-of-range values (defensive).
    const char* inlineDecisionName(InlineDecision d);

    // MYT-352: true iff the callee body contains at least one NEW_STACK op.
    // Used by both InlineAnalysis (size-limit selection) and the JIT
    // pre-filter (calleeMightBeInlineable) so the two paths can't diverge.
    bool containsNewStack(
        const vm::bytecode::BytecodeProgram& program,
        const vm::bytecode::BytecodeProgram::FunctionMetadata& callee);
}
