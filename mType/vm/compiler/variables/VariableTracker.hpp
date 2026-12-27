#pragma once
#include "../../../value/ValueType.hpp"
#include <string>
#include <vector>
#include <cstddef>

namespace vm::compiler::variables
{
    /**
     * Tracks local variables within function scopes
     * Manages variable slots and scope depth for proper variable resolution
     */
    class VariableTracker
    {
    public:
        struct LocalVariable {
            std::string name;
            size_t slot;
            int scopeDepth;
            value::ValueType type = value::ValueType::VOID;
            std::string className;  // For OBJECT types (interfaces/classes)
            bool isCaptured = false;  // True if captured by a lambda
            bool isNullable = false;  // True if type is nullable (T?)
            bool isMutated = false;   // MYT-215: assignment after initial declaration
            bool isFinal = false;     // MYT-247: declared with `final` modifier
            bool isInferred = false;  // MYT-609: declared by its first assignment, without a type
            size_t declaration = 0;   // MYT-749: tells it from another variable of that name; a capture has its variable's
            std::string openType;     // MYT-752: TypeInferenceEngine::openTypeOf of what it holds, when `type` is VOID
        };

        VariableTracker();
        ~VariableTracker() = default;

        // Variable resolution
        size_t resolveLocal(const std::string& name, size_t startSlot) const;
        // The innermost visible local of that name in the current function
        // frame (slot >= startSlot), or nullptr. resolveLocal's lookup.
        const LocalVariable* findVisibleLocal(const std::string& name, size_t startSlot) const;

        // Variable declaration
        void declareLocal(const std::string& name, value::ValueType type, const std::string& className = "", bool isNullable = false, bool isFinal = false);
        // MYT-749: a lambda's own slot for a variable of the enclosing body: the
        // same declaration, so what is known about it holds in the lambda.
        void declareCapture(const LocalVariable& captured);
        // The variable `name` means now, or nullptr.
        const LocalVariable* findLocalByName(const std::string& name) const;
        // MYT-631: gives back the slot of a compiler temporary as soon as it
        // is done with, so the next one reuses it. Only the most recently
        // declared local can go; returns whether it did.
        bool releaseLastLocal(const std::string& name);

        // The last declared local comes from an assignment without a type.
        void markLastLocalInferred();
        void setLastLocalOpenType(const std::string& openType);
        // Forgets the names of such locals of the current scope: a case of a
        // switch ends, and the next one that assigns the name declares its own.
        void hideInferredLocals();

        // MYT-247: check whether a local variable in the current function frame
        // (slot >= startSlot) was declared with the `final` modifier.
        bool isLocalFinal(const std::string& name, size_t startSlot) const;

        // Scope management
        void beginScope();
        void endScope();
        int getCurrentScopeDepth() const;

        // Slot management
        size_t getNextLocalSlot() const;
        void incrementLocalSlot();
        void decrementLocalSlot();
        void setNextLocalSlot(size_t slot);
        void resetLocalSlot();  // Reset to 0 (for lambda compilation)
        void setLocalSlot(size_t slot);  // Alias for setNextLocalSlot

        // Local variable access
        const std::vector<LocalVariable>& getLocals() const;
        void clearLocals();
        void removeLocalsFromSlot(size_t startSlot);

        // Check if variable exists in current scope
        bool existsInCurrentScope(const std::string& name) const;

        // Check if variable exists in any scope within current function (for parameter shadowing detection)
        bool existsInFunction(const std::string& name) const;

        // Get class name for a local variable by name
        std::string getLocalClassNameByName(const std::string& name) const;

        // Get nullable status for a local variable by name
        bool getLocalNullableByName(const std::string& name) const;

        // Mark a variable as captured by a lambda
        void markVariableAsCaptured(size_t slot);

        // MYT-215: mark a variable's slot as mutated (reassigned after declaration).
        void markVariableAsMutated(size_t slot);
        bool isLocalMutated(size_t slot) const;

    private:
        std::vector<LocalVariable> locals;
        size_t nextLocalSlot;
        int currentScopeDepth;
        size_t nextDeclaration = 0;
    };
}
