#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>
#include "JitCodeCache.hpp"
#include "JitContext.hpp"
#include "JitJoinState.hpp"
#include "SlotType.hpp"
#include "OSRState.hpp"
#include "LoopProfiler.hpp"
#include "../optimization/InlineAnalysis.hpp"
namespace vm::jit::ic { class TypeFeedbackCollector; }
#include "../bytecode/BytecodeProgram.hpp"
#include <asmjit/x86.h>

namespace vm::jit
{
    // MYT-210 (fills MYT-179 stub): per-decision inline telemetry. Counters
    // are bumped at compile time inside tryEmitInlinedMethodCall and printed
    // by --jit-stats. The array index is the underlying ordinal of
    // optimization::InlineDecision. (Plain-function inliner is currently
    // disabled — perReasonFunction stays all zeros until that path returns;
    // see deferred work in JitCompiler_ControlFlow.cpp emitCallOp/
    // emitCallFastOp.)
    struct InlineDecisionCounters
    {
        // Sized to match the InlineDecision enum. The enum currently has 17
        // values (INLINE..HAS_UNSUPPORTED_OPCODE); kept loose at 32 so adding
        // a new reason in InlineAnalysis.hpp doesn't break this layout.
        static constexpr size_t SIZE = 32;
        std::array<uint64_t, SIZE> perReasonMethod   = {};
        std::array<uint64_t, SIZE> perReasonFunction = {};

        void bumpMethod(optimization::InlineDecision d) {
            const auto idx = static_cast<size_t>(d);
            if (idx < SIZE) perReasonMethod[idx]++;
        }
        void bumpFunction(optimization::InlineDecision d) {
            const auto idx = static_cast<size_t>(d);
            if (idx < SIZE) perReasonFunction[idx]++;
        }
    };

    class JitCompiler
    {
    public:
        // Local slots a compiled function or loop may have.
        static constexpr size_t MAX_LOCAL_COUNT = 1024;

        // Instructions a compiled function or loop may have. asmjit's register
        // allocator keeps a bit per register and block, so its time and memory
        // grow with the square of the code: 20,000 instructions took 270 MB,
        // 70,000 took 2.1 GB. The largest function of the standard library and
        // of the editor test has 325, the equals() of a record with 300 fields
        // 2,400.
        static constexpr size_t MAX_COMPILED_INSTRUCTIONS = 10000;

        JitCompiler();

        bool compile(const std::string& functionName,
                     const bytecode::BytecodeProgram& program,
                     JitCodeCache& codeCache,
                     ic::TypeFeedbackCollector* typeFeedback = nullptr);

        size_t getCompileCount() const { return compileCount; }
        size_t getBailoutCount() const { return bailoutCount; }
        const std::array<uint64_t, 256>& getFunctionBailoutOpcodes() const { return functionBailoutOpcodes; }
        const std::array<uint64_t, 256>& getOSRBailoutOpcodes() const { return osrBailoutOpcodes; }
        // Refused functions by reason; the index is an OSRBailoutReason. Those
        // of loops are in their profiles (LoopProfile::bailoutReason).
        using BailoutReasonCounts = std::array<uint64_t, OSR_BAILOUT_REASONS>;
        const BailoutReasonCounts& getFunctionBailoutReasons() const { return functionBailoutReasons; }

        // MYT-172 AC #3: inline field-IC hit/miss counters bumped from JIT
        // emitted code. Pointers are baked as immediates at emit time, so
        // these members must live as long as any compiled function — which
        // they do, since JitCompiler is owned by the VirtualMachine.
        uint64_t getInlineFieldICHits() const { return inlineFieldICHits; }
        uint64_t getInlineFieldICMisses() const { return inlineFieldICMisses; }
        uint64_t* inlineFieldICHitsPtr() { return &inlineFieldICHits; }
        uint64_t* inlineFieldICMissesPtr() { return &inlineFieldICMisses; }

        // MYT-191: separate SET counters (GET misses are dominated by non-
        // primitive tags, SET misses by ValueObject CoW — merging hides
        // regressions).
        uint64_t getInlineFieldSetICHits() const { return inlineFieldSetICHits; }
        uint64_t getInlineFieldSetICMisses() const { return inlineFieldSetICMisses; }
        uint64_t* inlineFieldSetICHitsPtr() { return &inlineFieldSetICHits; }
        uint64_t* inlineFieldSetICMissesPtr() { return &inlineFieldSetICMisses; }

        // MYT-210: per-InlineDecision counters for both method-call and plain
        // function inlining. Read by VirtualMachine::printJitStats.
        const InlineDecisionCounters& getInlineDecisions() const { return inlineDecisions; }
        InlineDecisionCounters* inlineDecisionsPtr() { return &inlineDecisions; }

