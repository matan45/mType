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
     * a compile error, as in Java. It compiled and produced null; only an
     * inferred local (`x = quiet();`, MYT-609) was checked.
     */
    class VoidValueCheck
    {
    public:
        // Throws a TypeException naming the void call when `value` is one.
        static void requireValue(CompilerContext& ctx, ast::ASTNode* value);

        static void requireArguments(CompilerContext& ctx,
                                     const std::vector<std::unique_ptr<ast::ASTNode>>& arguments);

    private:
        // The void call `value` evaluates to: itself, or a branch of a
        // conditional expression; null when it has a value.
        static ast::ASTNode* voidCallIn(CompilerContext& ctx, ast::ASTNode* value);
    };
}
