#pragma once
#include <string>
#include <unordered_map>

namespace vm::compiler::types
{
    /**
     * MYT-749: what is known at one point of a body: the variables and field
     * paths that hold a value there, and whether the point can be reached.
     * Keys are NullFactKey spellings as NullNarrowingTracker resolves them.
     */
    class NullFlowState
    {
    public:
        // Check: a null check or a type test found a value. Assignment: a
        // value that is not null was stored.
        enum class Origin { Check, Assignment };

        // The state where no path arrives: joining it changes nothing.
        static NullFlowState unreachable();

        void add(const std::string& key, Origin origin);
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
        [[nodiscard]] const std::unordered_map<std::string, Origin>& facts() const { return known; }
        template <typename Predicate>
        void forgetIf(const Predicate& predicate)
        {
            std::erase_if(known, [&](const auto& fact) { return predicate(fact.first); });
        }

    private:
        std::unordered_map<std::string, Origin> known;
        bool reachable = true;
    };
}
