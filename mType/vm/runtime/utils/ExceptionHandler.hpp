#pragma once
#include <vector>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include "../../bytecode/BytecodeProgram.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../context/ExecutionContext.hpp"
#include "../../../errors/UserException.hpp"
#include "../stack/StackManager.hpp"

namespace vm::runtime::utils
{
    /**
     * Helper class for handling exceptions in the virtual machine
     * Extracted from VirtualMachine::interpretLoop() to improve maintainability
     * Handles: exception matching, catch block search, call frame unwinding
     */
    class ExceptionHandler
    {
    public:
        /**
         * Result of exception handling attempt
         */
        struct HandlingResult {
            bool handled;               // Was exception handled by a catch/finally block?
            size_t newInstructionPointer; // Where to resume execution (if handled)
            bool jumpedToFinally;       // True if jumped to FINALLY (needs re-throw after), false if jumped to CATCH
        };

        explicit ExceptionHandler(const bytecode::BytecodeProgram*& programRef,
                                 std::shared_ptr<StackManager> stackMgr,
                                 std::vector<CallFrame>& callStack,
                                 std::vector<const bytecode::BytecodeProgram*>* loadedProgs = nullptr);
        ~ExceptionHandler() = default;

        /**
         * Handle a user exception by searching for matching catch blocks
         * @param e The user exception to handle
         * @param currentIP Current instruction pointer where exception occurred
         * @param currentFinallyOffset Offset of currently executing finally block (SIZE_MAX if none)
         * @param unwindFloor MYT-643: for a loop that native code started
         *        (an interop call), the call-stack depth when it started. The
         *        search neither pops nor looks at the frames at and below it:
         *        they belong to the code that made the native call, whose own
         *        loop handles the exception once it has crossed that call.
         *        Empty for the outermost loop (search the whole stack).
         * @return HandlingResult indicating if exception was handled and where to resume
         */
        HandlingResult handleUserException(const errors::UserException& e,
                                          size_t currentIP,
                                          size_t currentFinallyOffset,
                                          std::optional<size_t> unwindFloor = std::nullopt);

    private:
        const bytecode::BytecodeProgram*& program;  // Reference to executionCtx->program for cross-library support
        std::shared_ptr<StackManager> stackManager;
        std::vector<CallFrame>& callStack;
        std::vector<const bytecode::BytecodeProgram*>* loadedPrograms;

        // Restore program pointer when unwinding across library boundaries
        void restoreProgramForCurrentFrame();

        // Helper methods
        /**
         * Get the appropriate exception table for the current execution context
         * Returns function/lambda/global exception table based on call stack
         */
        const bytecode::ExceptionTable* getExceptionTable() const;

        void unwindCallFrames(size_t targetIP, std::optional<size_t> unwindFloor);
        bool isInFinallyBlock(size_t catchIP, size_t currentFinallyOffset) const;
        void cleanupStack(size_t targetFrameBase);
        bool isAsyncFrame(const CallFrame& frame) const;

        // Pops the top frame while searching for a handler; returns its
        // return address (the call site to search in the caller's table).
        size_t popFrameForSearch();

        // Looks for a handler for `e` at `ip` in `table`. A catch unwinds to
        // its frame and pushes the exception; a finally is only pointed at.
        // True when `result` says where to continue.
        bool tryHandlerAt(const bytecode::ExceptionTable& table,
                          size_t ip,
                          const errors::UserException& e,
                          size_t currentFinallyOffset,
                          std::optional<size_t> unwindFloor,
                          HandlingResult& result);
    };
}
