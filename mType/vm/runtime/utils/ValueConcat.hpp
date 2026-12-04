#pragma once
#include <string>
#include "../../../value/ValueType.hpp"

namespace vm::runtime::utils
{
    /**
     * MYT-611: string concatenation by a generic `+`, shared by the
     * interpreter (ArithmeticExecutor::performBinaryOp, STRING_BUILD) and the
     * JIT (jit_generic_add), so both tiers decide and format alike.
     *
     * The JIT used to concatenate only when an operand unboxed to a string and
     * printed an object as its field 0: `"p=" + point` gave "p=1" compiled and
     * "p=<object>" interpreted, and `point + point` or `"a=" + array` failed
     * with "Invalid binary operation" once compiled.
     *
     * An object is formatted from its fields, not through its toString()
     * method: that is the interpreter's long-standing behaviour.
     */
    class ValueConcat
    {
    public:
        // True when a generic ADD of these operands, which the number rule
        // (GenericArithmetic) declined, is a concatenation: an operand is a
        // string, a heap object, a value object or an array.
        static bool concatenates(const value::Value& left, const value::Value& right);

        // The text one operand contributes.
        static std::string toString(const value::Value& val);
    };
}
