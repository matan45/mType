#include "DebugHookHelper.hpp"
#include  <iostream>

namespace debugger
{
    bool DebugHookHelper::preExecuteHook(ast::ASTNode* node)
    {
        if (!isDebuggingEnabled())
        {
            return false;
        }

        if (!node)
        {
            return false;
        }

        const SourceLocation& location = node->getLocation();

        // Only check for valid source locations
        if (location.getFilename().empty() || location.getLine() <= 0)
        {
            return false;
        }

        // Check if we should pause at this location
        DebugContext& debugCtx = DebugContext::getInstance();
        bool shouldPause = debugCtx.shouldPauseAt(location);

        if (shouldPause)
        {
            // Block until debugger resumes
            debugCtx.waitForResume();
            return true;
        }

        return false;
    }

    void DebugHookHelper::postExecuteHook(ast::ASTNode* node)
    {
        // Currently no post-execution logic needed
        // Can be extended in the future for profiling, tracing, etc.
    }

    void DebugHookHelper::enterFunctionHook(
        const std::string& functionName,
        const SourceLocation& location)
    {
        if (!isDebuggingEnabled())
        {
            return;
        }

        DebugContext& debugCtx = DebugContext::getInstance();
        debugCtx.pushCallFrame(functionName, location);
    }

    void DebugHookHelper::exitFunctionHook(const std::string& functionName)
    {
        if (!isDebuggingEnabled())
        {
            return;
        }

        DebugContext& debugCtx = DebugContext::getInstance();
        debugCtx.popCallFrame();
    }

    bool DebugHookHelper::shouldPause(const SourceLocation& location, const IScriptCalls& calls)
    {
        if (!isDebuggingEnabled())
        {
            return false;
        }

        DebugContext& debugCtx = DebugContext::getInstance();
        return debugCtx.shouldPauseAt(location, &calls);
    }

    void DebugHookHelper::callStarted(const IScriptCalls& calls)
    {
        if (isDebuggingEnabled())
        {
            DebugContext::getInstance().callStarted(calls);
        }
    }

    void DebugHookHelper::callWaits(const void* call, const IScriptCalls& calls)
    {
        if (isDebuggingEnabled()) DebugContext::getInstance().callWaits(call, calls);
    }

    void DebugHookHelper::callGoesOn(const void* call, const IScriptCalls& calls)
    {
        if (isDebuggingEnabled()) DebugContext::getInstance().callGoesOn(call, calls);
    }

    void DebugHookHelper::waitForResume()
    {
        if (!isDebuggingEnabled())
        {
            return;
        }

        DebugContext& debugCtx = DebugContext::getInstance();
        debugCtx.waitForResume();
    }

    void DebugHookHelper::notifyScriptStart(const std::string& scriptPath)
    {
        if (!isDebuggingEnabled())
        {
            return;
        }

        SourceLocation loc(scriptPath, 1, 1);

        DebugContext& debugCtx = DebugContext::getInstance();
        debugCtx.notifyEvent(DebugEvent(
            DebugEvent::Type::SCRIPT_STARTED,
            loc,
            "Script started: " + scriptPath
        ));
    }

    void DebugHookHelper::notifyScriptComplete(const std::string& scriptPath, bool failed)
    {
        if (!isDebuggingEnabled())
        {
            return;
        }

        SourceLocation loc(scriptPath, 0, 0);

        DebugContext& debugCtx = DebugContext::getInstance();
        debugCtx.notifyEvent(DebugEvent(
            DebugEvent::Type::SCRIPT_COMPLETE,
            loc,
            (failed ? "Script failed: " : "Script completed: ") + scriptPath
        ));
    }

    bool DebugHookHelper::handleException(
        const std::string& exceptionType,
        const std::string& message,
        const SourceLocation& location,
        bool isUncaught,
        const IScriptCalls& calls)
    {
        if (!isDebuggingEnabled())
        {
            return false;
        }

        DebugContext& debugCtx = DebugContext::getInstance();
        const DebugEvent event(DebugEvent::Type::EXCEPTION_THROWN, location, exceptionType + ": " + message);
        if (!debugCtx.stopAtException(event, isUncaught, &calls))
        {
            return false;
        }
        debugCtx.waitForResume();
        return true;
    }
} // namespace debugger
