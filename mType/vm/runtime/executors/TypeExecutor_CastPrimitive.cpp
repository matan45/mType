#include "TypeExecutor.hpp"
#include <optional>
#include <string>
#include "../utils/NullCheckUtils.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/ValueObject.hpp"
#include "../../../value/ValueShim.hpp"
#include "../../../constants/StdlibContract.hpp"

// MYT-611: casts whose target is a primitive (`int`, `float`, `bool`,
// `string`) when the value is an object. The box classes (`Int`, ...) as
// targets keep the box and stay in TypeExecutor_Cast.cpp.
namespace vm::runtime
{
    namespace stdlib = ::constants::stdlib;

    namespace
    {
        // The box class of a primitive target name; nullptr for any other name.
        const char* boxClassOf(const std::string& targetTypeName)
        {
            if (targetTypeName == "int") return "Int";
            if (targetTypeName == "float") return "Float";
            if (targetTypeName == "bool") return "Bool";
            if (targetTypeName == "string") return "String";
            return nullptr;
        }

        bool holdsTarget(const value::Value& payload, const std::string& targetTypeName)
        {
            if (targetTypeName == "int") return value::isInt(payload);
            if (targetTypeName == "float") return value::isFloat(payload);
            if (targetTypeName == "bool") return value::isBool(payload);
            return value::isAnyString(payload);
        }
    }

    // `(int) o` where `o` holds an Int box returned the box itself: the cast's
    // static type is int, so its pointer bits were then read as the int (an
    // array index of 2117994353656). One routine served `int` and `Int`.
    std::optional<value::Value> TypeExecutor::unboxForPrimitiveCast(const value::Value& val,
                                                                    const std::string& targetTypeName)
    {
        const char* boxClass = boxClassOf(targetTypeName);
        if (!boxClass)
        {
            return std::nullopt;
        }
        const bool toString = targetTypeName == "string";
        if (utils::isNullValue(val))
        {
            if (toString)
            {
                return std::nullopt;  // "null", as before
            }
            throwCastError("Cannot cast null to " + targetTypeName);
        }

        std::string className;
        value::Value payload;
        if (value::isValueObject(val))
        {
            auto obj = value::asValueObject(val);
            className = obj->getClassName();
            if (className == boxClass && obj->hasField(stdlib::box::VALUE))
            {
                payload = obj->getFieldValue(stdlib::box::VALUE);
            }
        }
        else if (value::isAnyObject(val))
        {
            // MYT-208: a stack-promoted box unwraps like a heap one.
            auto* obj = value::asObjectInstanceRaw(val);
            className = obj->getClassDefinitionRaw()->getName();
            if (className == boxClass && obj->getField(stdlib::box::VALUE))
            {
                payload = obj->getFieldValue(stdlib::box::VALUE);
            }
        }
        else
        {
            return std::nullopt;  // a primitive: the numeric and string conversions
        }

        if (className == boxClass && holdsTarget(payload, targetTypeName))
        {
            return payload;
        }
        if (toString)
        {
            return std::nullopt;  // any other object: its text, as before
        }
        throwCastError("Cannot cast " + className + " to " + targetTypeName);
    }
}
