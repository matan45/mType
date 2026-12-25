#pragma once

#include <string>
#include <utility>
#include <vector>
#include "NullNarrowingTracker.hpp"

namespace ast { class ASTNode; }

namespace vm::compiler::types
{
    // What a condition says once it has been evaluated.
    struct NullConditionFacts
    {
        std::vector<std::string> whenTrueNonNull;
        std::vector<std::string> whenFalseNonNull;
        // MYT-749: `while (true)` goes on past the loop only by a break.
        bool neverTrue = false;
        bool neverFalse = false;
    };

    /**
     * MYT-608, MYT-735, MYT-749: the null facts of a condition: `x == null`,
     * `x != null` (x a variable, a field path or an assignment to one),
     * `x isClassOf T`, `!c`, `a && b`, `a || b`, `true` and `false`.
     * `k?.v != null` is also about k. A fact of the left operand that the
     * right one assigns away is dropped.
     */
    NullConditionFacts analyzeNullCondition(ast::ASTNode* node);

    // The state inside a branch of a conditional expression that is only
    // inferred, not compiled; the state before is back at the end.
    class ScopedNullNarrowing
    {
    public:
        ScopedNullNarrowing(NullNarrowingTracker& tracker, const std::vector<std::string>& nonNull)
            : tracker(tracker), before(tracker.state())
        {
            for (const auto& key : nonNull)
            {
                tracker.narrowToNonNull(key);
            }
        }
        ~ScopedNullNarrowing() { tracker.setState(std::move(before)); }
        ScopedNullNarrowing(const ScopedNullNarrowing&) = delete;
        ScopedNullNarrowing& operator=(const ScopedNullNarrowing&) = delete;

    private:
        NullNarrowingTracker& tracker;
        NullFlowState before;
    };

    // MYT-608: a body of its own (NullNarrowingTracker::enterBody).
    class NullNarrowingBarrier
    {
    public:
        NullNarrowingBarrier(NullNarrowingTracker& tracker, NullNarrowingTracker::Barrier barrier)
            : tracker(tracker)
        {
            tracker.enterBody(barrier);
        }
        ~NullNarrowingBarrier() { tracker.exitBody(); }
        NullNarrowingBarrier(const NullNarrowingBarrier&) = delete;
        NullNarrowingBarrier& operator=(const NullNarrowingBarrier&) = delete;

    private:
        NullNarrowingTracker& tracker;
    };
}
