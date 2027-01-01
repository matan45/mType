#include "ExceptionHandler.hpp"
#include "FrameLayout.hpp"
#include <cstddef>
#include <cstdint>
#include "../../bytecode/OpCode.hpp"
#include "../../profiler/ProfilerHookHelper.hpp"

namespace vm::runtime::utils
{
    ExceptionHandler::ExceptionHandler(const bytecode::BytecodeProgram*& progRef,
                                       std::shared_ptr<StackManager> stackMgr,
                                       std::vector<CallFrame>& callStack,
                                       std::vector<const bytecode::BytecodeProgram*>* loadedProgs)
        : program(progRef)
          , stackManager(stackMgr)
          , callStack(callStack)
          , loadedPrograms(loadedProgs)
    {
    }

    void ExceptionHandler::restoreProgramForCurrentFrame()
    {
        if (!loadedPrograms || callStack.empty()) return;
        const auto& frame = callStack.back();
        if (frame.programIndex < loadedPrograms->size()) {
            program = (*loadedPrograms)[frame.programIndex];
        }
    }

    void ExceptionHandler::unwindCallFrames(size_t targetIP, std::optional<size_t> unwindFloor)
    {
        // MYT-643: never below the floor (the frames there are the caller's).
        while (!callStack.empty() && (!unwindFloor || callStack.size() > *unwindFloor))
        {
            const CallFrame& frame = callStack.back();

            // Safety check: if targetIP is beyond program bounds, stop unwinding
            if (targetIP >= program->getInstructionCount())
            {
                break;
            }

            // Check if the target IP is within the current function's range.
            // MYT-197: O(1) handle-keyed metadata lookup.
            auto* funcMetadata = program->getFunctionMeta(frame.functionName);
            if (funcMetadata)
            {
                size_t funcStart = funcMetadata->startOffset;
                size_t funcEnd = funcStart + funcMetadata->instructionCount;

                // If target is within this function, stop unwinding
                if (targetIP >= funcStart && targetIP < funcEnd)
                {
                    break;
                }
            }
            else if (frame.originatingLambda)
            {
                // MYT-197: lambda frames carry originatingLambda — use that
                // signal instead of a <lambda> substring search on the
                // resolved frame name. Don't unwind if CATCH/FINALLY is
                // inside the lambda itself.
                break;
            }
            else
            {
                // MYT-208: __script_main__ has no FunctionMetadata (it's
                // synthesised by VirtualMachine, not registered via
                // BytecodeProgram::registerFunction). Without a range to
                // compare against, the previous logic fell through and
                // popped script_main during exception unwind — leaving the
                // catch handler running with no live frame and (now that
                // releaseStackObjects fires here) freeing top-level locals
                // that the rest of the script still uses. The script-main
                // frame's lifetime is the entire program; stop unwinding
                // here so the catch resumes inside script_main with all
                // top-level locals (and stack-promoted allocations like
                // `tests = new ExceptionFinallyTests()`) still alive.
                break;
            }

            if (vm::profiler::ProfilerHookHelper::isProfilingEnabled())
            {
                vm::profiler::ProfilerHookHelper::onFunctionExit(
                    program->getFrameName(frame.functionName));
            }

            // Target is outside this function - unwind the call frame.
            // MYT-208: release stack-promoted allocations BEFORE pop so the
            // pool gets the slot back on every unwind path.
            // MYT-643: read before the pop: `frame` refers to the popped element.
            const size_t poppedFrameBase = frame.frameBase;
            callStack.back().releaseStackObjects();
            callStack.pop_back();

            // Clean up the stack
            cleanupStack(poppedFrameBase);

            // Restore program pointer when unwinding across library boundaries
            restoreProgramForCurrentFrame();
        }
    }

