#include "SavedCallStacks.hpp"
#include <algorithm>
#include <utility>

namespace vm::runtime
{
    std::shared_ptr<SavedCallStacks::Frames> SavedCallStacks::keep(Frames frames)
    {
        // Pruned when the list has doubled, so a call costs O(1) on average.
        if (stacks.size() >= pruneAt)
        {
            std::erase_if(stacks, [](const auto& watched) { return watched.expired(); });
            pruneAt = std::max<size_t>(16, stacks.size() * 2);
        }
        auto kept = std::make_shared<Frames>(std::move(frames));
        stacks.push_back(kept);
        return kept;
    }

    void SavedCallStacks::abandonAll()
    {
        abandonIf([](const CallFrame&) { return true; });
        stacks.clear();
    }

    void SavedCallStacks::abandonIf(const std::function<bool(const CallFrame&)>& isGone)
    {
        for (const auto& watched : stacks)
        {
            const auto frames = watched.lock();
            if (!frames || std::none_of(frames->begin(), frames->end(), isGone)) continue;
            for (auto& frame : *frames) frame.releaseStackObjects();
            frames->clear();
        }
    }
}
