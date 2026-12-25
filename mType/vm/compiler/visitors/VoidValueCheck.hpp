#pragma once
#include <memory>
#include <vector>
#include "../../../ast/NodeClassesDeclaration.hpp"

namespace ast
{
    class ASTNode;
}

namespace vm::compiler::visitors
{
    struct CompilerContext;

    /**
     * MYT-612: a call to a void function or method has no value. Using one
     * where a value is needed (a declared variable's initializer, an
     * assignment, an argument, including a native's, a return value, a field
     * or array element store, a branch of a conditional used as a value) is
     * a compile error, as in Java. It compiled and produced null.
     *
     * MYT-748: the call itself asks whether it is used as a statement, so no
     * place that needs a value can forget the check (operators, conditions,
     * `throw`, a loop's collection, a receiver, an interpolated string).
     */
    class VoidValueCheck
    {
    public:
        // Throws a TypeException naming the void call when `value` is one.
        static void requireValue(CompilerContext& ctx, ast::ASTNode* value);

        static void requireArguments(CompilerContext& ctx,
                                     const std::vector<std::unique_ptr<ast::ASTNode>>& arguments);

        // For the compilation of a call: throws when it is void and is not
        // the statement being compiled.
        static void requireStatement(CompilerContext& ctx, ast::ASTNode* call);

        // While alive, `node` counts as a statement if it is a void call: a
        // branch of a conditional statement, the body of a void lambda. Any
        // other node keeps the value it leaves.
        class StatementCall
        {
        public:
            StatementCall(CompilerContext& ctx, ast::ASTNode* node);
            ~StatementCall();
            StatementCall(const StatementCall&) = delete;
            StatementCall& operator=(const StatementCall&) = delete;

        private:
            CompilerContext& ctx;
            ast::ASTNode* enclosing;
        };

    private:
        // The void call `value` evaluates to: itself, or a branch of a
        // conditional expression; null when it has a value.
        static ast::ASTNode* voidCallIn(CompilerContext& ctx, ast::ASTNode* value);
    };
}
