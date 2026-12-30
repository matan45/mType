#pragma once
#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace vm::compiler::types
{
    /**
     * MYT-749: what is known at one point of a body: the variables and field
     * paths that hold a value there, and whether the point can be reached.
     * Keys are NullFactKey spellings as NullNarrowingTracker resolves them.
     *
     * Every call, condition and branch keeps the state it starts from, so a
     * copy shares the facts until one of the two changes.
     */
    class NullFlowState
    {
    public:
        // Check: a null check or a type test found a value. Assignment: a
        // value that is not null was stored.
        enum class Origin { Check, Assignment };
        // Sorted by key: copied often, for every branch that learns something.
        using Facts = std::vector<std::pair<std::string, Origin>>;

        // The state where no path arrives: joining it changes nothing.
        static NullFlowState unreachable();

        void add(const std::string& key, Origin origin);
        // What either of them knows.
        void addAll(const NullFlowState& other);
        // Drops what is known about `key` and every path below it (`key.f`).
        void forget(const std::string& key);
        // Another path arrives here: only what both know holds.
        void join(const NullFlowState& other);
        // No path goes on from here. What is known is kept for the dead code.
        void leave() { reachable = false; }
        // Dead code is checked as if a path arrived.
        void enter() { reachable = true; }
        void requireReachable(const NullFlowState& other) { reachable = reachable && other.reachable; }

        [[nodiscard]] bool isReachable() const { return reachable; }
        [[nodiscard]] const Facts& facts() const;
        // How `key` is known to hold a value, if it is.
        [[nodiscard]] std::optional<Origin> find(const std::string& key) const;
        template <typename Predicate>
        void forgetIf(const Predicate& predicate)
        {
            const auto isForgotten = [&](const auto& fact) { return predicate(fact.first); };
            if (std::none_of(facts().begin(), facts().end(), isForgotten))
            {
                return;
            }
            Known& own = change();
            std::erase_if(own.facts, [&](const auto& fact) {
                const bool forgotten = isForgotten(fact);
                own.hash -= forgotten ? hashOf(fact.first, fact.second) : 0;
                return forgotten;
            });
        }

        [[nodiscard]] bool hasSameFacts(const NullFlowState& other) const;
        bool operator==(const NullFlowState& other) const
        {
            return reachable == other.reachable && hasSameFacts(other);
        }

        // To look something up by what is known, wherever that is.
        struct HashOfFacts
        {
            size_t operator()(const NullFlowState& state) const { return state.known ? state.known->hash : 0; }
        };
        struct SameFacts
        {
            bool operator()(const NullFlowState& a, const NullFlowState& b) const { return a.hasSameFacts(b); }
        };

    private:
        struct Known
        {
            Facts facts;
            size_t hash = 0;  // the sum over the facts: changes with each in one step
        };

        static size_t hashOf(const std::string& key, Origin origin);
        // The facts, no longer shared with a copy.
        Known& change();
        void put(const std::string& key, Origin origin);

        std::shared_ptr<Known> known;  // null: nothing is known
        bool reachable = true;
    };
}
