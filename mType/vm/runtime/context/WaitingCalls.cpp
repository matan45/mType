#include "WaitingCalls.hpp"
#include <algorithm>
#include "AsyncContinuation.hpp"
#include "../../../value/PromiseValue.hpp"

namespace vm::runtime
{
    void WaitingCalls::add(const std::shared_ptr<AsyncContinuation>& call)
    {
        // Pruned when the list has doubled, so a call costs O(1) on average.
        if (calls.size() >= pruneAt)
        {
            std::erase_if(calls, [](const auto& watched) { return watched.expired(); });
            pruneAt = std::max<size_t>(16, calls.size() * 2);
        }
        call->setNumber(added++);
        calls.push_back(call);
    }

    std::vector<std::shared_ptr<AsyncContinuation>> WaitingCalls::all() const
    {
        std::vector<std::shared_ptr<AsyncContinuation>> waiting;
        for (const auto& watched : calls)
        {
            if (auto call = watched.lock(); call && call->isWaiting()) waiting.push_back(std::move(call));
        }
        return waiting;
    }

    void WaitingCalls::beginProgram()
    {
        firstOfProgram = added;
        lost.clear();
    }

    std::vector<std::shared_ptr<AsyncContinuation>> WaitingCalls::ofProgram() const
    {
        auto waiting = all();
        std::erase_if(waiting, [this](const auto& call) { return call->number() < firstOfProgram; });
        return waiting;
    }

    bool WaitingCalls::notesLost(const AsyncContinuation& call) const
    {
        constexpr size_t MOST_KEPT = 1000;
        return call.number() >= firstOfProgram && lost.size() < MOST_KEPT;
    }

    bool WaitingCalls::any(const std::function<bool(const CallFrame&)>& matches) const
    {
        const auto waiting = all();
        return std::any_of(waiting.begin(), waiting.end(), [&](const auto& call) { return matches(call->frame()); });
    }

    void WaitingCalls::abandonAll()
    {
        for (const auto& call : all()) call->abandon();
        calls.clear();
    }

    void WaitingCalls::abandonIf(const std::function<bool(const CallFrame&)>& isGone, const std::string& reason)
    {
        for (const auto& call : all())
        {
            if (!isGone(call->frame())) continue;
            call->abandon();
            // Whoever awaits it hears of it; nobody has to.
            call->result()->markHandled();
            call->result()->reject(reason);
        }
    }
}
