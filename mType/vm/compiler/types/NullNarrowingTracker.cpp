#include "NullNarrowingTracker.hpp"
#include <algorithm>
#include <utility>
#include "NullConditionFacts.hpp"
#include "NullFactKey.hpp"

namespace vm::compiler::types
{
    void NullNarrowingTracker::assumeTrue(const NullConditionFacts& facts)
    {
        for (const auto& key : facts.whenTrueNonNull)
        {
            narrowToNonNull(key);
        }
        if (facts.neverTrue)
        {
            leave();
        }
    }

    void NullNarrowingTracker::assumeFalse(const NullConditionFacts& facts)
    {
        for (const auto& key : facts.whenFalseNonNull)
        {
            narrowToNonNull(key);
        }
        if (facts.neverFalse)
        {
            leave();
        }
    }

    void NullNarrowingTracker::narrowToNonNull(const std::string& key, NullFlowState::Origin origin)
    {
        const std::string resolved = resolve(key);
        if (!isClosureAssigned(resolved))
        {
            current.add(resolved, origin);
        }
    }

    bool NullNarrowingTracker::isNarrowedNonNull(const std::string& key) const
    {
        const auto fact = current.facts().find(resolve(key));
        return fact != current.facts().end() && !(checksOnly && fact->second == NullFlowState::Origin::Assignment);
    }

    void NullNarrowingTracker::invalidate(const std::string& key)
    {
        current.forget(resolve(key));
    }

    void NullNarrowingTracker::invalidate(const std::vector<std::string>& keys)
    {
        for (const auto& key : keys)
        {
            invalidate(key);
        }
    }

    void NullNarrowingTracker::store(const std::string& key, bool nonNull)
    {
        invalidate(key);
        if (nonNull)
        {
            narrowToNonNull(key, NullFlowState::Origin::Assignment);
        }
    }

    void NullNarrowingTracker::enterJump(Jump::Kind kind, std::vector<std::string> assigned)
    {
        jumps.push_back({kind, NullFlowState::unreachable(), NullFlowState::unreachable(), std::move(assigned)});
    }

    NullNarrowingTracker::Jump NullNarrowingTracker::exitJump()
    {
        Jump jump = std::move(jumps.back());
        jumps.pop_back();
        return jump;
    }

    // The finally blocks on the way run before the target is reached.
    void NullNarrowingTracker::leaveTo(bool isBreak)
    {
        NullFlowState left = current;
        for (auto jump = jumps.rbegin(); jump != jumps.rend(); ++jump)
        {
            if (jump->kind == Jump::Kind::Finally)
            {
                for (const auto& key : jump->assigned)
                {
                    left.forget(key);
                }
            }
            else if (isBreak || jump->kind == Jump::Kind::Loop)
            {
                (isBreak ? jump->breaks : jump->continues).join(left);
                break;
            }
        }
        leave();
    }

    void NullNarrowingTracker::enterBody(Barrier barrier)
    {
        outerBodies.push_back({current, std::move(jumps)});
        jumps.clear();
        if (barrier == Barrier::All)
        {
            current = NullFlowState();
            return;
        }
        NullFlowState inherited;
        for (const auto& [key, origin] : current.facts())
        {
            if (key.find('.') == std::string::npos && key.find("::") == std::string::npos)
            {
                inherited.add(key, origin);
            }
        }
        current = std::move(inherited);
    }

    void NullNarrowingTracker::exitBody()
    {
        current = std::move(outerBodies.back().state);
        jumps = std::move(outerBodies.back().jumps);
        outerBodies.pop_back();
    }

    void NullNarrowingTracker::hideOuterFacts(const std::unordered_set<std::string>& names, bool all)
    {
        current.forgetIf([&](const std::string& key) { return all || names.count(NullFactKey::rootName(key)) > 0; });
    }

    // MYT-612: the root of the key (`b` of `b.f`) is assigned by a callable
    // nested in the body, or is a global some callable of the program assigns.
    bool NullNarrowingTracker::isClosureAssigned(const std::string& key) const
    {
        const std::string root = NullFactKey::rootName(key);
        if (root == "this" || root == "super" || root.find("::") != std::string::npos)
        {
            return false;
        }
        if (closureAssigned.all || closureAssigned.names.count(root) > 0)
        {
            return true;
        }
        const bool programAssigned = programClosureAssigned.all || programClosureAssigned.names.count(root) > 0;
        return programAssigned && globalPredicate && globalPredicate(root);
    }

    NullNarrowingTracker::ClosureAssigned NullNarrowingTracker::setClosureAssigned(ClosureAssigned assigned)
    {
        std::swap(closureAssigned, assigned);
        return assigned;
    }

    void NullNarrowingTracker::addProgramClosureAssigned(const ClosureAssigned& assigned)
    {
        programClosureAssigned.names.insert(assigned.names.begin(), assigned.names.end());
        programClosureAssigned.all = programClosureAssigned.all || assigned.all;
    }

    void NullNarrowingTracker::setGlobalPredicate(std::function<bool(const std::string&)> isGlobal)
    {
        globalPredicate = std::move(isGlobal);
    }

    void NullNarrowingTracker::setKeyResolver(std::function<std::string(const std::string&)> resolver)
    {
        keyResolver = std::move(resolver);
    }

    std::vector<std::string> NullNarrowingTracker::resolveAll(const std::vector<std::string>& keys) const
    {
        std::vector<std::string> resolved;
        for (const auto& key : keys)
        {
            resolved.push_back(resolve(key));
        }
        return resolved;
    }

    std::string NullNarrowingTracker::resolve(const std::string& key) const
    {
        return keyResolver ? keyResolver(key) : key;
    }
}
