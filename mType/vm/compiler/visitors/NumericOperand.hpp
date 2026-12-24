#pragma once
#include <string>
#include "CompilerContext.hpp"
#include "../../../ast/ASTNode.hpp"

namespace vm::compiler::visitors
{
    /**
     * The operand of `-`, `+`, `~`, `++` or `--`: a number, or an Int or a
     * Float, whose number is taken out first. A box and any other type used to
     * compile and to fail when the operator ran.
     */
    class NumericOperand
    {
    public:
        // The box class of `operand` ("Int"), or "" for a primitive and for a
        // type that is not known here. Throws a TypeException when it is no
        // number, or may be null. `symbol` is the operator in the error.
        static std::string boxClass(CompilerContext& ctx, ast::ASTNode* operand, const std::string& symbol);
    };
}
