#include "OSRManager.hpp"
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <typeinfo>
#include "JitHelpers.hpp"
#include "../bytecode/LambdaCaptures.hpp"
#include "../bytecode/OpCode.hpp"
#include "../runtime/VirtualMachine.hpp"
#include "../runtime/utils/FrameLayout.hpp"
#include "../../value/NativeArray.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/StringPool.hpp"
#include "../../value/ValueShim.hpp"

namespace vm::jit
{
    OSRManager::OSRManager() {}
    OSRManager::~OSRManager() {}

    void OSRManager::clear()
    {
        osrCache.clear();
        readOnlyLambdas.clear();
        loopProfiler.reset();
    }

    bool OSRManager::compileAndCacheLoop(OSRState& state,
                                          size_t jumpBackOffset,
                                          const bytecode::BytecodeProgram& program,
                                          JitCompiler& compiler,
                                          JitCodeCache& codeCache,
                                          ic::TypeFeedbackCollector* typeFeedback,
                                          OSRBailoutReason& outReason,
                                          uint8_t& outOffendingOpcode)
    {
        std::string osrKey = "osr@" + std::to_string(jumpBackOffset);
        outReason = OSRBailoutReason::NONE;
        outOffendingOpcode = 0;

        // MYT-251: the asmjit codegen path is otherwise uninstrumented all
        // the way from compileLoopOSR → tryOSR → handleJumpBack to the VM
        // loop's catch(UserException&) (which doesn't catch std::exception).
        // Wrap the call so codegen-time exceptions surface with a typed
        // diagnostic and demote the loop to interpreter execution instead
        // of escaping silently (the prior fix attempt exited 0xE06D7363
        // with no output along this path).
        bool compiled = false;
        try
        {
            compiled = compiler.compileLoopOSR(
                state.loopStartOffset,
                state.loopEndOffset,
                state.jumpBackOffset,
                state.locals,
                state.localCount,
                program,
                codeCache,
                typeFeedback,
                &outReason,
                &outOffendingOpcode);
        }
        catch (const std::exception& e)
        {
            std::cerr << "[OSR-compile] caught std::exception during compileLoopOSR: "
                      << typeid(e).name() << ": " << e.what()
                      << " (jumpBackOffset=" << jumpBackOffset << ")\n";
            std::cerr.flush();
            outReason = OSRBailoutReason::CODEGEN_FAILURE;
            return false;
        }
        catch (...)
        {
            std::cerr << "[OSR-compile] caught unknown (non-std) exception during "
                      << "compileLoopOSR (jumpBackOffset=" << jumpBackOffset
                      << "). Likely asmjit internal failure or SEH-translated event.\n";
            std::cerr.flush();
            outReason = OSRBailoutReason::CODEGEN_FAILURE;
            return false;
        }

        if (!compiled)
        {
            return false;
        }

        auto fn = codeCache.lookup(program.id(), osrKey);
        if (!fn)
        {
            // compileLoopOSR claimed success but the cache doesn't have the
            // entry — treat as a generic codegen failure.
            outReason = OSRBailoutReason::CODEGEN_FAILURE;
            return false;
        }

        osrCache[program.siteKey(jumpBackOffset)] = fn;
        return true;
    }

    bool OSRManager::tryOSR(size_t jumpBackOffset,
                             const bytecode::BytecodeProgram& program,
                             vm::runtime::ExecutionContext& context,
                             vm::runtime::VirtualMachine& vm,
                             JitCompiler& compiler,
                             JitCodeCache& codeCache)
    {
        // MYT-248/249/250 bisect knob (MTYPE_DISABLE_OSR) removed — the
        // underlying cc.new_stack overrun in OSR-emitted asmjit code was
        // root-caused (speculative method inlining inside OSR-compiled loops
        // overflowing operand-stack/locals slack) and fixed in MYT-251
        // (MAX_OP_STACK 64→256, INLINE_LOCALS_SLACK 32→96, plus runtime
        // headroom guards in computeCalleePeakOperandStack and
        // checkOpStackHeadroom). MYT-184's separate /GS symptom on
        // errorLargeExceptionData_pass.mt was a different bug (unary INT on
        // boxed slot, fixed in MYT-321); both classes write OOB into the
        // asmjit frame and surface as __fastfail. OSR is safe with inlining
        // on; if a regression resurfaces, reproduce against the bench suite
        // and fix the underlying overrun rather than reintroducing the kill
        // switch.

        // MYT-637: compiling the loop and running it natively need native
        // stack the interpreter does not: deep in a recursion the loop keeps
        // running here, and is not counted toward its OSR threshold.
        if (!vm.canEnterJitNatively())
        {
            return false;
        }

        const LoopId loopId = program.siteKey(jumpBackOffset);

        auto cacheIt = osrCache.find(loopId);
        if (cacheIt != osrCache.end())
        {
            OSRState state;
            if (captureState(state, jumpBackOffset, program, context) != OSRBailoutReason::NONE)
                return false;
            return executeOSRLoop(cacheIt->second, state, program, context, vm, codeCache);
        }

        // Profile — returns true only on exact threshold crossing.
        if (!loopProfiler.recordIteration(loopId))
        {
            return false;
        }

        // MYT-148: thread the specific bailout reason out of captureState and
        // through compileAndCacheLoop so --jit-stats can show which gate rejected.
        OSRState state;
        OSRBailoutReason captureReason =
            captureState(state, jumpBackOffset, program, context);
        if (captureReason != OSRBailoutReason::NONE)
        {
            loopProfiler.markFailed(loopId, captureReason);
            return false;
        }

        OSRBailoutReason compileReason = OSRBailoutReason::NONE;
        uint8_t compileOpcode = 0;
        if (!compileAndCacheLoop(state, jumpBackOffset, program, compiler, codeCache,
                                 vm.getTypeFeedbackCollector(),
                                 compileReason, compileOpcode))
        {
            loopProfiler.markFailed(loopId,
                                     compileReason == OSRBailoutReason::NONE
                                       ? OSRBailoutReason::CODEGEN_FAILURE
                                       : compileReason,
                                     compileOpcode);
            return false;
        }

        loopProfiler.markCompiled(loopId);
        bool ok = executeOSRLoop(osrCache.at(loopId), state, program, context, vm, codeCache);
        return ok;
    }

