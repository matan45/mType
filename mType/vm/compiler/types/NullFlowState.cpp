#include "NullFlowState.hpp"
#include <functional>
#include <vector>

namespace vm::compiler::types
{
    NullFlowState NullFlowState::unreachable()
    {
        NullFlowState state;
        state.reachable = false;
        return state;
    }

    const NullFlowState::Facts& NullFlowState::facts() const
    {
        static const Facts none;
        return known ? known->facts : none;
    }

    size_t NullFlowState::hashOf(const std::string& key, Origin origin)
    {
        return std::hash<std::string>()(key) * 2 + (origin == Origin::Check ? 1 : 0);
    }

    NullFlowState::Known& NullFlowState::change()
    {
        if (!known)
        {
            known = std::make_shared<Known>();
        }
        else if (known.use_count() > 1)
        {
            known = std::make_shared<Known>(*known);
        }
        return *known;
    }

    void NullFlowState::put(const std::string& key, Origin origin)
    {
        Known& own = change();
        const auto [fact, isNew] = own.facts.try_emplace(key, origin);
        if (!isNew)
        {
            own.hash -= hashOf(key, fact->second);
            fact->second = origin;
        }
        own.hash += hashOf(key, origin);
    }

    void NullFlowState::add(const std::string& key, Origin origin)
    {
        // A check says more than an assignment: see InferredLocalType.
        const auto fact = facts().find(key);
        if (fact == facts().end() || (origin == Origin::Check && fact->second != origin))
        {
            put(key, origin);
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
        if (known == other.known)
        {
            return;
        }
        forgetIf([&](const std::string& fact) { return other.facts().count(fact) == 0; });
        std::vector<std::string> assigned;
        for (const auto& [key, origin] : facts())
        {
            if (origin == Origin::Check && other.facts().at(key) == Origin::Assignment)
            {
                assigned.push_back(key);
            }
        }
        for (const auto& key : assigned)
        {
            put(key, Origin::Assignment);
        }
    }

    bool NullFlowState::hasSameFacts(const NullFlowState& other) const
    {
        return known == other.known ||
               (HashOfFacts()(*this) == HashOfFacts()(other) && facts() == other.facts());
    }
}
