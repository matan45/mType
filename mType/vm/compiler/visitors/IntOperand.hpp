#pragma once
#include "CompilerContext.hpp"
#include "../../../ast/ASTNode.hpp"

namespace vm::compiler::visitors
{
    /**
     * MYT-738: an array index or an array size. It is an int, or an Int, which
     * is unboxed here. Nothing checked it: the bits of any other value were
     * taken as the number (`a["1"]` read index 2714583780056, `a[null]` read
     * element 0, `new int[boxed]` failed to allocate).
     */
    class IntOperand
    {
    public:
        // Compiles `operand`; an int is then on top of the stack. `role` starts
        // the error message ("Array index").
        static void compile(CompilerContext& ctx, ast::ASTNode* operand, const char* role);
    };
}
