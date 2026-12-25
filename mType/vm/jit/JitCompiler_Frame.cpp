#include "JitCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include "JitCompiler_EmitHelpers_Internal.hpp"
#include "JitCompiler_Joins.hpp"
#include "JitEmissionState.hpp"
#include "JitHelpers.hpp"
#include <asmjit/x86.h>

namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;
    using OpCode = bytecode::OpCode;

    namespace
    {
        struct CompilationFrame
        {
            Gp localsBase;
            Gp stackBase;
            Gp boxedBase;
            Gp progPtr;
            bool usesBoxedTypes;
            size_t localCount;
            size_t localStride;
            std::unordered_map<size_t, SlotType> localTypes;
            JitFrameExtent extent;
        };

        // Replaces the previous 7 by-pointer counter params on emitFunctionBody.
        // Pointers are baked as immediates at emit time, so the addresses must
        // live as long as any compiled function — JitCompiler is owned by the
        // VirtualMachine, so this is satisfied.
        struct JitCompileMetrics
        {
            uint64_t* inlineFieldICHits;
            uint64_t* inlineFieldICMisses;
            uint64_t* inlineFieldSetICHits;
            uint64_t* inlineFieldSetICMisses;
            InlineDecisionCounters* inlineDecisions;
            uint64_t* tailCallsOptimized;
            uint64_t* selfDirectCalls;
            std::array<uint64_t, 256>* bailoutOpcodes;
        };

        void emitUnboxParamBoxedMode(Compiler& cc, Gp localsBase,
                                      Gp argAddr, SlotType paramType,
                                      size_t localStride, size_t slot)
        {
            Gp destAddr = cc.new_gp64();
            cc.lea(destAddr, Mem(localsBase, static_cast<int32_t>(slot * localStride)));
            if (paramType == SlotType::FLOAT)
            {
                InvokeNode* inv;
                cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_unbox_float),
                          FuncSignature::build<double, const value::Value*>());
                inv->set_arg(0, argAddr);
                Vec val = cc.new_xmm();
                inv->set_ret(0, val);
                InvokeNode* boxInv;
                cc.invoke(Out(boxInv), reinterpret_cast<uint64_t>(jit_box_float),
                          FuncSignature::build<void, value::Value*, double>());
                boxInv->set_arg(0, destAddr);
                boxInv->set_arg(1, val);
            }
            else
            {
                InvokeNode* inv;
                cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_unbox_int),
                          FuncSignature::build<int64_t, const value::Value*>());
                inv->set_arg(0, argAddr);
                Gp val = cc.new_gp64();
                inv->set_ret(0, val);
                uint64_t boxFn = (paramType == SlotType::BOOL)
                    ? reinterpret_cast<uint64_t>(jit_box_bool)
                    : reinterpret_cast<uint64_t>(jit_box_int);
                InvokeNode* boxInv;
                cc.invoke(Out(boxInv), boxFn,
                          FuncSignature::build<void, value::Value*, int64_t>());
                boxInv->set_arg(0, destAddr);
                boxInv->set_arg(1, val);
            }
        }

        void emitUnboxParamRawMode(Compiler& cc, Gp localsBase,
                                    Gp argAddr, SlotType paramType, size_t slot)
        {
            if (paramType == SlotType::FLOAT)
            {
                InvokeNode* inv;
                cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_unbox_float),
                          FuncSignature::build<double, const value::Value*>());
                inv->set_arg(0, argAddr);
                Vec val = cc.new_xmm();
                inv->set_ret(0, val);
                cc.movsd(Mem(localsBase, static_cast<int32_t>(slot * 8)), val);
            }
            else
            {
                InvokeNode* inv;
                cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_unbox_int),
                          FuncSignature::build<int64_t, const value::Value*>());
                inv->set_arg(0, argAddr);
                Gp val = cc.new_gp64();
                inv->set_ret(0, val);
                cc.mov(Mem(localsBase, static_cast<int32_t>(slot * 8)), val);
            }
        }

        // The local takes the argument's reference, so that the function ends
        // the object's life when it stores something else there. The local is
        // empty: emitMemoryInit ran before.
        void emitMoveArgument(Compiler& cc, const Gp& argument, const Gp& localsBase, size_t offset)
        {
            Gp word = cc.new_gp64();
            for (size_t at = 0; at < sizeof(value::Value); at += sizeof(int64_t))
            {
                cc.mov(word, qword_ptr(argument, static_cast<int32_t>(at)));
                cc.mov(qword_ptr(localsBase, static_cast<int32_t>(offset + at)), word);
            }
            const auto& layout = detail::getInlineShapeLayout();
            cc.mov(byte_ptr(argument, static_cast<int32_t>(layout.tagOffset)), static_cast<int32_t>(layout.voidTag));
        }

        void emitArgumentUnboxing(Compiler& cc, Gp ctxPtr, Gp localsBase,
                                   const bytecode::BytecodeProgram::FunctionMetadata& funcMeta,
                                   bool usesBoxedTypes, size_t localStride,
                                   std::unordered_map<size_t, SlotType>& localTypes)
        {
            constexpr size_t valueSize = sizeof(value::Value);
            Gp argsPtr = cc.new_gp64("argsPtr");
            cc.mov(argsPtr, Mem(ctxPtr, offsetof(JitContext, args)));

            for (size_t i = 0; i < funcMeta.parameterCount; ++i)
            {
                SlotType paramType = SlotType::INT;
                if (i < funcMeta.parameterTypes.size())
                {
                    const std::string& t = funcMeta.parameterTypes[i];
                    if (t == "float") paramType = SlotType::FLOAT;
                    else if (t == "bool") paramType = SlotType::BOOL;
                    else if (t != "int") paramType = SlotType::BOXED;
                }
                localTypes[i] = paramType;

                Gp argAddr = cc.new_gp64();
                cc.lea(argAddr, Mem(argsPtr, static_cast<int32_t>(i * valueSize)));

                if (isBoxedSlotType(paramType))
                {
                    emitMoveArgument(cc, argAddr, localsBase, i * localStride);
                }
                else if (usesBoxedTypes)
                {
                    emitUnboxParamBoxedMode(cc, localsBase, argAddr, paramType, localStride, i);
                }
                else
                {
                    emitUnboxParamRawMode(cc, localsBase, argAddr, paramType, i);
                }
            }
        }

        CompilationFrame setupCompilationFrame(
            Compiler& cc, const bytecode::BytecodeProgram& program,
            const bytecode::BytecodeProgram::FunctionMetadata& funcMeta,
            size_t localCount, bool needsBoxedMode)
        {
            // MYT-251: use the single source of truth in JitEmissionState so
            // all three setup paths (here, OSR, and the emitters' bounds
            // checks) share one value.
            constexpr size_t MAX_OP_STACK = JitEmissionState::MAX_OP_STACK;
            constexpr size_t valueSize = sizeof(value::Value);

            size_t scanEnd = funcMeta.startOffset + funcMeta.instructionCount;
            // MYT-316: pass the enclosing function's identity so plain CALL /
            // CALL_FAST sites targeting the same function (self-recursion)
            // don't flip the function into boxed mode — the inliner would
            // reject those anyway, and TCO / self-direct-call need unboxed
            // mode to fire.
            const std::string& selfFnName = funcMeta.mangledName.empty()
                ? funcMeta.name : funcMeta.mangledName;
            bool usesBoxedTypes = needsBoxedMode ||
                scanOpcodesForBoxedTypes(program, funcMeta.startOffset, scanEnd, selfFnName);
            if (!usesBoxedTypes)
            {
                for (const auto& t : funcMeta.parameterTypes)
                {
                    if (t != "int" && t != "float" && t != "bool")
                    {
                        usesBoxedTypes = true;
                        break;
                    }
                }
            }

            const size_t localStride = usesBoxedTypes ? valueSize : 8;

            // MYT-163: reserve INLINE_LOCALS_SLACK extra slots so
            // tryEmitInlinedMethodCall can stage a callee's locals window
            // without re-allocating the frame.
            const size_t reservedLocals = localCount + JitEmissionState::INLINE_LOCALS_SLACK;

            Mem localsArea = cc.new_stack(static_cast<uint32_t>(reservedLocals * localStride), 8);
            Gp localsBase = cc.new_gp64("localsBase");
            cc.lea(localsBase, localsArea);

            Mem stackArea = cc.new_stack(MAX_OP_STACK * 8, 8);
            Gp stackBase = cc.new_gp64("stackBase");
            cc.lea(stackBase, stackArea);
            JitFrameExtent extent(localCount, localStride);
            extent.setLocals(localsArea, localsBase);
            extent.setOperands(stackArea, stackBase);

            Gp boxedBase = cc.new_gp64("boxedBase");
            if (usesBoxedTypes)
            {
                Mem boxedArea = cc.new_stack(static_cast<uint32_t>(MAX_OP_STACK * valueSize), 8);
                cc.lea(boxedBase, boxedArea);
                extent.setBoxed(boxedArea, boxedBase);
            }
            else
            {
                extent.setArguments(cc.new_stack(static_cast<uint32_t>(MAX_OP_STACK * valueSize), 8));
            }

            Gp progPtr = cc.new_gp64("progPtr");
            if (usesBoxedTypes)
                cc.mov(progPtr, reinterpret_cast<uint64_t>(&program));

            // MYT-163: zero-init all reserved locals (including the inline
            // slack) so an inlined callee's locals area starts in a clean
            // state — no destructor calls on uninitialised shared_ptr bytes.
            if (usesBoxedTypes)
                emitMemoryInit(cc, extent, localsBase, boxedBase);

            std::unordered_map<size_t, SlotType> localTypes;
            return {localsBase, stackBase, boxedBase, progPtr,
                    usesBoxedTypes, localCount, localStride, std::move(localTypes), std::move(extent)};
        }

        void emitCodegenLoop(JitEmissionState& s,
                              size_t startOffset, size_t instrCount,
                              const bytecode::BytecodeProgram& program)
        {
            for (size_t ip = startOffset; ip < startOffset + instrCount && !s.compileFailed; ++ip)
            {
                if (s.lambdas.skipBody(ip)) continue;
                if (!checkOpStackFloor(s)) break;  // MYT-646
                auto labelIt = s.labels.find(ip);
                if (labelIt != s.labels.end()) bindJoin(s, ip, labelIt->second);
                if (s.unreachable) continue;

                dropDeadHints(s);
                const auto& instr = program.getInstruction(ip);
                s.currentIP = ip;
                emitInstruction(s, instr, nullptr);
            }
            finishJoins(s);
        }

        // NONE when the body is complete. When `joinFacts` changed, it has to
        // be emitted again, whatever the reason says.
        OSRBailoutReason emitFunctionBody(Compiler& cc, Gp ctxPtr,
                               const bytecode::BytecodeProgram& program,
                               const bytecode::BytecodeProgram::FunctionMetadata& funcMeta,
                               CompilationFrame& frame,
                               ic::TypeFeedbackCollector* typeFeedback,
                               JitCodeCache* codeCache,  // MYT-315
                               asmjit::Label selfFuncCallLabel,
                               const JitCompileMetrics& metrics,
                               JitJoinFacts& joinFacts)
        {
            emitArgumentUnboxing(cc, ctxPtr, frame.localsBase, funcMeta,
                                 frame.usesBoxedTypes, frame.localStride, frame.localTypes);

            if (!frame.usesBoxedTypes)
            {
                for (size_t i = funcMeta.parameterCount; i < funcMeta.localCount; ++i)
                    cc.mov(qword_ptr(frame.localsBase, static_cast<int32_t>(i * 8)), 0);
            }

            size_t startOffset = funcMeta.startOffset;
            size_t instrCount = funcMeta.instructionCount;
            auto labels = createJumpLabels(cc, program, startOffset, startOffset + instrCount);
            auto backEdges = collectBackEdgeTargets(program, startOffset, startOffset + instrCount);
            JitHandlerPads handlerPads(funcMeta.exceptionTable, startOffset, startOffset + instrCount);
            for (const size_t handler : handlerPads.handlerOffsets()) labels.try_emplace(handler, cc.new_label());

            JitEmissionState s{cc, ctxPtr, frame.localsBase, frame.stackBase,
                               frame.boxedBase, frame.progPtr,
                               frame.usesBoxedTypes, frame.localCount, frame.localStride,
                               /*stackDepth=*/{}, {}, /*slotHints=*/{}, /*invariantIntLocals=*/{},
                               /*invariantFloatLocals=*/{}, frame.localTypes, false,
                               /*emittedOpcode=*/0, 0, labels, program,
                               typeFeedback, {}, backEdges};
            // MYT-163: record the function being compiled so the inlining
            // eligibility check can reject self-recursive inlining.
            s.currentCompilingFn = funcMeta.mangledName.empty()
                ? funcMeta.name : funcMeta.mangledName;
            s.inlineFieldICHits = metrics.inlineFieldICHits;
            s.inlineFieldICMisses = metrics.inlineFieldICMisses;
            s.inlineFieldSetICHits = metrics.inlineFieldSetICHits;
            s.inlineFieldSetICMisses = metrics.inlineFieldSetICMisses;
            s.inlineDecisions = metrics.inlineDecisions;
            s.inlineBudget = JitCompiler::MAX_COMPILED_INSTRUCTIONS - instrCount;
            s.tailCallsOptimized = metrics.tailCallsOptimized;
            s.selfDirectCalls = metrics.selfDirectCalls;
            s.codeCache = codeCache;  // MYT-315: fresh JIT lookup at compile time
            s.joinFacts = &joinFacts;
            s.frameExtent = std::move(frame.extent);
            s.handlerPads = std::move(handlerPads);
            s.lambdas = bytecode::lambdaCapturesOf(program, startOffset, startOffset + instrCount);
            s.backwardTargets = collectBackwardTargets(program, startOffset, startOffset, startOffset + instrCount,
                                                       joinFacts.enteredHandlers);
            s.returnsVoid = funcMeta.returnType == "void";
            s.isAsyncFunction = funcMeta.isAsync;

            // MYT-207: expose the FuncNode's entry label so non-tail self-
            // recursive CALL sites can `cc.invoke(label, sig)` directly,
            // skipping the jit_call_function dispatch overhead.
            s.selfFuncCallLabel = selfFuncCallLabel;
            s.selfDirectCallEnabled = !frame.usesBoxedTypes;

            // Phase 1 (self-recursive TCO): bind the function-entry label
            // right after argument unboxing and local init, so a tail self-
            // call can jmp back here after overwriting locals with new arg
            // values without re-running the ctx->args unboxing prologue.
            // Gated on the same precondition TCO uses (!usesBoxedTypes) —
            // binding a bound-but-unreachable label in a boxed frame
            // corrupted asmjit codegen for functions containing InvokeNode
            // arg unboxing (e.g. int[] params).
            if (!frame.usesBoxedTypes)
            {
                s.functionEntryLabel = cc.new_label();
                s.tailCallCounter = cc.new_gp64("tailCallCounter");
                cc.xor_(s.tailCallCounter, s.tailCallCounter);  // MYT-226
                cc.bind(s.functionEntryLabel);
            }
            else
            {
                s.selfTailCallEnabled = false;
            }

            emitCodegenLoop(s, startOffset, instrCount, program);
            finishHandlers(s, startOffset, startOffset, startOffset + instrCount);
            // A finally block that no way leaves at its end: the last test of
            // how it was entered still has a way there.
            if (const auto end = s.labels.find(startOffset + instrCount); end != s.labels.end())
                bindJoin(s, startOffset + instrCount, end->second);

            if (joinFacts.changed)
                return OSRBailoutReason::CODEGEN_FAILURE;
            if (s.compileFailed)
            {
                (*metrics.bailoutOpcodes)[s.emittedOpcode]++;
                return OSRBailoutReason::CODEGEN_FAILURE;
            }

            cc.mov(byte_ptr(ctxPtr, offsetof(JitContext, hasReturnValue)), 0);
            emitCleanup(s);

            // MYT-268: bind the per-function exception-exit label after the
            // normal epilogue. A pending-exception check jumps to it; we want
            // it reached only via that jump. Emit an explicit cc.ret() so the post-loop
            // fall-through cleanup above can't fall into the deopt-exit
            // cleanup (which would double-destroy boxed locals via
            // emitCleanup's jit_value_destroy invokes). The hasAwaitDeoptExit
            // guard avoids binding an unreferenced label in functions with
            // no AWAIT.
            const asmjit::Label leave = s.handlerPads.empty() ? asmjit::Label() : exceptionLeaveLabel(s);
            if (s.hasAwaitDeoptExit)
            {
                cc.ret();
                cc.bind(s.functionDeoptExitLabel);
                cc.mov(byte_ptr(ctxPtr, offsetof(JitContext, hasReturnValue)), 0);
                emitCleanup(s);
                cc.ret();
            }
            s.handlerPads.emit(s, leave);
            return closeFrame(s.frameExtent, cc, static_cast<size_t>(s.stackDepth.peak()))
                ? OSRBailoutReason::NONE : OSRBailoutReason::FRAME_ESCAPE;
        }
    }

    bool JitCompiler::compileFunctionOnce(const std::string& functionName,
                                          const bytecode::BytecodeProgram::FunctionMetadata& funcMeta,
                                          size_t localCount,
                                          const bytecode::BytecodeProgram& program,
                                          JitCodeCache& codeCache,
                                          ic::TypeFeedbackCollector* typeFeedback,
                                          JitJoinFacts& joinFacts)
    {
        joinFacts.changed = false;
        const EmissionCounters before = emissionCounters();

        CodeHolder code;
        code.init(codeCache.getRuntime().environment());
        Compiler cc(&code);

        FuncNode* func = cc.add_func(FuncSignature::build<void, JitContext*>());
        Gp ctxPtr = cc.new_gp64("ctx");
        func->set_arg(0, ctxPtr);

        auto frame = setupCompilationFrame(cc, program, funcMeta, localCount, joinFacts.needsBoxedMode);

        JitCompileMetrics metrics{
            &inlineFieldICHits, &inlineFieldICMisses,
            &inlineFieldSetICHits, &inlineFieldSetICMisses,
            &inlineDecisions,
            &tailCallsOptimized, &selfDirectCalls,
            &functionBailoutOpcodes,
        };

        OSRBailoutReason reason = emitFunctionBody(cc, ctxPtr, program, funcMeta, frame, typeFeedback,
                                                   &codeCache, func->label(), metrics, joinFacts);
        if (joinFacts.changed)
        {
            restoreEmissionCounters(before);
            return false;
        }
        if (reason == OSRBailoutReason::NONE)
        {
            cc.end_func();
            reason = finalizeAndStore(cc, code, func, codeCache, program.id(), functionName);
        }
        if (reason != OSRBailoutReason::NONE) return refuseFunction(reason);
        compileCount++;
        return true;
    }

    bool JitCompiler::refuseFunction(OSRBailoutReason reason)
    {
        bailoutCount++;
        functionBailoutReasons[static_cast<size_t>(reason)]++;
        return false;
    }

    bool JitCompiler::compile(const std::string& functionName,
                               const bytecode::BytecodeProgram& program,
                               JitCodeCache& codeCache,
                               ic::TypeFeedbackCollector* typeFeedback)
    {
        if (codeCache.contains(program.id(), functionName))
            return true;

        const auto* funcMeta = program.getFunction(functionName);
        if (!funcMeta)
        {
            bailoutCount++;
            return false;
        }
        OpCode offendingOpcode = OpCode::OPCODE_SENTINEL_;
        const OSRBailoutReason refusal = refusalOf(*funcMeta, program, offendingOpcode);
        if (refusal != OSRBailoutReason::NONE)
        {
            if (offendingOpcode != OpCode::OPCODE_SENTINEL_)
                functionBailoutOpcodes[static_cast<uint8_t>(offendingOpcode)]++;
            return refuseFunction(refusal);
        }
        if (funcMeta->instructionCount > MAX_COMPILED_INSTRUCTIONS)
            return refuseFunction(OSRBailoutReason::TOO_MANY_INSTRUCTIONS);

        size_t localCount = funcMeta->localCount;
        if (localCount == 0) localCount = 1;
        if (localCount > MAX_LOCAL_COUNT)
            return refuseFunction(OSRBailoutReason::LOCAL_COUNT_EXCEEDED);

        JitJoinFacts joinFacts;
        while (!compileFunctionOnce(functionName, *funcMeta, localCount, program, codeCache,
                                    typeFeedback, joinFacts))
        {
            if (!joinFacts.changed) return false;
        }

        // Phase 2: populate the index-keyed fast-path slot so
        // jit_call_function_fast can skip the name-hashmap lookup. Using
        // `functionName` as-is — it's the same key the cache already stores
        // under (matches VirtualMachine::executeCallFastWithJit's lookup via
        // funcMeta->mangledName).
        JitFunction fn = codeCache.lookup(program.id(), functionName);
        size_t funcIndex = program.getFunctionIndex(functionName);
        if (fn && funcIndex != SIZE_MAX)
        {
            auto frameName = program.internFrameName(functionName);
            codeCache.storeByIndex(program.id(), funcIndex, fn, frameName);
        }
        const size_t end = funcMeta->startOffset + funcMeta->instructionCount;
        if (fn && bytecode::lambdaCapturesOf(program, funcMeta->startOffset, end).createsLambda)
            codeCache.markNeedsFrame(fn);
        return true;
    }
}
