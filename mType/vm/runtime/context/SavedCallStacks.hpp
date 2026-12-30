#pragma once
#include <cstddef>
#include <functional>
#include <memory>
#include <vector>
#include "ExecutionContext.hpp"

namespace vm::runtime
{
    // Call frames the VM put aside, to put back later: those of the suspended
    // async bodies. They name programs by index, as active frames do, so the
    // VM has to find them when a library is unloaded: the library may not go
    // while one of them is in its code, and the indices of the later programs
    // move.
    //
    // The holder of the frames owns them. This list only watches: frames
    // whose holder is gone (the body finished, or nothing can settle the
    // promise it waits for any more) keep no library loaded.
    class SavedCallStacks
    {
    public:
        using Frames = std::vector<CallFrame>;

        std::shared_ptr<Frames> keep(Frames frames);

        template <typename Visit>
        void forEachFrame(Visit visit) const
        {
            for (const auto& watched : stacks)
            {
                if (const auto frames = watched.lock())
                {
                    for (auto& frame : *frames) visit(frame);
                }
            }
        }

        // The programs are gone: empties every saved stack, or those with a
        // frame `isGone` names. Its holder finds nothing to put back.
        void abandonAll();
        void abandonIf(const std::function<bool(const CallFrame&)>& isGone);

    private:
        std::vector<std::weak_ptr<Frames>> stacks;
        size_t pruneAt = 16;
    };
}
