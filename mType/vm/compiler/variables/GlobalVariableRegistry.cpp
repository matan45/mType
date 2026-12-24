#include "GlobalVariableRegistry.hpp"

namespace vm::compiler::variables
{
    void GlobalVariableRegistry::registerGlobal(const std::string& name, value::ValueType type,
                                               const std::string& className, int scopeDepth,
                                               bool isNullable, bool isFinal)
    {
        globalVariables.insert(name);
        globalVariableTypes[name] = type;
        globalVariableClassNames[name] = className;
        globalVariableScopes[name] = scopeDepth;
        globalVariableNullable[name] = isNullable;
        if (isFinal) {
            finalGlobals.insert(name);
        } else {
            finalGlobals.erase(name);
        }
    }

    bool GlobalVariableRegistry::exists(const std::string& name) const
    {
        return globalVariables.find(name) != globalVariables.end();
    }

    value::ValueType GlobalVariableRegistry::getType(const std::string& name) const
    {
        auto it = globalVariableTypes.find(name);
        if (it != globalVariableTypes.end()) {
            return it->second;
        }
        return value::ValueType::VOID;
    }

    std::string GlobalVariableRegistry::getClassName(const std::string& name) const
    {
        auto it = globalVariableClassNames.find(name);
        if (it != globalVariableClassNames.end()) {
            return it->second;
        }
        return "";
    }

    int GlobalVariableRegistry::getScopeDepth(const std::string& name) const
    {
        auto it = globalVariableScopes.find(name);
        if (it != globalVariableScopes.end()) {
            return it->second;
        }
        return -1;
    }

    bool GlobalVariableRegistry::isInScope(const std::string& name, int currentScopeDepth) const
    {
        auto scopeIt = globalVariableScopes.find(name);
        if (scopeIt != globalVariableScopes.end()) {
            return scopeIt->second <= currentScopeDepth;
        }
        return false;
    }

    bool GlobalVariableRegistry::existsInCurrentScope(const std::string& name, int currentScopeDepth) const
    {
        auto scopeIt = globalVariableScopes.find(name);
        if (scopeIt != globalVariableScopes.end()) {
            return scopeIt->second == currentScopeDepth;  // Exact scope match for redefinition check
        }
        return false;
    }

    bool GlobalVariableRegistry::isNullable(const std::string& name) const
    {
        auto it = globalVariableNullable.find(name);
        if (it != globalVariableNullable.end()) {
            return it->second;
        }
        return false;
    }

    bool GlobalVariableRegistry::isFinal(const std::string& name) const
    {
        return finalGlobals.count(name) > 0;
    }

    void GlobalVariableRegistry::removeVariablesOutOfScope(int currentScopeDepth)
    {
        std::vector<std::string> toRemove;
        for (const auto& pair : globalVariableScopes) {
            // IMPORTANT: Never remove module-level globals (scope depth <= 3)
            // Main file globals are at scope 3, imported file globals are at scope 3
            // Only remove variables from deeper scopes (loops at 4+, anonymous blocks, etc.)
            if (pair.second > currentScopeDepth && pair.second > 3) {
                toRemove.push_back(pair.first);
            }
        }
        for (const auto& name : toRemove) {
            globalVariables.erase(name);
            globalVariableTypes.erase(name);
            globalVariableClassNames.erase(name);
            globalVariableScopes.erase(name);
            globalVariableNullable.erase(name);
            finalGlobals.erase(name);
        }
    }

    void GlobalVariableRegistry::clear()
    {
        globalVariables.clear();
        globalVariableTypes.clear();
        globalVariableClassNames.clear();
        globalVariableScopes.clear();
        globalVariableNullable.clear();
        finalGlobals.clear();
    }
}
