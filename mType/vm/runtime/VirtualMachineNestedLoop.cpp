#include "VirtualMachine.hpp"
#include <cstddef>
#include <exception>
#include <optional>
#include "utils/ExceptionHandler.hpp"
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
    // MYT-111 (ThrewBelowBoundary): the handler found the catch in a caller
    // frame above the boundary and has already unwound callStack and pushed
    // the exception value. That state only makes sense to the *outer* VM
    // loop; this one cannot resume from it (the instruction pointer is in a
    // popped frame). The caller rolls the handler's changes back, so the
    // outer loop sees its own state and runs its own handler.
    VirtualMachine::NestedLoopEnd VirtualMachine::runNestedLoop(size_t targetDepth, bool stopOnAwait,
                                                                bool countInstructions,
                                                                std::optional<std::exception_ptr>& escaped)
    {
        auto& currentProgram = executionCtx->program;
        const bool debugActive = isDebugActive();
        while (callStack.size() > targetDepth)
        {
            if (instructionPointer >= currentProgram->getInstructionCount() || (stopOnAwait && suspendedByAwait))
            {
                break;
            }
            const auto& instr = currentProgram->getInstruction(instructionPointer);
            if (debugActive)
            {
                debugPauseIfNeeded();
            }
            try
            {
                executeInstruction(instr);
            }
            catch (errors::UserException& e)
            {
                auto handlerResult = exceptionHandler->handleUserException(
                    e, instructionPointer, currentFinallyOffset);
                if (!handlerResult.handled || callStack.size() < targetDepth)
                {
                    escaped.emplace(std::current_exception());
                    return handlerResult.handled ? NestedLoopEnd::ThrewBelowBoundary : NestedLoopEnd::Threw;
                }
                instructionPointer = handlerResult.newInstructionPointer;
                if (handlerResult.jumpedToFinally)
                {
                    enterFinallyWithPending(e, handlerResult.newInstructionPointer);
                }
                continue;
            }
            if (countInstructions)
            {
                stats.instructionsExecuted++;
            }
            instructionPointer++;
        }
        return NestedLoopEnd::Returned;
    }

    bool VirtualMachine::runMiniInterpretLoop(size_t savedCallStackDepth,
                                              std::optional<std::exception_ptr>& escaped)
    {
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
                executeInstruction(instr);
            }
            catch (errors::UserException& e)
            {
                if (tryDispatchInScopeJitUserException(
                        e, savedCallStackDepth, jitCurrentProgram))
                {
                    continue;
                }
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
