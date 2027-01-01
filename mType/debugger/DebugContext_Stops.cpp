#include "DebugContext.hpp"

#include <cstddef>
#include <utility>
#include "IScriptCalls.hpp"

// Where the script stops, how it goes on, and its calls meanwhile.
namespace debugger {

    void DebugContext::pause() {
        std::lock_guard<std::mutex> lock(pauseMutex);
        std::lock_guard<std::mutex> stateLock(stateMutex);
        // The debugger has gone: nobody would resume the script.
        if (state == ExecutionState::STOPPED) return;
        paused = true;
        state = ExecutionState::PAUSED;
        mode = DebugMode::PAUSED;
    }

    void DebugContext::leaveStop(ExecutionState nextState, std::optional<DebugMode> nextMode) {
        {
            std::lock_guard<std::mutex> lock(pauseMutex);
            std::lock_guard<std::mutex> stateLock(stateMutex);
            stepStartDepth = getCurrentDepth();
            steppedCall = nullptr;
            {
                std::lock_guard<std::mutex> callsLock(callStackMutex);
                stoppedCalls.reset();
            }
            if (nextMode) mode = *nextMode;
            state = nextState;
            paused = false;
        }
        pauseCondition.notify_all();
    }

    void DebugContext::resume() {
        leaveStop(ExecutionState::RUNNING, std::nullopt);
    }

    void DebugContext::stepInto() {
        leaveStop(ExecutionState::RUNNING, DebugMode::STEP_INTO);
    }

    void DebugContext::stepOver() {
        leaveStop(ExecutionState::RUNNING, DebugMode::STEP_OVER);
    }

    void DebugContext::stepOut() {
        leaveStop(ExecutionState::RUNNING, DebugMode::STEP_OUT);
    }

    void DebugContext::continueExecution() {
        leaveStop(ExecutionState::RUNNING, DebugMode::CONTINUE);
    }

    void DebugContext::stop() {
        leaveStop(ExecutionState::STOPPED, DebugMode::DISABLED);
    }

    DebugMode DebugContext::getMode() const {
        std::lock_guard<std::mutex> lock(stateMutex);
        return mode;
    }

    ExecutionState DebugContext::getState() const {
        std::lock_guard<std::mutex> lock(stateMutex);
        return state;
    }

    bool DebugContext::isPaused() const {
        return paused.load();
    }

    void DebugContext::waitForResume() {
        std::unique_lock<std::mutex> lock(pauseMutex);
        pauseCondition.wait(lock, [this] {
            return !paused.load() || getState() == ExecutionState::STOPPED;
        });
    }

    bool DebugContext::shouldPauseAt(const SourceLocation& location, const IScriptCalls* calls) {
        if (!enabled || getState() == ExecutionState::STOPPED) {
            return false;
        }

        // Internal or generated code has no line to stop at.
        if (location.getFilename().empty() || location.getFilename() == "<unknown>" || location.getLine() <= 0) {
            return false;
        }

        const int depth = hostFrameCount() + (calls ? calls->depth() : 0);
        const bool isNewLine = lineTrace.enter(static_cast<size_t>(depth), location);

        // While stepping only the steps count, not the breakpoints.
        const DebugMode currentMode = getMode();
        const bool isStepping = currentMode == DebugMode::STEP_INTO || currentMode == DebugMode::STEP_OVER ||
                                currentMode == DebugMode::STEP_OUT;
        if (isStepping && !steppedCall) {
            if (!shouldStopForStepping(location, depth)) return false;
            stopAt(DebugEvent(DebugEvent::Type::STEP_COMPLETE, location), calls);
            return true;
        }

        if (!isNewLine || !takesBreakpoint(location)) return false;
        stopAt(DebugEvent(DebugEvent::Type::BREAKPOINT_HIT, location), calls);
        return true;
    }

    void DebugContext::callStarted(const IScriptCalls& calls) {
        lineTrace.start(static_cast<size_t>(hostFrameCount() + calls.depth()));
    }

    void DebugContext::callWaits(const void* call, const IScriptCalls& calls) {
        const int depth = hostFrameCount() + calls.depth();
        std::lock_guard<std::mutex> lock(stateMutex);
        // Stepping out of it ends in the caller, which goes on at once.
        const bool stays = mode == DebugMode::STEP_INTO || mode == DebugMode::STEP_OVER;
        if (stays && !steppedCall && depth == stepStartDepth) steppedCall = call;
    }

