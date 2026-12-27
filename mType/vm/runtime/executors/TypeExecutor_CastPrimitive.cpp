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

        // The box class of a raw int, float, bool or string: what it is in a T.
        const char* boxClassOfRaw(const value::Value& val)
        {
            if (value::isInt(val)) return "Int";
            if (value::isFloat(val)) return "Float";
            if (value::isBool(val)) return "Bool";
            return value::isAnyString(val) ? "String" : nullptr;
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
        if (utils::isNullValue(val))
        {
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
        throwCastError("Cannot cast " + className + " to " + targetTypeName);
    }

    // `int i = service.convert(one, x -> x)` has an `R` that is not known here:
    // the value is an int, an Int, or no number. The conversions of a cast
    // ("12" is 12) are not meant.
    value::Value TypeExecutor::toPrimitive(const value::Value& val, const std::string& typeName)
    {
        const bool takesNull = typeName.back() == '?';
        const std::string target = takesNull ? typeName.substr(0, typeName.size() - 1) : typeName;
        if (holdsTarget(val, target) || (takesNull && utils::isNullValue(val)))
        {
            return val;
        }
        if (target == "float" && value::isInt(val))
        {
            return static_cast<double>(value::asInt(val));
        }
        if (const char* raw = boxClassOfRaw(val))
        {
            throwCastError("Cannot cast " + std::string(raw) + " to " + target);
        }
        return castValueToTypeName(val, target);
    }
}
