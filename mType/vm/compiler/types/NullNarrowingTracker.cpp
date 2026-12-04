#include "NullNarrowingTracker.hpp"

namespace vm::compiler::types
{
    void NullNarrowingTracker::enterScope(Barrier barrier)
    {
        scopeStack.emplace_back();
        scopeStack.back().barrier = barrier;
    }

    void NullNarrowingTracker::exitScope()
    {
        if (!scopeStack.empty())
        {
            scopeStack.pop_back();
        }
    }

    void NullNarrowingTracker::narrowToNonNull(const std::string& varName)
    {
        if (!scopeStack.empty())
        {
            scopeStack.back().narrowedToNonNull.insert(resolve(varName));
        }
    }

    void NullNarrowingTracker::hideOuterFacts(std::unordered_set<std::string> names, bool all)
    {
        if (!scopeStack.empty())
        {
            scopeStack.back().hiddenOuterNames = std::move(names);
            scopeStack.back().hidesAllOuter = all;
        }
    }

    void NullNarrowingTracker::ensureScope()
    {
        if (scopeStack.empty())
        {
            scopeStack.emplace_back();
        }
    }

    bool NullNarrowingTracker::isNarrowedNonNull(const std::string& varName) const
    {
        const std::string key = resolve(varName);
        const bool isPath = key.find('.') != std::string::npos;
        // Search from innermost scope outward, up to a barrier that hides the key.
        for (auto it = scopeStack.rbegin(); it != scopeStack.rend(); ++it)
        {
            if (it->narrowedToNonNull.count(key) > 0)
            {
                return true;
            }
            if (it->barrier == Barrier::All || (it->barrier == Barrier::Paths && isPath))
            {
                return false;
            }
            if (it->hidesAllOuter || it->hiddenOuterNames.count(key) > 0)
            {
                return false;
            }
        }
        return false;
    }

    void NullNarrowingTracker::invalidate(const std::string& key)
    {
        const std::string resolved = resolve(key);
        const std::string below = resolved + ".";
        for (auto& scope : scopeStack)
        {
            for (auto it = scope.narrowedToNonNull.begin(); it != scope.narrowedToNonNull.end();)
            {
                if (*it == resolved || it->compare(0, below.size(), below) == 0)
                {
                    it = scope.narrowedToNonNull.erase(it);
                }
                else
                {
                    ++it;
                }
            }
        }
    }

    void NullNarrowingTracker::setKeyResolver(std::function<std::string(const std::string&)> resolver)
    {
        keyResolver = std::move(resolver);
    }

    std::string NullNarrowingTracker::resolve(const std::string& key) const
    {
        return keyResolver ? keyResolver(key) : key;
    }
}