        // MYT-207: self-recursion call-dispatch telemetry.
        //   tailCallsOptimized — bumped inside tryEmitSelfTailCall on every
        //     `return self(...)` site lowered to arg-overwrite + jmp.
        //   selfDirectCalls    — bumped inside tryEmitSelfDirectCall on every
        //     non-tail self-recursive site lowered to a direct asmjit invoke
        //     against funcNode->label() (skips jit_call_function dispatch).
        // Pointers handed to JitEmissionState so emitted code can post-increment.
        uint64_t getTailCallsOptimized() const { return tailCallsOptimized; }
        uint64_t getSelfDirectCalls()    const { return selfDirectCalls; }
        uint64_t* tailCallsOptimizedPtr() { return &tailCallsOptimized; }
        uint64_t* selfDirectCallsPtr()    { return &selfDirectCalls; }

        // MYT-148: extra out-parameters so the caller (OSRManager) can record
        // WHICH gate rejected the loop in the LoopProfile for --jit-stats.
        // Defaults preserve pre-MYT-148 behavior for any other call site.
        bool compileLoopOSR(size_t loopStartOffset,
                            size_t loopEndOffset,
                            size_t jumpBackOffset,
                            const std::vector<LocalSlotInfo>& localSlotInfos,
                            size_t localCount,
                            const bytecode::BytecodeProgram& program,
                            JitCodeCache& codeCache,
                            ic::TypeFeedbackCollector* typeFeedback = nullptr,
                            OSRBailoutReason* outReason = nullptr,
                            uint8_t* outOffendingOpcode = nullptr);

    private:
        // Counts a refused function; false, for the caller to return.
        bool refuseFunction(OSRBailoutReason reason);

        // Why the instructions of a function, or of the loop in [start, end],
        // cannot be compiled; NONE when they can. For UNSUPPORTED_OPCODE
        // `outOpcode` gets the first such opcode, unless the function is native.
        OSRBailoutReason refusalOf(const bytecode::BytecodeProgram::FunctionMetadata& meta,
                                   const bytecode::BytecodeProgram& program, bytecode::OpCode& outOpcode) const;
        OSRBailoutReason refusalOfLoop(size_t loopStartOffset, size_t loopEndOffset,
                                       const bytecode::BytecodeProgram& program, bytecode::OpCode& outOpcode) const;

        // Whether the function's own code, without the lambdas in it, has an AWAIT.
        static bool awaits(const bytecode::BytecodeProgram::FunctionMetadata& meta,
                           const bytecode::BytecodeProgram& program);

        // One emission of the function. False when it was refused, or when it
        // has to be emitted again because `joinFacts` changed (see
        // JitJoinFacts).
        bool compileFunctionOnce(const std::string& functionName,
                                 const bytecode::BytecodeProgram::FunctionMetadata& funcMeta,
                                 size_t localCount,
                                 const bytecode::BytecodeProgram& program,
                                 JitCodeCache& codeCache,
                                 ic::TypeFeedbackCollector* typeFeedback,
                                 JitJoinFacts& joinFacts);

        // One emission of a loop, as compileFunctionOnce. `reason` is why it
        // was refused, with the opcode if there is one to blame.
        struct LoopRange
        {
            size_t start;
            size_t end;
            size_t jumpBack;
        };
        bool compileLoopOnce(const std::string& osrKey, const LoopRange& loop,
                             const std::vector<LocalSlotInfo>& localSlotInfos,
                             size_t localCount,
                             const bytecode::BytecodeProgram& program,
                             JitCodeCache& codeCache,
                             ic::TypeFeedbackCollector* typeFeedback,
                             JitJoinFacts& joinFacts,
                             OSRBailoutReason& reason, uint8_t& offendingOpcode);

        // What emitting counts at compile time; a discarded emission is not
        // counted.
        struct EmissionCounters
        {
            InlineDecisionCounters inlineDecisions;
            uint64_t tailCallsOptimized;
            uint64_t selfDirectCalls;
        };
        EmissionCounters emissionCounters() const
        {
            return {inlineDecisions, tailCallsOptimized, selfDirectCalls};
        }
        void restoreEmissionCounters(const EmissionCounters& before)
        {
            inlineDecisions = before.inlineDecisions;
            tailCallsOptimized = before.tailCallsOptimized;
            selfDirectCalls = before.selfDirectCalls;
        }

        size_t compileCount = 0;
        size_t bailoutCount = 0;
        std::array<uint64_t, 256> functionBailoutOpcodes = {};
        BailoutReasonCounts functionBailoutReasons = {};
        std::array<uint64_t, 256> osrBailoutOpcodes = {};
        uint64_t inlineFieldICHits = 0;
        uint64_t inlineFieldICMisses = 0;
        uint64_t inlineFieldSetICHits = 0;
        uint64_t inlineFieldSetICMisses = 0;
        InlineDecisionCounters inlineDecisions;
        // MYT-207 telemetry — see public getters for description.
        uint64_t tailCallsOptimized = 0;
        uint64_t selfDirectCalls = 0;
    };
}
