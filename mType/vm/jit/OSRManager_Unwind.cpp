#include "OSRManager.hpp"
#include <cstddef>
#include <iostream>
#include <typeinfo>
#include "JitHelpers.hpp"
#include "guards/DeoptimizationHandler.hpp"
#include "../runtime/VirtualMachine.hpp"
#include "../../value/ValueShim.hpp"
#include "../../errors/ScriptException.hpp"
#include <exception>
#include <vector>

namespace vm::jit
{
    namespace
    {
        // MYT-608: a script error (UserException / RuntimeException) raised
        // through a JIT helper, as opposed to an internal helper failure or
        // an AWAIT deopt (OSRDeoptException).
        bool isScriptException(const std::exception_ptr& ep)
        {
            try
            {
                std::rethrow_exception(ep);
            }
            catch (const errors::ScriptException&)
            {
                return true;
            }
            catch (...)
            {
                return false;
            }
        }

        // Counts a compiled loop as running (OSRManager::isRunning).
        struct RunningLoop
        {
            size_t& count;
            explicit RunningLoop(size_t& c) : count(c) { ++count; }
            ~RunningLoop() { --count; }
        };

        std::vector<value::Value> entryLocals(const OSRState& state)
        {
            std::vector<value::Value> locals;
            locals.reserve(state.locals.size());
            for (const auto& slot : state.locals)
            {
                locals.push_back(slot.value);
            }
            return locals;
        }
    }

    bool OSRManager::executeOSRLoop(OSRLoopFunction func,
                                     const OSRState& state,
                                     const bytecode::BytecodeProgram& program,
                                     vm::runtime::ExecutionContext& context,
                                     vm::runtime::VirtualMachine& vm,
                                     JitCodeCache& codeCache)
    {
        std::vector<value::Value> inputLocals(state.localCount);
        for (const auto& slotInfo : state.locals)
        {
            if (slotInfo.slot < state.localCount)
            {
                inputLocals[slotInfo.slot] = slotInfo.value;
            }
        }
        // Output locals start as the inputs (for deopt safety).
        std::vector<value::Value> outputLocals = inputLocals;

        JitContext jitCtx;
        buildOSRContext(jitCtx, state, program, context, vm, codeCache,
                        inputLocals.data(), outputLocals.data());

        try
        {
            {
                const RunningLoop running(runningLoops);
                func(&jitCtx);
            }

            if (jitCtx.pendingException)
            {
                // MYT-608: a script error from a fault exit (array bounds,
                // casts, compares, ...) carries the loop's current locals in
                // outputLocals. They go back to the interpreter below, so a
                // catch in this function sees them.
                if (jitCtx.osrFaultExit && isScriptException(jitCtx.pendingException))
                {
                    resumeAtBackEdge(std::move(outputLocals), state, context);
                }
                // MYT-254: any other exception thrown by a JIT helper was
                // caught at the helper's site and stored on the JIT context,
                // since exceptions can't unwind through asmjit-generated
                // frames. Rethrow BEFORE inspecting osrExited / writing back
                // updatedLocals so the catches below restore the pre-OSR
                // locals.
                std::rethrow_exception(jitCtx.pendingException);
            }

            if (jitCtx.osrExited)
            {
                lastResult.success = true;
                lastResult.deoptimized = false;
                lastResult.resumeIP = jitCtx.osrExitOffset;
                lastResult.updatedLocals = std::move(outputLocals);
                writeBackState(lastResult, state, context);
                return true;
            }

            // Loop function returned without setting osrExited.
            return false;
        }
        catch (const OSRDeoptException& e)
        {
            guards::DeoptState deoptState;
            deoptState.reason = guards::DeoptReason::EXCEPTION_THROWN;
            deoptState.bytecodeOffset = e.bytecodeOffset;
            deoptState.locals = std::move(outputLocals);

            guards::DeoptimizationHandler::handleDeopt(deoptState, state, context);

            lastResult.success = false;
            lastResult.deoptimized = true;
            lastResult.resumeIP = e.bytecodeOffset;
            return true;
        }
        catch (const std::exception& e)
        {
            // MYT-248/249/250: surface the typed exception name + message
            // before rolling back state and rethrowing. Without this an
            // exception thrown by a native helper (use-after-free, bad alloc,
            // logic_error from MethodResolver, etc.) bubbles up through the
            // VM loop's UserException-only catch and is silently swallowed
            // when Main.cpp's std::exception catch can't classify it as a
            // script error.
            //
            // MYT-608: a script error from a fault exit already handed the
            // loop's current locals back above; it is the script's error, not
            // a helper failure, so it is rethrown as is.
            if (jitCtx.osrFaultExit && dynamic_cast<const errors::ScriptException*>(&e))
            {
                throw;
            }
            std::cerr << "[OSR] caught std::exception during JIT loop execution: "
                      << typeid(e).name() << ": " << e.what()
                      << " (jumpBackOffset=" << state.jumpBackOffset << ")\n";
            std::cerr.flush();
            resumeAtBackEdge(entryLocals(state), state, context);
            throw;
        }
        catch (...)
        {
            // MYT-248/249/250: silent-zero-output failure mode for the three
            // benchmarks — a non-std exception (or SEH if MSVC is configured
            // to translate them) escapes from JIT-emitted code or the IC
            // populate path. Make it visible so the next repro is not silent.
            std::cerr << "[OSR] caught unknown (non-std) exception during JIT "
                      << "loop execution (jumpBackOffset=" << state.jumpBackOffset
                      << "). Likely culprit: JIT helper returning into freed memory, "
                      << "stale IC entry, or SEH from JIT-emitted code.\n";
            std::cerr.flush();

            resumeAtBackEdge(entryLocals(state), state, context);
            throw;
        }
    }

