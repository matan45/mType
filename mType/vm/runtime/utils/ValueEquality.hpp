#pragma once
#include "NullCheckUtils.hpp"
#include "../../../value/ValueObject.hpp"
#include "../../../value/ValueShim.hpp"

namespace vm::runtime::utils
{
    /**
     * MYT-611: `==` and `!=` on two values, shared by the interpreter
     * (ComparisonExecutor::handleEq / handleNe) and the JIT (jit_values_equal,
     * jit_values_not_equal), so both tiers answer alike. Header-inline: the
     * interpreter's handlers are on its dispatch hot path.
     *
     * Two nulls are equal and null equals nothing else; two value objects
     * compare with equals(); strings by content; everything else is
     * Value::operator== (primitives by value, objects by identity, values of
     * different kinds unequal, boxes not unwrapped). `==` additionally equates
     * a bool with the int 0 or 1; `!=` does not, so it is not the negation of
     * `==` for that pair.
     *
     * The JIT's own copy returned false for any two non-primitive values, so
     * `a == a` on an object was false once compiled.
     */
    inline bool valuesEqual(const value::Value& left, const value::Value& right)
    {
        const bool leftIsNull = isNullValue(left);
        const bool rightIsNull = isNullValue(right);
        if (leftIsNull || rightIsNull) {
            return leftIsNull && rightIsNull;
        }
        if (value::isValueObject(left) && value::isValueObject(right)) {
            return value::asValueObject(left)->equals(*value::asValueObject(right));
        }
        if (value::isString(left) && value::isInternedString(right)) {
            return value::asInternedString(right) == value::asString(left);
        }
        if (value::isInternedString(left) && value::isString(right)) {
            return value::asInternedString(left) == value::asString(right);
        }
        if (value::isBool(left) && value::isInt(right)) {
            return static_cast<int>(value::asBool(left)) == value::asInt(right);
        }
        if (value::isInt(left) && value::isBool(right)) {
            return value::asInt(left) == static_cast<int>(value::asBool(right));
        }
        return left == right;
    }

    inline bool valuesNotEqual(const value::Value& left, const value::Value& right)
    {
        const bool leftIsNull = isNullValue(left);
        const bool rightIsNull = isNullValue(right);
        if (leftIsNull || rightIsNull) {
            return !(leftIsNull && rightIsNull);
        }
        if (value::isValueObject(left) && value::isValueObject(right)) {
            return !value::asValueObject(left)->equals(*value::asValueObject(right));
        }
        if (value::isString(left) && value::isInternedString(right)) {
            return value::asInternedString(right) != value::asString(left);
        }
        if (value::isInternedString(left) && value::isString(right)) {
            return value::asInternedString(left) != value::asString(right);
        }
        return left != right;
    }
}