    void ExceptionHandler::cleanupStack(size_t targetFrameBase)
    {
        // Safety check: don't try to pop more than what's on the stack
        size_t currentSize = stackManager->size();
        if (targetFrameBase >= currentSize)
        {
            return; // Nothing to clean up
        }

        while (stackManager->size() > targetFrameBase)
        {
            stackManager->getStack().pop_back();
        }
    }

    const bytecode::ExceptionTable* ExceptionHandler::getExceptionTable() const
    {
        // Determine which exception table to use based on current execution context
        if (callStack.empty())
        {
            // Global scope
            return &program->getGlobalExceptionTable();
        }
        return tableOf(*program, callStack.back());
    }

    const bytecode::ExceptionTable* ExceptionHandler::tableOf(const bytecode::BytecodeProgram& program,
                                                              const CallFrame& frame)
    {
        // Get function name from the call frame.
        // MYT-197: try O(1) handle-keyed metadata first.
        bytecode::FunctionNameHandle functionNameHandle = frame.functionName;
        const auto* funcMetadata = program.getFunctionMeta(functionNameHandle);
        if (funcMetadata && funcMetadata->exceptionTable.size() > 0)
        {
            return &funcMetadata->exceptionTable;
        }

        // Fallback: the call frame may store a bare name (e.g. "riskyDivide") while the
        // compiler registered the mangled name (e.g. "riskyDivide/int,int") with the
        // exception table. Search for a matching function by prefix. Cold path
        // — resolving the handle here is fine.
        if (!funcMetadata || funcMetadata->exceptionTable.size() == 0)
        {
            const std::string& functionName = program.getFrameName(functionNameHandle);
            for (const auto& [fname, fmeta] : program.getFunctions())
            {
                if (fname.rfind(functionName, 0) == 0 && fname.size() > functionName.size()
                    && (fname[functionName.size()] == '/' || fname[functionName.size()] == '$')
                    && fmeta.exceptionTable.size() > 0)
                {
                    return &fmeta.exceptionTable;
                }
            }
        }

        // Return empty exception table from exact match if it exists
        if (funcMetadata)
        {
            return &funcMetadata->exceptionTable;
        }

        // Lambda without metadata - check if originatingLambda has a function name
        if (frame.originatingLambda)
        {
            bytecode::FunctionNameHandle lambdaFuncHandle =
                frame.originatingLambda->functionName;
            const auto* lambdaMetadata = program.getFunctionMeta(lambdaFuncHandle);
            if (lambdaMetadata)
            {
                return &lambdaMetadata->exceptionTable;
            }
        }

        // Fallback to global table
        return &program.getGlobalExceptionTable();
    }

    bool ExceptionHandler::isAsyncFrame(const bytecode::BytecodeProgram& program, const CallFrame& frame)
    {
        // MYT-197: O(1) handle-keyed metadata lookup.
        const auto* fm = program.getFunctionMeta(frame.functionName);
        return fm && fm->isAsync;
    }

    bool ExceptionHandler::isCaught(const errors::UserException& e, size_t currentIP) const
    {
        const auto takes = [&e](const bytecode::ExceptionTable& table, size_t ip) {
            return table.hasCatch(ip, e.getExceptionTypeName(), e.getExceptionValue());
        };
        if (callStack.empty())
        {
            return takes(program->getGlobalExceptionTable(), currentIP);
        }
        size_t ip = currentIP;
        for (auto frame = callStack.rbegin(); frame != callStack.rend(); ++frame)
        {
            const bool isLoaded = loadedPrograms && frame->programIndex < loadedPrograms->size();
            const auto& owner = isLoaded ? *(*loadedPrograms)[frame->programIndex] : *program;
            if (takes(*tableOf(owner, *frame), ip)) return true;
            if (isAsyncFrame(owner, *frame)) return false;
            ip = frame->returnAddress;
        }
        return false;
    }

