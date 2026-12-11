#pragma once
#include <string>
#include "../../../value/ValueType.hpp"

namespace vm::runtime::utils
{
    /**
     * MYT-609: the number part of a generic (untyped) ADD, SUB, MUL, DIV or
     * MOD, shared by the interpreter (ArithmeticExecutor::performBinaryOp) and
     * the JIT (jit_generic_*), so both tiers compute and fail alike: Int,
     * Float, Bool and String boxes are unwrapped, ints wrap on overflow, MOD
     * is int-only, and division by zero fails with the same message.
     *
     * mType is statically typed like Java and C#: the compiler widens an int
     * that meets a float (INT_TO_FLOAT), so the two never meet here unless a
     * value was untyped (an inference gap). That is an error, never a
     * promotion at run time.
     */
    class GenericArithmetic
    {
    public:
        enum class Op
        {
            Add,
            Sub,
            Mul,
            Div,
            Mod
        };

        enum class Outcome
        {
            Done,        // `result` holds the number
            NotNumbers,  // an operand is no number: string concatenation, or an invalid operation
            Error        // `error` holds the message
        };

        static Outcome apply(Op op, const value::Value& left, const value::Value& right,
                             value::Value& result, std::string& error);

        // A box (Int, Float, Bool, String wrapper) as the primitive it holds;
        // any other value as it is. False, with `error` set, when the box's
        // payload does not match its tag.
        static bool unbox(const value::Value& operand, value::Value& out, std::string& error,
                          const char* side);

        static const char* opName(Op op);

        // The error of an int meeting a float in `op`.
        static std::string mixedOperandsMessage(Op op);

        enum class UnaryOp
        {
            Neg,
            Inc,
            Dec
        };

        // MYT-611: NEG, INC or DEC of an int (wrapping) or a float, as the
        // interpreter's handlers compute it; boxes are not unwrapped. False
        // when the operand is neither, which is unaryErrorMessage's error.
        static bool applyUnary(UnaryOp op, const value::Value& operand, value::Value& result);

        static const char* unaryErrorMessage(UnaryOp op);
    };
}
