#pragma once
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>
#include "SavedCallStacks.hpp"
#include "../../../errors/UserException.hpp"
#include "../../../value/ValueType.hpp"

namespace vm::runtime
{
    // An async body the interop driver started, while it waits for a promise
    // (MYT-113): only what is the body's own. Its callers have gone on, so it
    // may resume on another call stack than the one it was started from;
    // stackBase says where its operands began, to move its frames by.
    struct SuspendedBody
    {
        std::shared_ptr<SavedCallStacks::Frames> frames;
        std::vector<value::Value> operands;
        size_t stackBase = 0;
        size_t instructionPointer = 0;
        size_t finallyOffset = SIZE_MAX;

        // A finally block of the body that awaits while an exception is
        // propagating: the exception, and the owning frame's depth in the body.
        std::unique_ptr<errors::UserException> pendingException;
        size_t pendingFinallyOffset = SIZE_MAX;
        size_t pendingFinallyDepth = 0;

        SuspendedBody() = default;
        SuspendedBody(const SuspendedBody&) = delete;
        SuspendedBody& operator=(const SuspendedBody&) = delete;

        // A body that never resumes still owns its frames' stack objects.
        ~SuspendedBody()
        {
            if (!frames) return;
            for (auto& frame : *frames) frame.releaseStackObjects();
        }
    };
}
