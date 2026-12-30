#pragma once
#include "../../../ast/ASTNode.hpp"
#include "../../../environment/Environment.hpp"
#include <map>
#include <unordered_set>
#include <vector>
#include <string>

namespace vm::compiler::validation
{
    /**
     * Validates field initialization dependencies to detect circular references
     * Analyzes which classes are instantiated in field initializers to build a dependency graph
     */
    class FieldInitializationValidator
    {
    public:
        explicit FieldInitializationValidator(std::shared_ptr<environment::Environment> env);

        /**
         * Validate all classes for circular field initialization dependencies
         * Throws TypeException if circular dependency is detected
         */
        void validateFieldInitializations(ast::ASTNode* root);

    private:
        std::shared_ptr<environment::Environment> environment;

        // The classes a class creates in its field initializers, each with the
        // place of the `new`. Ordered: which cycle is reported must not depend
        // on hashing.
        using Dependencies = std::map<std::string, ast::SourceLocation>;
        using Graph = std::map<std::string, Dependencies>;

        Graph staticFieldDependencies;
        Graph instanceFieldDependencies;

        // Throws "Circular <kind> field initialization detected: ..." at the
        // `new` that starts the cycle.
        void requireNoCycle(const Graph& graph, const std::string& kind);

        // Analyze a single class's field initializers
        void analyzeClassFields(ast::nodes::classes::ClassNode* node);

        // Extract class dependencies from an expression (finds all 'new ClassName()' calls)
        void extractDependencies(ast::ASTNode* expr, Dependencies& dependencies);

        // Detect cycles in the dependency graph
        bool hasCycle(
            const Graph& graph,
            const std::string& startClass,
            std::vector<std::string>& cycle
        );

        // DFS helper for cycle detection
        bool hasCycleDFS(
            const Graph& graph,
            const std::string& currentClass,
            std::unordered_set<std::string>& visited,
            std::unordered_set<std::string>& recursionStack,
            std::vector<std::string>& path
        );
    };
}
