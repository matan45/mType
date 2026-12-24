#pragma once
#include <functional>
#include <string>
#include <vector>
#include "CompilerContext.hpp"
#include "../../../ast/ASTNode.hpp"

namespace vm::compiler::visitors
{
    /**
     * MYT-744: `T x = c ? a : b` stores a or b in x, so each of them is
     * checked against T, at its own place: `Shape s = c ? dog : car` compiles
     * whatever else the two have in common, and `Cat k = c ? dog : cat` is an
     * error at `dog`. Used by everything that checks a value against a
     * declared type; the value left on the stack has the type the branches
     * have in common (ConditionalType).
     */
    class ConditionalBranches
    {
    public:
        using Check = std::function<void(ast::ASTNode* value, const ast::SourceLocation& location)>;

        // Calls `check` for `value` at `location` or, when it is a conditional
        // expression, for every branch at any depth, under what its condition
        // says about null.
        static void forEach(CompilerContext& ctx, ast::ASTNode* value, const ast::SourceLocation& location,
                            const Check& check);

    private:
        static void visitBranch(CompilerContext& ctx, ast::ASTNode* branch, const std::vector<std::string>& nonNull,
                                const Check& check);
    };
}
