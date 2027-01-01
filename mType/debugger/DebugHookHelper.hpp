#pragma once

#include "DebugContext.hpp"
#include "IScriptCalls.hpp"
#include "../ast/ASTNode.hpp"
#include <memory>

namespace debugger {

    /**
     * Helper class providing static methods to integrate debugging hooks
     * into the evaluator without tight coupling.
     *
     * This class follows the Helper/Utility pattern and provides convenient
     * methods for the evaluator to check for debug conditions and manage
     * debugging state during execution.
     */
    class DebugHookHelper {
    public:
        /**
         * Call before evaluating any AST node (statement level)
         *
         * This checks if debugger should pause at this location and handles
         * the pause/resume logic if necessary.
         *
         * @param node The AST node about to be evaluated
         * @return true if execution should pause, false otherwise
         */
        static bool preExecuteHook(ast::ASTNode* node);

        /**
         * Call after evaluating an AST node
         *
         * @param node The AST node that was just evaluated
         */
        static void postExecuteHook(ast::ASTNode* node);

        /**
         * Puts a frame of the host below the script's calls, which the
         * debugger asks from the VM (MYT-757): "<main>", before the script runs
         *
         * @param functionName Name of the frame
         * @param location Source location of the frame
         */
        static void enterFunctionHook(
            const std::string& functionName,
            const SourceLocation& location
        );

        /**
         * Takes the last frame of the host away again
         *
         * @param functionName Name of the frame
         */
        static void exitFunctionHook(const std::string& functionName);

        /**
         * Check if debugging is currently enabled
         *
         * This is a fast check that can be used to avoid unnecessary work
         * when debugging is not active.
         *
         * @return true if debugging is enabled
         */
        static inline bool isDebuggingEnabled() {
            return DebugContext::getInstance().isEnabled();
        }

        /**
         * Check if should pause at the given location
         *
         * @param location The source location to check
         * @param calls The calls of the script
         * @return true if execution should pause
         */
        static bool shouldPause(const SourceLocation& location, const IScriptCalls& calls);

        /**
         * Tell the debugger that the last one of `calls` starts
         */
        static void callStarted(const IScriptCalls& calls);

        /**
         * Tell the debugger that the last one of `calls` waits at an `await`,
         * and that it goes on. `call` is the same both times.
         */
        static void callWaits(const void* call, const IScriptCalls& calls);
        static void callGoesOn(const void* call, const IScriptCalls& calls);

        /**
         * Wait for debugger to resume execution
         *
         * This blocks the current thread until the debugger sends a continue
         * or step command.
         */
        static void waitForResume();

        /**
         * Notify debugger of script start
         *
         * @param scriptPath Path to the script being executed
         */
        static void notifyScriptStart(const std::string& scriptPath);

        /**
         * Notify debugger of script completion
         *
         * @param scriptPath Path to the script that completed
         * @param failed Whether an error ended it
         */
        static void notifyScriptComplete(const std::string& scriptPath, bool failed = false);

        /**
         * Handle exception breakpoint
         *
         * Call this when an exception is thrown, before the search for its
         * handler takes the frames of the throw away. This will check if we
         * should break on this exception, and wait for the debugger if so.
         *
         * @param exceptionType Type of exception
         * @param message Exception message
         * @param location Location where exception occurred
         * @param isUncaught Whether no script code will catch it
         * @param calls The calls of the script
         * @return true if execution was paused
         */
        static bool handleException(
            const std::string& exceptionType,
            const std::string& message,
            const SourceLocation& location,
            bool isUncaught,
            const IScriptCalls& calls
        );
    };

} // namespace debugger
