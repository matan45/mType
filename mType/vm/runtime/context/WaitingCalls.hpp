#pragma once
#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace vm::runtime
{
    class AsyncContinuation;
    struct CallFrame;

    // The calls of a VM that wait at an `await`. This list only watches them;
    // see AsyncContinuation for who owns one. A call names its program by
    // index, as a running one does, so the VM has to find it when a library is
    // unloaded: the library may not go while one is in its code, and the
    // indices of the later programs move.
    class WaitingCalls
    {
    public:
        void add(const std::shared_ptr<AsyncContinuation>& call);

        // The one that began to wait first comes first.
        std::vector<std::shared_ptr<AsyncContinuation>> all() const;
        bool any(const std::function<bool(const CallFrame&)>& matches) const;

        // The VM goes away or starts from the beginning: nobody is told.
        void abandonAll();
        // Those never go on. Each rejects its promise with `reason`, for a
        // call of another program that awaits it.
        void abandonIf(const std::function<bool(const CallFrame&)>& isGone, const std::string& reason);

    private:
        std::vector<std::weak_ptr<AsyncContinuation>> calls;
        size_t pruneAt = 16;
    };
}