    bool ExceptionHandler::unwindToAsyncCall(size_t floor)
    {
        const auto isAsync = [this](const CallFrame& frame) {
            const bool isLoaded = loadedPrograms && frame.programIndex < loadedPrograms->size();
            return isAsyncFrame(isLoaded ? *(*loadedPrograms)[frame.programIndex] : *program, frame);
        };
        size_t depth = callStack.size();
        while (depth > floor && !isAsync(callStack[depth - 1])) --depth;
        if (depth <= floor) return false;
        while (callStack.size() > depth) (void)popFrameForSearch();
        return true;
    }

    size_t ExceptionHandler::popFrameForSearch()
    {
        CallFrame& frame = callStack.back();
        // Read before the pop: `frame` refers to the popped element.
        const size_t callSiteIP = frame.returnAddress;  // where this function was called from
        const size_t frameBase = frame.frameBase;

        if (vm::profiler::ProfilerHookHelper::isProfilingEnabled())
        {
            vm::profiler::ProfilerHookHelper::onFunctionExit(program->getFrameName(frame.functionName));
        }

        // MYT-208: release stack-promoted allocations BEFORE pop.
        frame.releaseStackObjects();
        callStack.pop_back();
        cleanupStack(frameBase);
        // MYT-636: the caller's exception table is in the caller's program
        // (a library frame, or a lambda's frame, can sit between them).
        restoreProgramForCurrentFrame();
        return callSiteIP;
    }

    void ExceptionHandler::dropOperands()
    {
        if (callStack.empty())
        {
            return;
        }
        const CallFrame& frame = callStack.back();
        if (const auto locals = localSlotCount(*program, frame))
        {
            cleanupStack(frame.localBase + *locals);
        }
    }

    bool ExceptionHandler::tryHandlerAt(const bytecode::ExceptionTable& table,
                                        size_t ip,
                                        const errors::UserException& e,
                                        std::optional<size_t> unwindFloor,
                                        HandlingResult& result)
    {
        const bytecode::ExceptionTableEntry* handler =
            table.findHandler(ip, e.getExceptionTypeName(), e.getExceptionValue());
        if (!handler)
        {
            return false;
        }
        const size_t handlerIP = handler->hasCatchHandler() ? handler->catchIP : handler->finallyIP;
        unwindCallFrames(handlerIP, unwindFloor);
        dropOperands();
        stackManager->push(e.getExceptionValue());
        result.handled = true;
        result.newInstructionPointer = handlerIP;
        return true;
    }

    ExceptionHandler::HandlingResult ExceptionHandler::handleUserException(
        const errors::UserException& e,
        size_t currentIP,
        std::optional<size_t> unwindFloor)
    {
        HandlingResult result;
        result.handled = false;
        result.newInstructionPointer = currentIP;

        // MYT-643: the frames at and below the floor belong to the code that
        // called into the VM from native code. That code's own loop searches
        // them, once the exception has crossed the native call.
        const auto aboveFloor = [&]() {
            return !unwindFloor || callStack.size() > *unwindFloor;
        };
        if (!aboveFloor())
        {
            return result;
        }

        // A handler in the current scope.
        if (tryHandlerAt(*getExceptionTable(), currentIP, e, unwindFloor, result))
        {
            return result;
        }

        // Otherwise unwind the callers one frame at a time: pop a frame, then
        // look for a handler at its call site in the caller's table (the
        // global table once the stack is empty).
        while (!callStack.empty() && aboveFloor())
        {
            // MYT-115: an async function's body is a catch-search boundary.
            // Leave the frame on the call stack so VirtualMachineLoop's
            // async-rejection path can turn the uncaught exception into a
            // rejection of the function's Promise.
            if (isAsyncFrame(*program, callStack.back()))
            {
                return result;  // handled=false, frame intact
            }

            const size_t callSiteIP = popFrameForSearch();
            if (!aboveFloor())
            {
                return result;  // MYT-643: the caller is below the floor
            }
            if (tryHandlerAt(*getExceptionTable(), callSiteIP, e, unwindFloor, result))
            {
                return result;
            }
        }

        // No handler found anywhere
        return result;
    }
}
