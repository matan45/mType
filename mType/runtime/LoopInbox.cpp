#include "LoopInbox.hpp"
#include <utility>

namespace runtime
{
    void LoopInbox::add(Item item)
    {
        {
            const std::lock_guard lock(mutex);
            if (closed) return;
            items.push_back(std::move(item));
        }
        arrived.notify_one();
    }

    void LoopInbox::post(std::function<void()> callback) { add(std::move(callback)); }

    void LoopInbox::complete(CompletionId id) { add(id); }

    void LoopInbox::requestStop()
    {
        {
            const std::lock_guard lock(mutex);
            stopping = true;
        }
        arrived.notify_one();
    }

    std::size_t LoopInbox::size() const
    {
        const std::lock_guard lock(mutex);
        return items.size();
    }

    std::optional<LoopInbox::Item> LoopInbox::take()
    {
        const std::lock_guard lock(mutex);
        if (items.empty()) return std::nullopt;
        std::optional<Item> first(std::move(items.front()));
        items.pop_front();
        return first;
    }

    bool LoopInbox::stopRequested() const
    {
        return stopping.load(std::memory_order_acquire);
    }

    void LoopInbox::clearStop()
    {
        const std::lock_guard lock(mutex);
        stopping = false;
    }

    void LoopInbox::wait(const std::optional<Clock::time_point>& until)
    {
        std::unique_lock lock(mutex);
        const auto awake = [this] { return stopping || !items.empty(); };
        if (until) arrived.wait_until(lock, *until, awake);
        else arrived.wait(lock, awake);
    }

    std::deque<LoopInbox::Item> LoopInbox::close()
    {
        const std::lock_guard lock(mutex);
        closed = true;
        return std::exchange(items, {});
    }
}