    void OSRManager::resumeAtBackEdge(std::vector<value::Value> locals,
                                      const OSRState& state,
                                      vm::runtime::ExecutionContext& context)
    {
        lastResult.success = false;
        lastResult.deoptimized = true;
        lastResult.resumeIP = state.jumpBackOffset;
        lastResult.updatedLocals = std::move(locals);
        writeBackState(lastResult, state, context);
    }

    void OSRManager::writeBackState(const OSRResult& result,
                                     const OSRState& state,
                                     vm::runtime::ExecutionContext& context)
    {
        size_t localBase = context.callStack.empty() ? 0 : context.callStack.back().localBase;

        for (size_t i = 0; i < result.updatedLocals.size() && i < state.localCount; ++i)
        {
            size_t stackIdx = localBase + i;
            if (stackIdx < context.stackManager->size())
            {
                context.stackManager->getStack()[stackIdx] = result.updatedLocals[i];
            }
        }

        // MYT-153 Bug #2: also mirror writes into the SharedStackFrame, when
        // one is attached to the current call frame. VariableExecutor's
        // handleStoreLocal pre-populates this frame on every named local
        // store (speculative bookkeeping for potential lambda capture), and
        // handleLoadLocal reads from it *before* the stack — so skipping the
        // update here leaves post-OSR reads serving the captured pre-OSR
        // values. captureState already rejects `originatingLambda` frames
        // and frames with external sharedFrame owners, so any sharedFrame
        // reaching this point is the ordinary per-function bookkeeping copy.
        if (!context.callStack.empty() &&
            !context.callStack.back().originatingLambda &&
            context.callStack.back().sharedFrame)
        {
            auto sharedFrame = context.callStack.back().sharedFrame;
            for (size_t i = 0; i < result.updatedLocals.size() && i < state.localCount; ++i)
            {
                sharedFrame->setLocal(i, result.updatedLocals[i]);
            }
        }

        // -1 because the interpreter loop increments after the OSR return.
        context.instructionPointer = result.resumeIP - 1;
    }
}
