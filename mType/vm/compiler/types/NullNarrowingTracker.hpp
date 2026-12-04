#pragma once
#include <functional>
#include <string>
#include <vector>
#include <unordered_set>

namespace vm::compiler::types
{
    /**
     * Tracks variables that have been narrowed to non-null via null checks.
     * Used for smart casts: after `if (x != null)`, x is treated as non-nullable
     * within the then-branch.
     *
     * MYT-608: keys are NullFactKey spellings, so field paths (`this.f`,
     * `x.f.g`) narrow as well; assigning a key drops its facts (invalidate).
     */
    class NullNarrowingTracker
    {
    public:
        // MYT-608: which facts from enclosing scopes a scope still sees.
        // All: none (a function or method body). Paths: variables only (a
        // lambda body: a field may change before the lambda runs).
        enum class Barrier
        {
            None,
            Paths,
            All
        };

        NullNarrowingTracker() = default;
        ~NullNarrowingTracker() = default;

        // Scope management for narrowing
        void enterScope(Barrier barrier = Barrier::None);
        void exitScope();

        // Narrow a variable to non-null within the current scope
        void narrowToNonNull(const std::string& varName);

        // MYT-611: the current scope (a lambda body's barrier) hides the
        // facts enclosing scopes hold about these variables, or about every
        // variable: a lambda runs later, when a variable assigned in between
        // (analysis::LambdaCaptureStability) may be null again. Facts
        // established inside the lambda are unaffected.
        void hideOuterFacts(std::unordered_set<std::string> names, bool all);

        // Check if a variable has been narrowed to non-null
        bool isNarrowedNonNull(const std::string& varName) const;

        // MYT-608: `key` was assigned: its facts, and those of every path
        // below it (`key.f`), no longer hold in any scope.
        void invalidate(const std::string& key);

        // Ensure at least one scope exists on the stack (for guard-clause narrowing
        // at function-body level where no explicit scope has been pushed)
        void ensureScope();

        // MYT-608: spells every key one way before it is stored or looked up
        // (TypeInferenceEngine::canonicalNullKey: a bare field name from `this`).
        void setKeyResolver(std::function<std::string(const std::string&)> resolver);

        // MYT-612 (Kotlin's rule): a variable that a lambda or other callable
        // nested in the body being compiled assigns never narrows there
        // (analysis::ClosureAssignmentScan); `all`: the scan gave up. Returns
        // the previous set, for the caller to restore.
        struct ClosureAssigned
        {
            std::unordered_set<std::string> names;
            bool all = false;
        };
        ClosureAssigned setClosureAssigned(ClosureAssigned assigned);

        // MYT-612: likewise for a global that any callable of the program
        // assigns, in every body (a function can run between a check and a
        // use anywhere). `isGlobal` tells a global from a local of that name.
        void addProgramClosureAssigned(const ClosureAssigned& assigned);
        void setGlobalPredicate(std::function<bool(const std::string&)> isGlobal);

    private:
        std::string resolve(const std::string& key) const;
        bool isClosureAssigned(const std::string& key) const;

        struct NarrowingScope {
            std::unordered_set<std::string> narrowedToNonNull;
            Barrier barrier = Barrier::None;
            std::unordered_set<std::string> hiddenOuterNames;
            bool hidesAllOuter = false;
        };
        std::vector<NarrowingScope> scopeStack;
        std::function<std::string(const std::string&)> keyResolver;
        ClosureAssigned closureAssigned;
        ClosureAssigned programClosureAssigned;
        std::function<bool(const std::string&)> globalPredicate;
    };
}