    void DebugContext::callGoesOn(const void* call, const IScriptCalls& calls) {
        const int depth = hostFrameCount() + calls.depth();
        // It is still at the line of its `await`.
        const auto frames = calls.frames();
        lineTrace.start(static_cast<size_t>(depth));
        if (!frames.empty()) lineTrace.enter(static_cast<size_t>(depth), frames.back().location);
        std::lock_guard<std::mutex> lock(stateMutex);
        if (steppedCall != call) return;
        steppedCall = nullptr;
        stepStartDepth = depth;
        lastStopDepth = depth;
    }

    bool DebugContext::stopAtException(const DebugEvent& event, bool isUncaught, const IScriptCalls* calls) {
        if (getState() == ExecutionState::STOPPED || !shouldBreakOnException(isUncaught)) {
            return false;
        }
        stopAt(event, calls);
        return true;
    }

    // Whether there is a breakpoint at `location` that stops the script now. A
    // log point writes its message instead.
    bool DebugContext::takesBreakpoint(const SourceLocation& location) {
        BreakpointInfo info;
        if (!getBreakpointInfo(location.getFilename(), location.getLine(), info)) {
            return false;
        }
        if (info.isLogPoint()) {
            notifyEvent(DebugEvent(
                DebugEvent::Type::SCRIPT_STARTED,  // Reuse this for log output
                location,
                "LogPoint: " + info.logMessage
            ));
            return false;
        }
        return !info.hasCondition() || evaluateCondition(info.condition);
    }

    void DebugContext::stopAt(const DebugEvent& event, const IScriptCalls* calls) {
        lastStopLocation = event.location;
        lastStopDepth = hostFrameCount() + (calls ? calls->depth() : 0);
        if (calls) {
            StoppedCalls stopped{calls->frames(), calls->depth()};
            if (!stopped.frames.empty()) stopped.frames.back().location = event.location;
            std::lock_guard<std::mutex> lock(callStackMutex);
            stoppedCalls = std::move(stopped);
        }
        // Before the event: the debugger may answer it at once.
        pause();
        notifyEvent(event);
    }

    bool DebugContext::shouldStopForStepping(const SourceLocation& location, int depth) const {
        // The line of the last stop goes on.
        if (depth == lastStopDepth && location.getLine() == lastStopLocation.getLine() &&
            location.getFilename() == lastStopLocation.getFilename()) {
            return false;
        }

        std::lock_guard<std::mutex> lock(stateMutex);
        switch (mode) {
            case DebugMode::STEP_INTO:
                return true;

            case DebugMode::STEP_OVER:
                // Stop when we return to the same or shallower depth
                return depth <= stepStartDepth;

            case DebugMode::STEP_OUT:
                // Stop when we return to a shallower depth
                return depth < stepStartDepth;

            case DebugMode::CONTINUE:
            case DebugMode::PAUSED:
            case DebugMode::DISABLED:
                return false;
        }

        return false;
    }

    void DebugContext::pushCallFrame(const std::string& functionName, const SourceLocation& location) {
        std::lock_guard<std::mutex> lock(callStackMutex);
        int depth = static_cast<int>(callStack.size());
        callStack.emplace_back(functionName, location, depth);
    }

    void DebugContext::popCallFrame() {
        std::lock_guard<std::mutex> lock(callStackMutex);
        if (!callStack.empty()) {
            callStack.pop_back();
        }
    }

    int DebugContext::hostFrameCount() const {
        std::lock_guard<std::mutex> lock(callStackMutex);
        return static_cast<int>(callStack.size());
    }

    std::vector<CallFrame> DebugContext::getCallStack() const {
        std::lock_guard<std::mutex> lock(callStackMutex);
        std::vector<CallFrame> frames = callStack;
        if (!stoppedCalls || stoppedCalls->frames.empty()) return frames;

        // Once the script's own code runs, its VM knows where it is.
        if (!frames.empty() && frames.back().functionName == stoppedCalls->frames.front().functionName) {
            frames.pop_back();
        }
        frames.insert(frames.end(), stoppedCalls->frames.begin(), stoppedCalls->frames.end());
        for (size_t i = 0; i < frames.size(); ++i) {
            frames[i].depth = static_cast<int>(i);
        }
        return frames;
    }

    int DebugContext::getCurrentDepth() const {
        std::lock_guard<std::mutex> lock(callStackMutex);
        return static_cast<int>(callStack.size()) + (stoppedCalls ? stoppedCalls->depth : 0);
    }

} // namespace debugger
