#include "DebugContext.hpp"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <mutex>

namespace debugger {

    // Cache for current working directory (initialized once). MYT-629:
    // read once per process, by design (DebugContext is a process
    // singleton); relative breakpoint paths resolve against the directory
    // the process had when the first one was normalized.
    static std::string cachedCwd;
    static std::once_flag cwdInitFlag;

    // Helper function to normalize file paths for comparison
    // PERFORMANCE: Optimized to minimize filesystem I/O operations
    static std::string normalizePath(const std::string& path) {
        // Initialize CWD cache once (avoids repeated filesystem calls)
        std::call_once(cwdInitFlag, []() {
            try {
                cachedCwd = std::filesystem::current_path().string();
            } catch (...) {
                cachedCwd = ".";
            }
        });

        try {
            std::filesystem::path p(path);

            // Make absolute if relative (using cached CWD, no filesystem I/O)
            if (p.is_relative()) {
                p = std::filesystem::path(cachedCwd) / p;
            }

            // Use lexically_normal() instead of weakly_canonical()
            // This avoids filesystem access for path normalization
            std::string normalized = p.lexically_normal().string();

            // Convert to lowercase for case-insensitive comparison on Windows
            std::transform(normalized.begin(), normalized.end(), normalized.begin(), ::tolower);

            // Replace backslashes with forward slashes for consistency
            std::replace(normalized.begin(), normalized.end(), '\\', '/');

            return normalized;
        } catch (...) {
            // If path normalization fails, just return lowercase version
            std::string result = path;
            std::transform(result.begin(), result.end(), result.begin(), ::tolower);
            std::replace(result.begin(), result.end(), '\\', '/');
            return result;
        }
    }

    // Static member initialization
    std::unique_ptr<DebugContext> DebugContext::instance = nullptr;
    std::mutex DebugContext::instanceMutex;

    DebugContext::DebugContext()
        : mode(DebugMode::DISABLED),
          state(ExecutionState::NOT_STARTED),
          enabled(false),
          stepStartDepth(0),
          lastStopDepth(0),
          paused(false) {
    }

    DebugContext& DebugContext::getInstance() {
        std::lock_guard<std::mutex> lock(instanceMutex);
        if (!instance) {
            instance = std::unique_ptr<DebugContext>(new DebugContext());
        }
        return *instance;
    }

    void DebugContext::initialize() {
        getInstance().enable();
    }

    void DebugContext::shutdown() {
        std::lock_guard<std::mutex> lock(instanceMutex);
        if (instance) {
            instance->disable();
            instance.reset();
        }
    }

    void DebugContext::enable() {
        std::lock_guard<std::mutex> lock(stateMutex);
        enabled = true;
        state = ExecutionState::PAUSED;
        mode = DebugMode::PAUSED;
    }

    void DebugContext::disable() {
        std::lock_guard<std::mutex> lock(stateMutex);
        enabled = false;
        state = ExecutionState::STOPPED;
        mode = DebugMode::DISABLED;
    }

    bool DebugContext::isEnabled() const {
        return enabled.load();
    }

    void DebugContext::addBreakpoint(const std::string& filename, int line,
                                      const std::string& condition,
                                      const std::string& logMessage) {
        std::lock_guard<std::mutex> lock(breakpointMutex);

        // PERFORMANCE: Normalize path once at insertion time instead of on every lookup
        std::string normalizedFilename = normalizePath(filename);

        BreakpointInfo info;
        info.condition = condition;
        info.logMessage = logMessage;
        info.hitCount = 0;

        // Store with normalized path for O(1) lookup
        breakpoints[{normalizedFilename, line}] = info;
    }

    void DebugContext::removeBreakpoint(const std::string& filename, int line) {
        std::lock_guard<std::mutex> lock(breakpointMutex);

        // Normalize path for consistent lookup
        std::string normalizedFilename = normalizePath(filename);
        breakpoints.erase({normalizedFilename, line});
    }

