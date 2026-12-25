#include "NullFlowState.hpp"

namespace vm::compiler::types
{
    NullFlowState NullFlowState::unreachable()
    {
        NullFlowState state;
        state.reachable = false;
        return state;
    }

    void NullFlowState::add(const std::string& key, Origin origin)
    {
        // A check says more than an assignment: see InferredLocalType.
        const auto [fact, isNew] = known.try_emplace(key, origin);
        if (!isNew && origin == Origin::Check)
        {
            fact->second = origin;
        }
    }

    void NullFlowState::forget(const std::string& key)
    {
        const std::string below = key + ".";
        forgetIf([&](const std::string& fact) { return fact == key || fact.starts_with(below); });
    }

    void NullFlowState::join(const NullFlowState& other)
    {
        if (!other.reachable)
        {
            return;
        }
        if (!reachable)
        {
            *this = other;
            return;
        }
        forgetIf([&](const std::string& fact) { return other.known.count(fact) == 0; });
        for (auto& [key, origin] : known)
        {
            if (other.known.at(key) == Origin::Assignment)
            {
                origin = Origin::Assignment;
            }
        }
    }
}
