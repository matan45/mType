#include "EventLoop.hpp"
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <utility>

// The loop's inbox: what background threads hand to the loop's thread
// (MYT-640). Everything else in EventLoop belongs to the loop's thread alone.
namespace runtime
{
    void EventLoop::drainInbox()
    {
        // Runs what was handed over before this call. Each item is taken
        // under the lock and run WITHOUT it: a callback may call post() or
        // expectCompletion() itself (e.g. a promise resolution that starts
        // the next network operation), and both lock the inbox. One at a
        // time, so what is behind a callback that throws stays in the inbox
        // for the next tick instead of being lost with a drained batch.
        std::size_t callbacks = 0;
        std::size_t completions = 0;
        {
            std::lock_guard<std::mutex> lock(inbox->mutex);
            callbacks = inbox->callbacks.size();
            completions = inbox->completed.size();
        }
        for (; callbacks > 0; --callbacks)
        {
            std::function<void()> callback;
            {
                std::lock_guard<std::mutex> lock(inbox->mutex);
                if (inbox->callbacks.empty())
                {
                    break;  // a callback ran the loop itself (runUntil)
                }
                callback = std::move(inbox->callbacks.front());
                inbox->callbacks.pop_front();
            }
            callback();
        }
        for (; completions > 0; --completions)
        {
            std::uint64_t id = 0;
            {
                std::lock_guard<std::mutex> lock(inbox->mutex);
                if (inbox->completed.empty())
                {
                    break;
                }
                id = inbox->completed.front();
                inbox->completed.pop_front();
            }
            auto found = pendingCompletions.find(id);
            if (found == pendingCompletions.end())
            {
                continue;  // signalled twice
            }
            auto onComplete = std::move(found->second);
            pendingCompletions.erase(found);
            onComplete();
        }
    }

    void EventLoop::post(std::function<void()> callback)
    {
        // MYT-640: called from background threads; this used to push onto a
        // queue the loop's thread swaps out in tick(), with no lock.
        std::lock_guard<std::mutex> lock(inbox->mutex);
        inbox->callbacks.push_back(std::move(callback));
    }

    std::function<void()> EventLoop::expectCompletion(std::function<void()> onComplete)
    {
        const std::uint64_t id = nextCompletionId++;
        pendingCompletions.emplace(id, std::move(onComplete));
        return [box = inbox, id]()
        {
            std::lock_guard<std::mutex> lock(box->mutex);
            if (!box->closed)
            {
                box->completed.push_back(id);
            }
        };
    }
} // namespace runtime
