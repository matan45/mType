#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include "../../../value/PrimitiveTypeTag.hpp"
#include "../../../value/ValueType.hpp"

namespace environment
{
    class Environment;
}

namespace vm::runtime::utils
{
    /**
     * @brief MYT-550: the conversions a value goes through when it is passed
     * to a parameter at run time
     *
     * A compiled call converts its arguments at compile time, from their
     * static types: an `int` widens to a `float` parameter, an `int` boxes to
     * an `Int` parameter, an `Int` unboxes to an `int` one. A call whose
     * arguments only arrive at run time (a reflective Method.invoke, whose
     * arguments sit in an Object[]) applies the same rules here, built on
     * the same rule functions (TypeConversionUtils::canImplicitlyConvert,
     * BoxingUtils::autoBoxPrimitive, classNameToPrimitiveTag), so the two
     * paths cannot drift apart.
     *
     * Boxes are recognized in both shapes: the ValueObject the compiler
     * creates (VALUE_OBJECT) and a heap ObjectInstance of the box class.
     */
    class CallBoundary
    {
    public:
        enum class Kind : uint8_t
        {
            Primitive,  // int, float, bool, string: a raw value of the type
            Box,        // Int, Float, Bool, String
            Any,        // Object: every value
            Lambda,     // the lambda type
            Reference   // any other class, interface or array type
        };

        struct Slot
        {
            Kind kind = Kind::Reference;
            value::PrimitiveTypeTag tag = value::PrimitiveTypeTag::NONE;  // Primitive and Box
        };

        /// The slot of a parameter by its erased type name ("int", "Int",
        /// "Object", "lambda", "Label", "Label[]").
        static Slot classify(const std::string& erasedTypeName);

        /// The tag of a raw primitive (INT, FLOAT, BOOL, any string); NONE otherwise.
        static value::PrimitiveTypeTag rawTag(const value::Value& v) noexcept;

        /// Whether `v` is a box (Int, Float, Bool or String) of `tag`.
        static bool isBoxOf(const value::Value& v, value::PrimitiveTypeTag tag);

        /// `v` as a raw value of `tag`: itself, a box's value, or an int
        /// widened to a float; nullopt when it is none of those.
        static std::optional<value::Value> toPrimitive(const value::Value& v, value::PrimitiveTypeTag tag);

        /// `v` as a box of `tag`: a raw value of `tag` boxed, or a box of
        /// `tag` as it is; nullopt otherwise (no widening into a box: an
        /// `int` is not a `Float`).
        static std::optional<value::Value> toBox(const value::Value& v, value::PrimitiveTypeTag tag,
                                                 const std::shared_ptr<environment::Environment>& env);
    };
}
