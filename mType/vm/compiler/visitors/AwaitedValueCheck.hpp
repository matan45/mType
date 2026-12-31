#pragma once
#include "../../../ast/ASTNode.hpp"

namespace vm::compiler::visitors
{
    struct CompilerContext;

    /**
     * MYT-699: `await` takes a promise. A number, a text or another object
     * compiled, and was an error that no `catch` takes when the line ran. An
     * `Object` may be a promise: that is asked at run time, as is a value
     * whose type is not known here.
     */
    class AwaitedValueCheck
    {
    public:
        // Throws a TypeException when `awaited`, or a branch of a conditional
        // expression in its place, is known to be no promise.
        static void require(CompilerContext& ctx, ast::ASTNode* awaited);

    private:
        static void requirePromise(CompilerContext& ctx, ast::ASTNode* value, const ast::SourceLocation& location);
    };
}
