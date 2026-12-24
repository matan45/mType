#pragma once
#include <cstdint>
#include <optional>
#include "../../../value/ValueShim.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/ValueObject.hpp"
#include "../../../constants/StdlibContract.hpp"

namespace vm::runtime::utils
{
    /**
     * The ordering comparisons (<, >, <=, >=), shared by the interpreter
     * (ComparisonExecutor) and the JIT's comparison of two boxed values
     * (jit_compare_values, MYT-606), so both modes agree.
     *
     * Int/Float/Bool/String boxes are unboxed first; then two ints or two
     * floats compare. Mixed int/float operands are not compared here: mType
     * is statically typed, so the compiler widens the int side of a mixed
     * comparison (NumericWidening) and both sides arrive as floats.
     * Header-only so the interpreter handlers stay inlinable (MYT-319).
     */
    enum class NumericOrder { LT, GT, LE, GE };

    // Int/Float/Bool/String boxes -> their primitive; any other value as is.
    inline value::Value unboxPrimitive(const value::Value& val)
    {
        if (value::isAnyObject(val)) {
            const auto* obj = value::asObjectInstanceRaw(val);
            if (obj->getPrimitiveTag() != value::PrimitiveTypeTag::NONE) {
                return obj->getFieldValue(::constants::stdlib::box::VALUE);
            }
        }
        // Value-object boxes (when boxing classes are value classes)
        if (value::isValueObject(val)) {
            auto obj = value::asValueObject(val);
            if (obj->getPrimitiveTag() != value::PrimitiveTypeTag::NONE) {
                return obj->getFieldValue(::constants::stdlib::box::VALUE);
            }
        }
        return val;
    }

    template <typename T>
    inline bool applyNumericOrder(T left, T right, NumericOrder order)
    {
        switch (order) {
            case NumericOrder::LT: return left < right;
            case NumericOrder::GT: return left > right;
            case NumericOrder::LE: return left <= right;
            case NumericOrder::GE: return left >= right;
        }
        return false;
    }

    // The comparison's result; nullopt unless both sides are ints or both
    // are floats.
    inline std::optional<bool> orderNumeric(const value::Value& left, const value::Value& right,
                                            NumericOrder order)
    {
        const value::Value l = unboxPrimitive(left);
        const value::Value r = unboxPrimitive(right);
        if (value::isInt(l) && value::isInt(r)) {
            return applyNumericOrder<int64_t>(value::asInt(l), value::asInt(r), order);
        }
        if (value::isFloat(l) && value::isFloat(r)) {
            return applyNumericOrder<double>(value::asFloat(l), value::asFloat(r), order);
        }
        return std::nullopt;
    }
}
