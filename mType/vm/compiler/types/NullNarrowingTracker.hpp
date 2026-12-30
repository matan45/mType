#pragma once
#include <functional>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>
#include "NullFlowState.hpp"

namespace vm::compiler::types
{
    struct NullConditionFacts;

    /**
     * Tracks the variables and field paths (MYT-608: `this.f`, `x.f.g`) that
     * are known not to be null at the point being compiled, used for smart
     * casts: after `if (x != null)` x reads as non-nullable.
     *
     * MYT-749: one state per point (NullFlowState) instead of a stack of
     * scopes. A statement that splits the control flow saves the state, runs
     * each path on it and joins what the paths end with, so `if (k == null)
     * { k = new Int(5); }` leaves a value in k, and a guard in a branch says
     * nothing after the branch. A path that returns, throws, breaks or
     * continues does not arrive at the join; Jump keeps what a break or a
     * continue knows for the end of its loop or switch.
     */
    class NullNarrowingTracker
    {
    public:
        // MYT-608: which facts from outside a body still sees. Paths:
        // variables only (a lambda body: a field may change before the lambda
        // runs). All: none (a function or method body).
        enum class Barrier { Paths, All };

        // The target of break and continue, or a finally block on the way.
        struct Jump
        {
            enum class Kind { Loop, Switch, Finally };
            Kind kind;
            NullFlowState breaks = NullFlowState::unreachable();
            NullFlowState continues = NullFlowState::unreachable();
            std::vector<std::string> assigned;  // Finally: what the block assigns
        };

        [[nodiscard]] const NullFlowState& state() const { return current; }
        void setState(NullFlowState state) { current = std::move(state); }
        void join(const NullFlowState& other) { current.join(other); }

        // The state where a condition with these facts is true (or false).
        void assumeTrue(const NullConditionFacts& facts);
        void assumeFalse(const NullConditionFacts& facts);

        void narrowToNonNull(const std::string& key,
                             NullFlowState::Origin origin = NullFlowState::Origin::Check);
        [[nodiscard]] bool isNarrowedNonNull(const std::string& key) const;

        // MYT-608: `key` was assigned.
        void invalidate(const std::string& key);
        void invalidate(const std::vector<std::string>& keys);
        // MYT-749: `key = value`, where the value is known not to be null or
        // may be (TypeInferenceEngine::isKnownNonNull).
        void store(const std::string& key, bool nonNull);

        // Return, throw: no path goes on.
        void leave() { current.leave(); }
        // Code that no path reaches (UnreachableCode).
        void enterUnreachable() { current.enter(); }
        void enterJump(Jump::Kind kind, std::vector<std::string> assigned = {});
        Jump exitJump();
        void leaveByBreak() { leaveTo(/*isBreak*/ true); }
        void leaveByContinue() { leaveTo(/*isBreak*/ false); }

        // A body of its own; what was known outside is back after it.
        void enterBody(Barrier barrier);
        void exitBody();

        // MYT-611: in a lambda body, what was known outside about these
        // variables, or about every one, no longer holds: a lambda runs later,
        // when a variable assigned in between (analysis::LambdaCaptureStability)
        // may be null again.
        void hideOuterFacts(const std::unordered_set<std::string>& names, bool all);

        // MYT-749: while on, only checks count: what a local declared without
        // a type is declared as (InferredLocalType).
        bool setChecksOnly(bool on) { return std::exchange(checksOnly, on); }

        // MYT-608: spells every key one way before it is stored or looked up
        // (TypeInferenceEngine::canonicalNullKey: a bare field name from
        // `this`, a local with its declaration).
        void setKeyResolver(std::function<std::string(const std::string&)> resolver);
        [[nodiscard]] std::vector<std::string> resolveAll(const std::vector<std::string>& keys) const;

        // MYT-612 (Kotlin's rule): a variable that a lambda or other callable
        // nested in the body being compiled assigns never narrows there
        // (analysis::ClosureAssignmentScan); `all`: the scan gave up. Returns
        // the previous set, for the caller to restore.
        struct ClosureAssigned
        {
            std::unordered_set<std::string> names;
            bool all = false;
        };
        ClosureAssigned setClosureAssigned(ClosureAssigned assigned);

        // MYT-612: likewise for a global that any callable of the program
        // assigns, in every body (a function can run between a check and a
        // use anywhere). `isGlobal` tells a global from a local of that name.
        void addProgramClosureAssigned(const ClosureAssigned& assigned);
        void setGlobalPredicate(std::function<bool(const std::string&)> isGlobal);

    private:
        struct Body
        {
            NullFlowState state;
            std::vector<Jump> jumps;
        };

        std::string resolve(const std::string& key) const;
        bool isClosureAssigned(const std::string& key) const;
        void leaveTo(bool isBreak);

        NullFlowState current;
        std::vector<Jump> jumps;
        std::vector<Body> outerBodies;
        bool checksOnly = false;
        std::function<std::string(const std::string&)> keyResolver;
        ClosureAssigned closureAssigned;
        ClosureAssigned programClosureAssigned;
        std::function<bool(const std::string&)> globalPredicate;
    };
}