    bool OSRManager::findLoopBoundaries(size_t jumpBackOffset,
                                         const bytecode::BytecodeProgram& program,
                                         size_t& loopStartOffset,
                                         size_t& loopEndOffset)
    {
        // Nesting-balanced scan. The back-edge sits inside exactly one loop
        // body; the enclosing LOOP_START/LOOP_END are the first unmatched
        // markers walking outward. A naive "first LOOP_START backward, first
        // LOOP_END forward" picks inner-loop markers for an outer back-edge
        // and clips the compile range (MYT-153 Bug #1).
        loopStartOffset = SIZE_MAX;
        {
            size_t depth = 0;
            for (size_t ip = jumpBackOffset; ; --ip)
            {
                const auto& instr = program.getInstruction(ip);
                if (instr.opcode == bytecode::OpCode::LOOP_END)
                {
                    ++depth;
                }
                else if (instr.opcode == bytecode::OpCode::LOOP_START)
                {
                    if (depth == 0)
                    {
                        loopStartOffset = ip;
                        break;
                    }
                    --depth;
                }
                if (ip == 0) break;
            }
        }
        if (loopStartOffset == SIZE_MAX)
        {
            return false;
        }

        loopEndOffset = SIZE_MAX;
        {
            size_t depth = 1;
            for (size_t ip = jumpBackOffset + 1; ip < program.getInstructionCount(); ++ip)
            {
                const auto& instr = program.getInstruction(ip);
                if (instr.opcode == bytecode::OpCode::LOOP_START)
                {
                    ++depth;
                }
                else if (instr.opcode == bytecode::OpCode::LOOP_END)
                {
                    --depth;
                    if (depth == 0)
                    {
                        loopEndOffset = ip;
                        break;
                    }
                }
            }
        }
        return loopEndOffset != SIZE_MAX;
    }

    void OSRManager::captureLocals(OSRState& state,
                                    size_t localBase,
                                    size_t localCount,
                                    bool scriptFrame,
                                    vm::runtime::ExecutionContext& context)
    {
        state.locals.clear();
        state.locals.reserve(localCount);

        for (size_t i = 0; i < localCount; ++i)
        {
            size_t stackIdx = localBase + i;
            const value::Value* val =
                stackIdx < context.stackManager->size() ? &context.stackManager->getStack()[stackIdx] : nullptr;
            // MYT-631: the script frame reserves its slots when the program
            // starts, so a variable declared after the loop is a void slot
            // here. Such a slot used not to exist and was captured as the
            // int 0 below. Captured as what it holds it is BOXED, and one
            // boxed local puts the whole loop in boxed mode
            // (arithmetic_tight_loop: 30 -> 130 ms).
            if (val && !(scriptFrame && value::isVoid(*val)))
            {
                state.locals.push_back(LocalSlotInfo{i, inferSlotType(*val), *val});
            }
            else
            {
                state.locals.push_back(LocalSlotInfo{i, SlotType::INT, value::Value{int64_t(0)}});
            }
        }
    }

    bool OSRManager::lambdasOnlyRead(size_t jumpBackOffset, size_t loopStartOffset, size_t loopEndOffset,
                                     const bytecode::BytecodeProgram& program)
    {
        const auto [it, isNew] = readOnlyLambdas.try_emplace(program.siteKey(jumpBackOffset), false);
        if (isNew)
            it->second = !bytecode::lambdaCapturesInLoop(program, loopStartOffset, loopEndOffset).assignsVariable;
        return it->second;
    }

