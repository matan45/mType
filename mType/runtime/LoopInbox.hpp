#pragma once
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <mutex>
#include <optional>
#include <variant>

namespace runtime
{
    /**
     * What other threads hand to the thread of an event loop, and how they
     * wake it: the only state of a loop another thread touches (MYT-640).
     *
     * Shared with the completion signals, so one that is called after the
     * loop is gone finds the inbox closed instead of a dangling loop.
     */
    class LoopInbox
    {
    public:
        using Clock = std::chrono::steady_clock;
        using CompletionId = std::uint64_t;
        using Item = std::variant<std::function<void()>, CompletionId>;

        // Any thread. Nothing happens once the inbox is closed.
        void post(std::function<void()> callback);
        void complete(CompletionId id);
        void requestStop();

        // The loop's thread.
        std::size_t size() const;
        std::optional<Item> take();
        bool stopRequested() const;
        void clearStop();
        // Sleeps until there is an item, a stop is requested or `until` has come.
        void wait(const std::optional<Clock::time_point>& until);
        // Gives back what nobody took, for its thread to destroy.
        std::deque<Item> close();

    private:
        void add(Item item);

        mutable std::mutex mutex;
        std::condition_variable arrived;
        std::deque<Item> items;
        std::atomic<bool> stopping{false};  // written under the mutex
        bool closed = false;
    };
}
