#include "JitCallSites.hpp"

#include <algorithm>
#include <utility>

namespace vm::jit
{
    JitCallSites::JitCallSites(std::vector<Place> places, std::vector<Call> calls, std::size_t frameBytes)
        : places(std::move(places)), calls(std::move(calls)), frameBytes(frameBytes)
    {
    }

    std::vector<JitCallSites::Frame> JitCallSites::runningFrames(const void* code, const void* const* returnSlot) const
    {
        std::vector<Frame> frames;
        if (frameBytes == 0 || !returnSlot) return frames;

        const Call* call = nullptr;
        do
        {
            // The slot of the call this frame waits for.
            returnSlot -= frameBytes / sizeof(void*);
            call = callReturningTo(reinterpret_cast<std::uintptr_t>(*returnSlot) - reinterpret_cast<std::uintptr_t>(code));
            if (call) frames.push_back(frameAt(call->place));
        }
        while (call && call->isRecursive);
        return frames;
    }

    const JitCallSites::Call* JitCallSites::callReturningTo(std::uintptr_t offset) const
    {
        const auto found = std::lower_bound(calls.begin(), calls.end(), offset, [](const Call& call, std::uintptr_t wanted) {
            return call.returnOffset < wanted;
        });
        return found != calls.end() && found->returnOffset == offset ? &*found : nullptr;
    }

    JitCallSites::Frame JitCallSites::frameAt(std::uint32_t place) const
    {
        Frame frame{places[place]};
        while (frame.back().isInlined()) frame.push_back(places[frame.back().inlinedAt]);
        std::reverse(frame.begin(), frame.end());
        return frame;
    }
}
