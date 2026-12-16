#include "CallBoundary.hpp"
#include "BoxingUtils.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/ValueObject.hpp"
#include "../../../value/ValueShim.hpp"

namespace vm::runtime::utils
{
    namespace
    {
        using value::PrimitiveTypeTag;

        value::PrimitiveTypeTag primitiveTagOf(const std::string& name)
        {
            if (name == "int") return PrimitiveTypeTag::INT;
            if (name == "float") return PrimitiveTypeTag::FLOAT;
            if (name == "bool") return PrimitiveTypeTag::BOOL;
            if (name == "string") return PrimitiveTypeTag::STRING;
            return PrimitiveTypeTag::NONE;
        }

        value::ValueType valueTypeOf(PrimitiveTypeTag tag)
        {
            switch (tag)
            {
            case PrimitiveTypeTag::INT: return value::ValueType::INT;
            case PrimitiveTypeTag::FLOAT: return value::ValueType::FLOAT;
            case PrimitiveTypeTag::BOOL: return value::ValueType::BOOL;
            case PrimitiveTypeTag::STRING: return value::ValueType::STRING;
            case PrimitiveTypeTag::NONE: break;
            }
            return value::ValueType::VOID;
        }

        // The class and the wrapped value of a box object; false for anything else.
        bool boxParts(const value::Value& v, std::string& className, value::Value& wrapped)
        {
            if (value::isValueObject(v))
            {
                const auto& object = value::asValueObject(v);
                auto classDef = object ? object->getClassDefinition() : nullptr;
                if (!classDef) return false;
                className = classDef->getName();
                wrapped = object->getFieldByIndex(0);
                return true;
            }
            if (value::isObject(v) || value::isStackObject(v))
            {
                auto* instance = value::asObjectInstanceRaw(v);
                const auto* classDef = instance ? instance->getClassDefinitionRaw() : nullptr;
                if (!classDef) return false;
                className = classDef->getName();
                instance->ensureFieldVector();
                wrapped = instance->getFieldByIndex(0);
                return true;
            }
            return false;
        }

        // The raw value of `v`: itself when raw, a box's value; nullopt otherwise.
        std::optional<value::Value> unboxed(const value::Value& v)
        {
            if (CallBoundary::rawTag(v) != PrimitiveTypeTag::NONE) return v;
            std::string className;
            value::Value wrapped;
            if (!boxParts(v, className, wrapped)) return std::nullopt;
            const PrimitiveTypeTag tag = value::classNameToPrimitiveTag(className);
            if (tag == PrimitiveTypeTag::NONE || CallBoundary::rawTag(wrapped) != tag) return std::nullopt;
            return wrapped;
        }
    }

    CallBoundary::Slot CallBoundary::classify(const std::string& erasedTypeName)
    {
        if (const PrimitiveTypeTag tag = primitiveTagOf(erasedTypeName); tag != PrimitiveTypeTag::NONE)
        {
            return Slot{Kind::Primitive, tag};
        }
        if (const PrimitiveTypeTag tag = value::classNameToPrimitiveTag(erasedTypeName); tag != PrimitiveTypeTag::NONE)
        {
            return Slot{Kind::Box, tag};
        }
        if (erasedTypeName == "Object") return Slot{Kind::Any};
        if (erasedTypeName == "lambda") return Slot{Kind::Lambda};
        return Slot{Kind::Reference};
    }

    value::PrimitiveTypeTag CallBoundary::rawTag(const value::Value& v) noexcept
    {
        if (value::isInt(v)) return PrimitiveTypeTag::INT;
        if (value::isFloat(v)) return PrimitiveTypeTag::FLOAT;
        if (value::isBool(v)) return PrimitiveTypeTag::BOOL;
        if (value::isAnyString(v)) return PrimitiveTypeTag::STRING;
        return PrimitiveTypeTag::NONE;
    }

    bool CallBoundary::isBoxOf(const value::Value& v, value::PrimitiveTypeTag tag)
    {
        std::string className;
        value::Value wrapped;
        return boxParts(v, className, wrapped) && value::classNameToPrimitiveTag(className) == tag &&
               rawTag(wrapped) == tag;
    }

    std::optional<value::Value> CallBoundary::toPrimitive(const value::Value& v, value::PrimitiveTypeTag tag)
    {
        auto raw = unboxed(v);
        if (!raw) return std::nullopt;
        const PrimitiveTypeTag from = rawTag(*raw);
        if (from == tag) return raw;
        // The compiler's implicit argument conversion: int to float.
        if (from == PrimitiveTypeTag::INT && tag == PrimitiveTypeTag::FLOAT &&
            ::types::TypeConversionUtils::canImplicitlyConvert(valueTypeOf(from), valueTypeOf(tag)))
        {
            return value::Value(static_cast<double>(value::asInt(*raw)));
        }
        return std::nullopt;
    }

    std::optional<value::Value> CallBoundary::toBox(const value::Value& v, value::PrimitiveTypeTag tag,
                                                    const std::shared_ptr<environment::Environment>& env)
    {
        if (rawTag(v) == tag) return autoBoxPrimitive(v, env);
        if (isBoxOf(v, tag)) return v;
        return std::nullopt;
    }
}