    OSRBailoutReason OSRManager::captureState(OSRState& state,
                                                size_t jumpBackOffset,
                                                const bytecode::BytecodeProgram& program,
                                                vm::runtime::ExecutionContext& context)
    {
        size_t loopStartOffset, loopEndOffset;
        if (!findLoopBoundaries(jumpBackOffset, program, loopStartOffset, loopEndOffset))
            return OSRBailoutReason::LOOP_MARKERS_MISSING;

        // Reject if in a function with real lambda captures. A frame is
        // *truly* shared when either:
        //   (a) it is itself a lambda invocation frame — its captured locals
        //       live in other frames, not on the operand stack the OSR
        //       captured-state assumes; or
        //   (b) a live lambda (or a VM interop path) holds the frame's
        //       SharedStackFrame, so a lambda that assigns a local changes it
        //       outside native code's view.
        // MYT-622: a shared frame no lambda holds any more is folded back into
        // the operand stack first: a lambda that has since died may have
        // stored to a local there, and OSR reads locals from the stack.
        // MYT-754: a lambda that only reads its captures leaves the locals on
        // the stack valid, and compiled code writes the shared ones through.
        if (!context.foldUnreachableSharedFrame())
        {
            if (context.callStack.back().originatingLambda)
                return OSRBailoutReason::SHARED_FRAME_REJECTION;
            if (!lambdasOnlyRead(jumpBackOffset, loopStartOffset, loopEndOffset, program))
                return OSRBailoutReason::LAMBDA_ASSIGNS_VARIABLE;
        }

        // MYT-197: resolve the interned handle via the callee's program; OSR
        // only runs on the frame's own program (no cross-program tier-up).
        std::string functionName;
        size_t localCount = 0;
        bool scriptFrame = false;
        if (!context.callStack.empty())
        {
            const auto& frame = context.callStack.back();
            functionName = program.getFrameName(frame.functionName);
            localCount = vm::runtime::utils::localSlotCount(program, frame).value_or(0);
            scriptFrame = !program.getFunctionMeta(frame.functionName);
        }

        if (localCount == 0)
            return OSRBailoutReason::NO_FUNCTION_FRAME;

        size_t localBase = context.callStack.empty() ? 0 : context.callStack.back().localBase;
        captureLocals(state, localBase, localCount, scriptFrame, context);

        // Operand stack above locals must be empty at JUMP_BACK for V1.
        size_t operandStackBase = localBase + localCount;
        if (context.stackManager->size() > operandStackBase)
            return OSRBailoutReason::OPERAND_STACK_NOT_EMPTY;

        state.loopStartOffset = loopStartOffset;
        state.loopEndOffset = loopEndOffset;
        state.jumpBackOffset = jumpBackOffset;
        state.loopConditionOffset = loopStartOffset + 1;
        state.localCount = localCount;
        state.functionName = functionName;
        state.resumeOffset = loopEndOffset + 1;

        return OSRBailoutReason::NONE;
    }

    void OSRManager::buildOSRContext(JitContext& jitCtx,
                                      const OSRState& state,
                                      const bytecode::BytecodeProgram& program,
                                      vm::runtime::ExecutionContext& context,
                                      vm::runtime::VirtualMachine& vm,
                                      JitCodeCache& codeCache,
                                      value::Value* inputLocals,
                                      value::Value* outputLocals)
    {
        jitCtx = JitContext{};
        jitCtx.args = nullptr;
        jitCtx.argCount = 0;
        jitCtx.hasReturnValue = false;
        jitCtx.program = &program;
        jitCtx.stackManager = context.stackManager.get();
        jitCtx.environment = vm.getEnvironment().get();
        jitCtx.vm = &vm;
        jitCtx.jitCodeCache = &codeCache;
        jitCtx.icTable = vm.getInlineCacheTable();

        size_t sepPos = state.functionName.find("::");
        if (sepPos != std::string::npos)
            jitCtx.callingClassName = state.functionName.substr(0, sepPos);

        jitCtx.osrLocals = inputLocals;
        jitCtx.osrLocalCount = state.localCount;
        jitCtx.osrOutputLocals = outputLocals;
        jitCtx.osrExitOffset = 0;
        jitCtx.osrExited = false;
    }

    SlotType OSRManager::inferSlotType(const value::Value& val)
    {
        if (value::isInt(val)) return SlotType::INT;
        if (value::isFloat(val)) return SlotType::FLOAT;
        if (value::isBool(val)) return SlotType::BOOL;
        // MYT-317: STRING_INLINE rolls into the STRING slot type so the
        // tracker doesn't see a spurious new type when a SSO concat result
        // flows through. JIT-side inline-string emission is out of scope;
        // the JIT guard on tag==STRING will fail for STRING_INLINE and route
        // through the interpreter, which is correct.
        if (value::isAnyString(val)) return SlotType::STRING;
        if (value::isObject(val)) return SlotType::OBJECT;
        // MYT-208: distinct slot type so the JIT type tracker propagates the
        // STACK_OBJECT tag through type-quickened opcodes (LOAD_LOCAL_*).
        if (value::isStackObject(val)) return SlotType::STACK_OBJECT;
        if (value::isNativeArray(val)) return SlotType::ARRAY;
        return SlotType::BOXED;
    }
}