    void DebugContext::clearBreakpoints(const std::string& filename) {
        std::lock_guard<std::mutex> lock(breakpointMutex);

        // Normalize path once for comparison (stored paths are already normalized)
        std::string normalizedFilename = normalizePath(filename);

        auto it = breakpoints.begin();
        while (it != breakpoints.end()) {
            // Compare against already-normalized stored path
            if (it->first.filename == normalizedFilename) {
                it = breakpoints.erase(it);
            } else {
                ++it;
            }
        }
    }

    void DebugContext::clearAllBreakpoints() {
        std::lock_guard<std::mutex> lock(breakpointMutex);
        breakpoints.clear();
    }

    bool DebugContext::hasBreakpoint(const SourceLocation& location) const {
        return hasBreakpoint(location.getFilename(), location.getLine());
    }

    bool DebugContext::hasBreakpoint(const std::string& filename, int line) const {
        std::lock_guard<std::mutex> lock(breakpointMutex);

        // PERFORMANCE: Normalize once and use O(1) hash lookup instead of O(n) iteration
        // This eliminates repeated normalizePath() calls on every breakpoint
        std::string normalizedFilename = normalizePath(filename);

        // Direct O(1) hash lookup - stored keys already have normalized paths
        return breakpoints.find({normalizedFilename, line}) != breakpoints.end();
    }

    bool DebugContext::getBreakpointInfo(const std::string& filename, int line, BreakpointInfo& outInfo) {
        std::lock_guard<std::mutex> lock(breakpointMutex);

        // PERFORMANCE: Normalize once and use O(1) hash lookup instead of O(n) iteration
        std::string normalizedFilename = normalizePath(filename);

        // Direct O(1) hash lookup - stored keys already have normalized paths
        auto it = breakpoints.find({normalizedFilename, line});
        if (it == breakpoints.end()) {
            return false;
        }

        it->second.hitCount++;
        outInfo = it->second;
        return true;
    }

    std::vector<BreakpointKey> DebugContext::getBreakpoints() const {
        std::lock_guard<std::mutex> lock(breakpointMutex);
        std::vector<BreakpointKey> keys;
        for (const auto& [key, info] : breakpoints) {
            keys.push_back(key);
        }
        return keys;
    }

    void DebugContext::setExceptionBreakpoints(const std::vector<std::string>& filters) {
        std::lock_guard<std::mutex> lock(exceptionMutex);
        exceptionBreakpoints.clear();
        for (const auto& filter : filters) {
            exceptionBreakpoints.insert(filter);
        }
    }

    void DebugContext::clearExceptionBreakpoints() {
        std::lock_guard<std::mutex> lock(exceptionMutex);
        exceptionBreakpoints.clear();
    }

    bool DebugContext::shouldBreakOnException(bool isUncaught) const {
        std::lock_guard<std::mutex> lock(exceptionMutex);

        // Check if we should break on all exceptions
        if (exceptionBreakpoints.find("all") != exceptionBreakpoints.end()) {
            return true;
        }

        // Check if we should break on uncaught exceptions only
        if (isUncaught && exceptionBreakpoints.find("uncaught") != exceptionBreakpoints.end()) {
            return true;
        }

        return false;
    }

    void DebugContext::setEventCallback(std::function<void(const DebugEvent&)> callback) {
        std::lock_guard<std::mutex> lock(callbackMutex);
        eventCallback = callback;
    }

    void DebugContext::notifyEvent(const DebugEvent& event) {
        std::lock_guard<std::mutex> lock(callbackMutex);
        if (eventCallback) {
            eventCallback(event);
        }
    }

    void DebugContext::setConditionEvaluator(std::function<bool(const std::string&)> evaluator) {
        std::lock_guard<std::mutex> lock(evaluatorMutex);
        conditionEvaluator = evaluator;
    }

    bool DebugContext::evaluateCondition(const std::string& condition) {
        std::lock_guard<std::mutex> lock(evaluatorMutex);

        if (!conditionEvaluator) {
            // No evaluator set, treat as always true (fail-safe behavior)
            return true;
        }

        try {
            return conditionEvaluator(condition);
        } catch (...) {
            // If evaluation fails, default to true (pause anyway)
            return true;
        }
    }

} // namespace debugger
