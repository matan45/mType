#pragma once
#include <span>
#include <string>
#include "../../../value/ValueType.hpp"

namespace runtimeTypes::klass
{
    class ClassDefinition;
}

namespace vm::runtime::utils
{
    /**
     * MYT-611: string concatenation by a generic `+`, shared by the
     * interpreter (ArithmeticExecutor::performBinaryOp, STRING_BUILD) and the
     * JIT (jit_generic_add, jit_string_build), so both tiers decide and format
     * alike.
     *
     * The JIT used to concatenate only when an operand unboxed to a string and
     * printed an object as its field 0: `"p=" + point` gave "p=1" compiled and
     * "p=<object>" interpreted, and `point + point` or `"a=" + array` failed
     * with "Invalid binary operation" once compiled.
     *
     * MYT-612: an object whose class declares toString() (itself or an
     * ancestor; not the built-in Object one, and not the Int / Float / Bool /
     * String boxes, formatted natively) is formatted by calling it, as Java
     * and C# do. It was formatted from its fields. The call goes through a
     * ToStringInvoker (the VM); without one, the fields are used.
     */
    class ValueConcat
    {
    public:
        // Runs a script toString() on an object, value object or stack object.
        class ToStringInvoker
        {
        public:
            virtual ~ToStringInvoker() = default;
            virtual value::Value callToString(const value::Value& receiver) const = 0;
        };

        // True when a generic ADD of these operands, which the number rule
        // (GenericArithmetic) declined, is a concatenation: an operand is a
        // string, a heap object, a value object or an array.
        static bool concatenates(const value::Value& left, const value::Value& right);

        // The text one operand contributes.
        static std::string toString(const value::Value& val, const ToStringInvoker* invoker = nullptr);

        // The value of a chain of `+` with a string in it: the texts of its
        // operands, one after the other.
        static value::Value join(std::span<const value::Value> operands, const ToStringInvoker* invoker = nullptr);

        // Whether objects of this class are formatted by their toString().
        static bool declaresToString(const runtimeTypes::klass::ClassDefinition* classDef);
    };
}
