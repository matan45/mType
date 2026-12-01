#pragma once
#include <string>
#include "CompilerContext.hpp"
#include "../../../ast/ASTNode.hpp"
#include "../../../value/ValueType.hpp"
#include "../../../token/TokenType.hpp"

namespace vm::compiler::visitors
{
    /**
     * MYT-606: int -> float widening at the bytecode level.
     *
     * The compiler accepts an `int` wherever a `float` is expected, but the
     * value used to stay INT-tagged at run time (`float f = 2;` held an int),
     * so later float arithmetic and comparisons misbehaved. Every place that
     * stores into a float slot, or compares an int with a float, calls this
     * right after the value is compiled (it is on top of the stack).
     *
     * An int literal is rewritten in place to PUSH_FLOAT; anything else gets
     * INT_TO_FLOAT, which leaves a value that is not an INT unchanged.
     */
    class NumericWidening
    {
    public:
        // Widens when `targetType` is FLOAT and the value's static type is
        // INT, or unknown (VOID): INT_TO_FLOAT tolerates any value, so a
        // float slot always ends up holding a FLOAT.
        static void widenTo(CompilerContext& ctx, value::ValueType targetType, ast::ASTNode* value);

        // Same, for a declared type name ("float", "float?").
        static void widenTo(CompilerContext& ctx, const std::string& targetTypeName, ast::ASTNode* value);

        // Unconditionally converts the value just compiled from `value`.
        static void emitIntToFloat(CompilerContext& ctx, ast::ASTNode* value);

        // Binary operators whose int operand is widened when the other one is
        // a float: comparisons, and + - * / (which the interpreter already
        // computed in floating point). The operation then sees two floats in
        // the interpreter and the JIT alike.
        static bool widensMixedOperands(token::TokenType op);

        // One static type is int and the other float.
        static bool isMixedIntFloat(value::ValueType left, value::ValueType right);

    private:
        // The int literal's PUSH_INT is the last instruction: make it a
        // PUSH_FLOAT. False when `value` is not a lone int literal.
        static bool tryRewriteIntLiteral(CompilerContext& ctx, ast::ASTNode* value);
    };
}
