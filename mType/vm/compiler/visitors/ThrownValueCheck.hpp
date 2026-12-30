#pragma once
#include "../../../ast/ASTNode.hpp"

namespace vm::compiler::visitors
{
    struct CompilerContext;

    /**
     * MYT-754: `throw` takes an Exception, by the rule of an assignment to an
     * Exception variable. A text or another object compiled, and was an error
     * that no `catch` takes when the statement ran.
     */
    class ThrownValueCheck
    {
    public:
        // Throws a TypeException when `thrown`, or a branch of a conditional
        // expression in its place, is known to be no exception, or may be null.
        static void require(CompilerContext& ctx, ast::ASTNode* thrown);

    private:
        static void requireException(CompilerContext& ctx, ast::ASTNode* value, const ast::SourceLocation& location);
    };
}
