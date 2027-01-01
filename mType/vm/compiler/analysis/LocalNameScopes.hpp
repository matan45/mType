#pragma once

#include <string>
#include <unordered_set>
#include <vector>
#include "../../../ast/NodeClassesDeclaration.hpp"

namespace ast { class ASTNode; }

namespace vm::compiler::analysis
{
    /**
     * Which bare names are locals at a place of a method body: a parameter, or
     * a variable declared before it in a scope that is still open
     * (`float w = this.w; w = 1.0;` stores the local). Any other name of a
     * field means the field of `this`.
     *
     * For a walk over the body in source order: enter() before the children of
     * a node, leave() after them.
     */
    class LocalNameScopes
    {
    public:
        explicit LocalNameScopes(const std::vector<std::string>& parameters);

        void enter(ast::ASTNode* node);
        void leave(ast::ASTNode* node);
        bool isLocal(const std::string& name) const;

        // A typed declaration, or an untyped assignment the compiler marked as
        // declaring an inferred local.
        static bool declaresLocal(const ast::AssignmentNode& assignment);

    private:
        std::vector<std::unordered_set<std::string>> scopes;

        void declareOnEntry(ast::ASTNode* node);
    };
}
