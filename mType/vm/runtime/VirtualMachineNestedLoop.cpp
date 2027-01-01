#include "VirtualMachine.hpp"
#include <cstddef>
#include <cstdint>
#include <exception>
#include <optional>
#include <vector>
#include "utils/ExceptionHandler.hpp"
#include "utils/FrameTrace.hpp"
#include "../../errors/UserException.hpp"
#include "../bytecode/BytecodeProgram.hpp"

// The instruction loops that run on the native stack inside another loop:
// one for the interop entry points, one for the mini-interpreter. Each is a
// function of its own, and its catch blocks leave by returning (MYT-642, see
// the declarations in VirtualMachine.hpp).
namespace vm::runtime
{
    // The instruction is fetched from executionCtx->program, re-read every
    // time, so a cross-library call continues in the bytecode it switched to.
    //
    // VK-1378: these loops bypass interpretLoop, so they honour the debug
    // hook too. Otherwise breakpoints in engine-invoked methods (onUpdate
    // etc.), constructors and lambda callbacks never pause.
    //
    // MYT-111 / MYT-643: a catch in a frame below the boundary belongs to the
    // code that made the native call. The handler search stops at the
    // boundary (targetDepth is its unwind floor), so the exception escapes
    // here with the caller's frames untouched; once it has crossed the
    // native call, the outer loop's own handler finds that catch. (The
    // search used to unwind those frames too, and the entry points put a
    // copy of the whole call stack back.)
    bool VirtualMachine::runNestedLoop(size_t targetDepth, bool countInstructions,
                                       std::optional<std::exception_ptr>& escaped)
    {
        auto& currentProgram = executionCtx->program;
        bool debugActive = isDebugActive();
        while (callStack.size() > targetDepth && instructionPointer < currentProgram->getInstructionCount())
        {
            const auto& instr = currentProgram->getInstruction(instructionPointer);
            if (debugActive)
            {
                debugPauseIfNeeded();
            }
            try
            {
                if (passSafepoint()) debugActive = isDebugActive();
                executeInstruction(instr);
            }
            catch (errors::UserException& e)
            {
                utils::FrameTrace(*this).describe(e);
                debugStopAtException(e);
                auto handlerResult = exceptionHandler->handleUserException(
                    e, instructionPointer, targetDepth);
                if (!handlerResult.handled && rejectAsyncFrame(e, targetDepth))
                {
                    continue;
                }
                // With the floor a handled exception stays above it; the size
                // test only guards that.
                if (!handlerResult.handled || callStack.size() <= targetDepth)
                {
                    escaped.emplace(std::current_exception());
                    return false;
                }
                instructionPointer = handlerResult.newInstructionPointer;
                continue;
            }
            catch (errors::ScriptException& e)
            {
                utils::FrameTrace(*this).describe(e);
                if (rejectAsyncFrame(e, targetDepth)) continue;
                escaped.emplace(std::current_exception());
                return false;
            }
            if (countInstructions)
            {
                stats.instructionsExecuted++;
            }
            instructionPointer++;
        }
        return true;
    }

    VirtualMachine::NestedEntry VirtualMachine::captureNestedEntry() const noexcept
    {
        return NestedEntry{instructionPointer, callStack.size(), stackManager->size(),
                           executionCtx ? executionCtx->program : program};
    }

    void VirtualMachine::popFramesTo(size_t depth) noexcept
    {
        while (callStack.size() > depth)
        {
            // MYT-208: release stack-promoted allocations before pop.
            callStack.back().releaseStackObjects();
            callStack.pop_back();
        }
    }

    void VirtualMachine::restoreNestedEntry(const NestedEntry& entry)
    {
        popFramesTo(entry.depth);
        while (stackManager->size() > entry.stackSize)
        {
            stackManager->pop();
        }
        instructionPointer = entry.ip;
        if (executionCtx)
        {
            executionCtx->program = entry.executionProgram;
        }
    }

    bool VirtualMachine::runNestedLoopNoThrow(size_t targetDepth, std::optional<std::exception_ptr>& escaped)
    {
        try
        {
            return runNestedLoop(targetDepth, /*countInstructions=*/false, escaped);
        }
        catch (...)
        {
            escaped.emplace(std::current_exception());
            return false;
        }
    }

    bool VirtualMachine::runMiniInterpretLoop(size_t savedCallStackDepth,
                                              std::optional<std::exception_ptr>& escaped)
    {
        // The debugger runs without compiled code: this call is one the
        // interpreter makes itself (the toString() of a concatenation). It
        // stops there like in any other; this loop has no hook, for its speed.
        if (isDebugActive()) return runNestedLoopNoThrow(savedCallStackDepth, escaped);

        // executionCtx->program, re-read on every instruction via the
        // reference, so an executor that switches program (a cross-library
        // CALL) is honoured by the next instruction fetch.
        auto& jitCurrentProgram = executionCtx->program;
        while (callStack.size() > savedCallStackDepth)
        {
            if (instructionPointer >= jitCurrentProgram->getInstructionCount())
            {
                break;
            }

            const auto& instr = jitCurrentProgram->getInstruction(instructionPointer);

            try
            {
                passSafepoint();
                executeInstruction(instr);
            }
            catch (errors::UserException& e)
            {
                utils::FrameTrace(*this).describe(e);
                if (tryDispatchInScopeJitUserException(e, savedCallStackDepth))
                {
                    continue;
                }
                escaped.emplace(std::current_exception());
                return false;
            }
            catch (errors::ScriptException& e)
            {
                utils::FrameTrace(*this).describe(e);
                if (rejectAsyncFrame(e, savedCallStackDepth)) continue;
                escaped.emplace(std::current_exception());
                return false;
            }
            catch (...)
            {
                escaped.emplace(std::current_exception());
                return false;
            }

            instructionPointer++;
        }
        return true;
    }
}
