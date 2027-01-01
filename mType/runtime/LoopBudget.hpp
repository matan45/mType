#pragma once
#include <chrono>
#include <cstddef>
#include <optional>

namespace runtime
{
    // Why EventLoop::run() returned.
    enum class LoopStatus
    {
        Drained,        // nothing is left that could run
        Stopped,        // stop()
        BudgetExceeded  // LoopBudget
    };

    // How long EventLoop::run() may go on; without limits as a default.
    struct LoopBudget
    {
        std::optional<std::chrono::milliseconds> time;
        std::optional<std::size_t> callbacks;  // jobs, timers and inbox callbacks
    };
}
