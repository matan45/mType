#include "VirtualMachine.hpp"

#include <cstddef>
#include "utils/ExceptionHandler.hpp"
#include "utils/FrameTrace.hpp"
#include "utils/ScriptCalls.hpp"
#include "../bytecode/OpCode.hpp"
#include "../../debugger/DebugHookHelper.hpp"
#include "../../errors/SourceLocation.hpp"
#include "../../errors/UserException.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/ValueShim.hpp"

// What the instruction loops tell the debugger.
namespace vm::runtime
{
    // VK-1378: Shared debug gate. interpretLoop caches the result of
    // isDebugActive() and refreshes it on the GC interval; the interop invoke
    // loops compute it once per call. Both then call debugPauseIfNeeded()
    // before each executeInstruction so breakpoints honour every interpreter
    // execution path, not just interpretLoop. (The JIT mini-interpreter has
    // no hook: see runMiniInterpretLoop.)
    bool VirtualMachine::isDebugActive() const
    {
        return debuggingEnabled && debugger::DebugHookHelper::isDebuggingEnabled();
    }

    void VirtualMachine::debugPauseIfNeeded()
    {
        // MYT-549: the executing program's source map. The instruction pointer
        // indexes the program the loops fetch from, which is a library's
        // inside a library frame (an interop call into a library, a
        // cross-library CALL); main's map gave the wrong file and line.
        const auto* executing = executionCtx && executionCtx->program ? executionCtx->program : program;
        const utils::ScriptCalls calls(*this);

        const auto* function = callStack.empty() ? nullptr : executing->getFunctionMeta(callStack.back().functionName);
        if (instructionPointer == (function ? function->startOffset : executing->getEntryPoint()))
        {
            debugger::DebugHookHelper::callStarted(calls);
        }

        auto* loc = executing->getSourceLocation(instructionPointer);
        if (loc && loc->line > 0 && !loc->filename.empty())
        {
            errors::SourceLocation location(loc->filename,
                                            static_cast<int>(loc->line),
                                            static_cast<int>(loc->column));
            if (debugger::DebugHookHelper::shouldPause(location, calls))
            {
                debugger::DebugHookHelper::waitForResume();
            }
        }
    }

    void VirtualMachine::debugStopAtException(const errors::UserException& thrown)
    {
        if (!isDebugActive() || !isNewException(thrown)) return;

        // A rejection is thrown where it is awaited, and the instruction
        // pointer is behind the AWAIT by now.
        auto at = thrown.getAwaitedAt();
        if (!at) at = utils::FrameTrace(*this).place();
        debugger::DebugHookHelper::handleException(
            thrown.getExceptionTypeName(), thrown.what(),
            at.value_or(errors::SourceLocation(currentSourceFile, currentSourceLine, 0)),
            !exceptionHandler->isCaught(thrown, instructionPointer), utils::ScriptCalls(*this));
    }

    // An exception comes to the loops again when it leaves a native call, a
    // finally block or an awaited call. A `throw` of a caught one is news.
    bool VirtualMachine::isNewException(const errors::UserException& thrown)
    {
        const auto* executing = executionCtx && executionCtx->program ? executionCtx->program : program;
        const auto opcode = instructionPointer < executing->getInstructionCount()
            ? executing->getInstruction(instructionPointer).opcode : bytecode::OpCode::HALT;
        if (opcode == bytecode::OpCode::RETHROW) return false;

        const auto& value = thrown.getExceptionValue();
        const auto exception = value::isObject(value) ? value::asObject(value) : nullptr;
        const bool isShown = exception && lastShownException.lock() == exception;
        lastShownException = exception;
        return !isShown || opcode == bytecode::OpCode::THROW;
    }
}
