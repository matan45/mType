#pragma once
#include "CompilerContext.hpp"
#include "../../../ast/ASTNode.hpp"

namespace vm::compiler::visitors
{
    /**
     * What `a[i]` takes its element from. Only an array has elements; any
     * other value failed when it ran ("ARRAY_GET: Invalid array type").
     * `Object` and a type parameter may stand for an array: that is left to
     * the run time. An array that may be null is refused as the receiver of a
     * member is (MYT-749).
     */
    class ArrayOperand
    {
    public:
        // Compiles `operand`; the array is then on top of the stack.
        static void compile(CompilerContext& ctx, ast::ASTNode* operand);
    };
}
