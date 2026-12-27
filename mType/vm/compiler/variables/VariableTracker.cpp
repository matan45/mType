#include "VariableTracker.hpp"
#include <cstdint>
#include <algorithm>
#include  <iostream>
namespace vm::compiler::variables
{
    VariableTracker::VariableTracker()
        : nextLocalSlot(0), currentScopeDepth(0)
    {
    }

    size_t VariableTracker::resolveLocal(const std::string& name, size_t startSlot) const
    {
        const LocalVariable* local = findVisibleLocal(name, startSlot);
        return local ? local->slot - startSlot : SIZE_MAX;  // Relative slot within this frame
    }

    const VariableTracker::LocalVariable* VariableTracker::findVisibleLocal(const std::string& name,
                                                                           size_t startSlot) const
    {
        // Search locals from the current function frame
        for (size_t i = locals.size(); i > 0; --i) {
            const LocalVariable& local = locals[i - 1];
            // Only consider locals from the current function (slot >= startSlot)
            if (local.slot >= startSlot && local.name == name) {
                return &local;
            }
        }
        return nullptr;  // Not found
    }

    void VariableTracker::declareLocal(const std::string& name, value::ValueType type, const std::string& className, bool isNullable, bool isFinal)
    {
        LocalVariable local;
        local.name = name;
        local.slot = nextLocalSlot++;
        local.scopeDepth = currentScopeDepth;
        local.type = type;
        local.className = className;
        local.isNullable = isNullable;
        local.isFinal = isFinal;
        local.declaration = nextDeclaration++;
        locals.push_back(local);
    }

    void VariableTracker::declareCapture(const LocalVariable& captured)
    {
        declareLocal(captured.name, captured.type, captured.className, captured.isNullable, captured.isFinal);
        locals.back().declaration = captured.declaration;
        locals.back().openType = captured.openType;
    }

    const VariableTracker::LocalVariable* VariableTracker::findLocalByName(const std::string& name) const
    {
        const auto found = std::find_if(locals.rbegin(), locals.rend(),
                                        [&](const LocalVariable& local) { return local.name == name; });
        return found == locals.rend() ? nullptr : &*found;
    }

    bool VariableTracker::releaseLastLocal(const std::string& name)
    {
        if (locals.empty() || locals.back().name != name || locals.back().isCaptured ||
            locals.back().slot + 1 != nextLocalSlot)
        {
            return false;
        }
        locals.pop_back();
        nextLocalSlot--;
        return true;
    }

    void VariableTracker::markLastLocalInferred()
    {
        locals.back().isInferred = true;
    }

    void VariableTracker::setLastLocalOpenType(const std::string& openType)
    {
        locals.back().openType = openType;
    }

    void VariableTracker::hideInferredLocals()
    {
        for (LocalVariable& local : locals)
        {
            if (local.isInferred && local.scopeDepth == currentScopeDepth)
            {
                local.name.clear();
            }
        }
    }

    bool VariableTracker::isLocalFinal(const std::string& name, size_t startSlot) const
    {
        for (size_t i = locals.size(); i > 0; --i) {
            const LocalVariable& local = locals[i - 1];
            if (local.slot >= startSlot && local.name == name) {
                return local.isFinal;
            }
        }
        return false;
    }

    void VariableTracker::beginScope()
    {
        currentScopeDepth++;
    }

    void VariableTracker::endScope()
    {
        currentScopeDepth--;

        // Pop locals that went out of scope
        // Only decrement nextLocalSlot if the removed variable wasn't captured
        while (!locals.empty() && locals.back().scopeDepth > currentScopeDepth) {
            bool wasCaptured = locals.back().isCaptured;

            locals.pop_back();
            if (!wasCaptured) {
                nextLocalSlot--;
            }
        }
    }

    int VariableTracker::getCurrentScopeDepth() const
    {
        return currentScopeDepth;
    }

    size_t VariableTracker::getNextLocalSlot() const
    {
        return nextLocalSlot;
    }

    void VariableTracker::incrementLocalSlot()
    {
        nextLocalSlot++;
    }

    void VariableTracker::decrementLocalSlot()
    {
        nextLocalSlot--;
    }

    void VariableTracker::setNextLocalSlot(size_t slot)
    {
        nextLocalSlot = slot;
    }

    void VariableTracker::resetLocalSlot()
    {
        nextLocalSlot = 0;
    }

    void VariableTracker::setLocalSlot(size_t slot)
    {
        nextLocalSlot = slot;
    }

    const std::vector<VariableTracker::LocalVariable>& VariableTracker::getLocals() const
    {
        return locals;
    }

    void VariableTracker::clearLocals()
    {
        locals.clear();
    }

    void VariableTracker::removeLocalsFromSlot(size_t startSlot)
    {
        while (!locals.empty() && locals.back().slot >= startSlot) {
            locals.pop_back();
        }
    }

    bool VariableTracker::existsInCurrentScope(const std::string& name) const
    {
        for (auto it = locals.rbegin(); it != locals.rend(); ++it) {
            if (it->scopeDepth < currentScopeDepth) {
                break; // Different scope, no conflict
            }
            if (it->name == name) {
                return true;
            }
        }
        return false;
    }

    bool VariableTracker::existsInFunction(const std::string& name) const
    {
        // Check if variable exists anywhere in the current function
        // This is used for parameter shadowing detection
        for (auto it = locals.rbegin(); it != locals.rend(); ++it) {
            if (it->name == name) {
                return true;
            }
        }
        return false;
    }

    std::string VariableTracker::getLocalClassNameByName(const std::string& name) const
    {
        // Search for the most recent declaration of the variable
        for (auto it = locals.rbegin(); it != locals.rend(); ++it) {
            if (it->name == name) {
                return it->className;
            }
        }
        return "";  // Not found
    }

    bool VariableTracker::getLocalNullableByName(const std::string& name) const
    {
        for (auto it = locals.rbegin(); it != locals.rend(); ++it) {
            if (it->name == name) {
                return it->isNullable;
            }
        }
        return false;
    }

    void VariableTracker::markVariableAsCaptured(size_t slot)
    {
        // Find the variable with this slot and mark it as captured
        for (auto& local : locals) {
            if (local.slot == slot) {
                local.isCaptured = true;
                return;
            }
        }
    }

    void VariableTracker::markVariableAsMutated(size_t slot)
    {
        for (auto& local : locals) {
            if (local.slot == slot) {
                local.isMutated = true;
                return;
            }
        }
    }

    bool VariableTracker::isLocalMutated(size_t slot) const
    {
        for (const auto& local : locals) {
            if (local.slot == slot) {
                return local.isMutated;
            }
        }
        return false;
    }
}
