#pragma once
#include <string>
#include "CompilerContext.hpp"
#include "../../../ast/ASTNode.hpp"
#include "../../../token/TokenType.hpp"
#include "../../../value/ValueType.hpp"

namespace vm::compiler::visitors
{
    /**
     * MYT-752: a value whose type is a type parameter that nothing binds, the
     * `B` of `service.convert(one, x -> x)`, where a primitive is needed. It is
     * an int, an Int or no number at all: that shows only when the program runs.
     * An Int was taken for an int then, and its address read as the number.
     *
     * CHECK_TYPE makes such a value the primitive, or throws the
     * ClassCastException of a cast. It is emitted for this kind of unknown type
     * only (TypeInferenceEngine::openTypeOf).
     */
    class OpenValueCheck
    {
    public:
        // Whether `value` has such a type, or an unknown one that came of it,
        // and can be a box.
        static bool isOpen(const CompilerContext& ctx, ast::ASTNode* value);

        // Converts `value`, just compiled, to the primitive `target` when its
        // type is open. Nothing for any other value or target. With
        // `takesNull` (an operand of `==`, what a switch compares) null stays null.
        static void convertTo(CompilerContext& ctx, value::ValueType target, ast::ASTNode* value,
                              bool takesNull = false);

        // The same for the value of type `openType` (of openTypeOf) that is on
        // the stack. Returns whether it was converted.
        static bool convert(CompilerContext& ctx, value::ValueType target, const std::string& openType,
                            ast::ASTNode* place, bool takesNull = false);

        // The type an operand is compiled as beside `other`: `type`, or for an
        // open one the primitive that `other` is or is a box of. Not for `+`,
        // which may join texts.
        static value::ValueType besideOperand(const CompilerContext& ctx, ast::ASTNode* operand, value::ValueType type,
                                              value::ValueType other, const std::string& otherClassName,
                                              token::TokenType op);

        // Converts the value on the stack, whatever its type.
        static void emit(CompilerContext& ctx, value::ValueType target, bool takesNull, ast::ASTNode* place);
    };
}
