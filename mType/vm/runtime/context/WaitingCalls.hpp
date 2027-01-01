#pragma once
#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "../../../errors/SourceLocation.hpp"

namespace vm::runtime
{
    class AsyncContinuation;
    struct CallFrame;

    // Where a call waits, for a report.
    struct WaitingPlace
    {
        std::size_t number;  // AsyncContinuation::number()
        std::string function;
        errors::SourceLocation at;
    };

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

        // Those of the program that runs now, which are not of one the host
        // ran before, nor of a call the host itself made before.
        void beginProgram();
        std::vector<std::shared_ptr<AsyncContinuation>> ofProgram() const;
        // The promise they waited for is gone, and they with it. A program that
        // ends reports them like one that still waits. Of a host that never
        // ends a program, no more than a few are kept.
        bool notesLost(const AsyncContinuation& call) const;
        void noteLost(WaitingPlace place) { lost.push_back(std::move(place)); }
        const std::vector<WaitingPlace>& lostPlaces() const { return lost; }

        // The VM goes away or starts from the beginning: nobody is told.
        void abandonAll();
        // Those never go on. Each rejects its promise with `reason`, for a
        // call of another program that awaits it.
        void abandonIf(const std::function<bool(const CallFrame&)>& isGone, const std::string& reason);

    private:
        std::vector<std::weak_ptr<AsyncContinuation>> calls;
        std::vector<WaitingPlace> lost;
        size_t pruneAt = 16;
        size_t added = 0;
        size_t firstOfProgram = 0;
    };
}
