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
        };

        explicit ExceptionHandler(const bytecode::BytecodeProgram*& programRef,
                                 std::shared_ptr<StackManager> stackMgr,
                                 std::vector<CallFrame>& callStack,
                                 std::vector<const bytecode::BytecodeProgram*>* loadedProgs = nullptr);
        ~ExceptionHandler() = default;

        /**
         * Handle a user exception by searching for a matching catch block or
         * a finally block. When there is one, the frames above it are gone,
         * and the exception is the only operand of its frame: the CATCH or
         * FINALLY there takes it. (A finally block keeps it in a local and
         * throws it again when it ends.)
         * @param e The user exception to handle
         * @param currentIP Current instruction pointer where exception occurred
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
                                          std::optional<size_t> unwindFloor = std::nullopt);

        // MYT-757: whether a catch block of a running call will take `e`, in
        // the end: a finally block only passes it on, and so does a native
        // call. In an async function it becomes the rejection of its promise.
        bool isCaught(const errors::UserException& e, size_t currentIP) const;

        // Pops the calls above the innermost one of an async function. False,
        // and nothing is popped, when there is none above `floor`.
        bool unwindToAsyncCall(size_t floor);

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
        static const bytecode::ExceptionTable* tableOf(const bytecode::BytecodeProgram& program,
                                                       const CallFrame& frame);

        void unwindCallFrames(size_t targetIP, std::optional<size_t> unwindFloor);
        void cleanupStack(size_t targetFrameBase);
        // Drops what the interrupted expressions of the top frame left on the
        // operand stack, above its locals.
        void dropOperands();
        static bool isAsyncFrame(const bytecode::BytecodeProgram& program, const CallFrame& frame);

        // Pops the top frame while searching for a handler; returns its
        // return address (the call site to search in the caller's table).
        size_t popFrameForSearch();

        // Looks for a handler for `e` at `ip` in `table`: unwinds to its frame
        // and pushes the exception. True when `result` says where to continue.
        bool tryHandlerAt(const bytecode::ExceptionTable& table,
                          size_t ip,
                          const errors::UserException& e,
                          std::optional<size_t> unwindFloor,
                          HandlingResult& result);
    };
}
