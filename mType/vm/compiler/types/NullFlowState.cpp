#include "NullFlowState.hpp"
#include <functional>

namespace vm::compiler::types
{
    namespace
    {
        template <typename FactList>
        auto position(FactList& facts, const std::string& key)
        {
            return std::lower_bound(facts.begin(), facts.end(), key,
                                    [](const auto& fact, const std::string& name) { return fact.first < name; });
        }

        // Calls `visit` with each of `facts` and the origin of the same fact in
        // `others`, null when it is not there. Both are sorted: one pass.
        template <typename Visit>
        void lookUpAll(const NullFlowState::Facts& facts, const NullFlowState::Facts& others, const Visit& visit)
        {
            auto other = others.begin();
            for (const auto& fact : facts)
            {
                while (other != others.end() && other->first < fact.first)
                {
                    ++other;
                }
                const bool found = other != others.end() && other->first == fact.first;
                visit(fact, found ? &other->second : nullptr);
            }
        }
    }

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

    std::optional<NullFlowState::Origin> NullFlowState::find(const std::string& key) const
    {
        const auto fact = position(facts(), key);
        return fact != facts().end() && fact->first == key ? std::optional(fact->second) : std::nullopt;
    }

    void NullFlowState::put(const std::string& key, Origin origin)
    {
        Known& own = change();
        const auto fact = position(own.facts, key);
        if (fact != own.facts.end() && fact->first == key)
        {
            own.hash -= hashOf(key, fact->second);
            fact->second = origin;
        }
        else
        {
            own.facts.emplace(fact, key, origin);
        }
        own.hash += hashOf(key, origin);
    }

    void NullFlowState::add(const std::string& key, Origin origin)
    {
        // A check says more than an assignment: see InferredLocalType.
        const auto earlier = find(key);
        if (!earlier || (origin == Origin::Check && *earlier != origin))
        {
            put(key, origin);
        }
    }

    void NullFlowState::addAll(const NullFlowState& other)
    {
        if (known == other.known)
        {
            return;
        }
        Facts missing;
        lookUpAll(other.facts(), facts(), [&](const auto& fact, const Origin* own) {
            if (!own || (fact.second == Origin::Check && *own != Origin::Check))
            {
                missing.push_back(fact);
            }
        });
        for (const auto& [key, origin] : missing)
        {
            put(key, origin);
        }
    }

    void NullFlowState::forget(const std::string& key)
    {
        const std::string below = key + ".";
        auto first = position(facts(), below);
        auto last = first;
        while (last != facts().end() && last->first.starts_with(below))
        {
            ++last;
        }
        if (first == last && !find(key))
        {
            return;
        }
        // Places, which stay right when the facts are copied for the change.
        const auto from = first - facts().begin();
        const auto to = last - facts().begin();
        Known& own = change();
        const auto drop = [&](auto begin, auto end) {
            std::for_each(begin, end, [&](const auto& fact) { own.hash -= hashOf(fact.first, fact.second); });
            own.facts.erase(begin, end);
        };
        drop(own.facts.begin() + from, own.facts.begin() + to);
        if (const auto fact = position(own.facts, key); fact != own.facts.end() && fact->first == key)
        {
            drop(fact, fact + 1);
        }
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
        auto both = std::make_shared<Known>();
        lookUpAll(facts(), other.facts(), [&](const auto& fact, const Origin* theirs) {
            if (theirs)
            {
                const Origin origin = *theirs == Origin::Check ? fact.second : Origin::Assignment;
                both->facts.emplace_back(fact.first, origin);
                both->hash += hashOf(fact.first, origin);
            }
        });
        if (both->hash != HashOfFacts()(*this) || both->facts != facts())
        {
            known = std::move(both);  // else the block stays shared
        }
    }

    bool NullFlowState::hasSameFacts(const NullFlowState& other) const
    {
        return known == other.known ||
               (HashOfFacts()(*this) == HashOfFacts()(other) && facts() == other.facts());
    }
}
