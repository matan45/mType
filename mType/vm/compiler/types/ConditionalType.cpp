#include "ConditionalType.hpp"
#include <algorithm>
#include <unordered_map>
#include "../../../environment/Environment.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::types
{
    using ::types::TypeConversionUtils;

    namespace
    {
        constexpr value::ValueType PRIMITIVES[] = {value::ValueType::INT, value::ValueType::FLOAT,
                                                   value::ValueType::BOOL, value::ValueType::STRING};

        // INT for "int" and "Int"; VOID for any other type.
        value::ValueType primitiveOf(const std::string& type)
        {
            for (const value::ValueType primitive : PRIMITIVES)
            {
                if (TypeConversionUtils::getTypeDisplayName(primitive) == type ||
                    TypeConversionUtils::isBoxClassFor(primitive, type))
                {
                    return primitive;
                }
            }
            return value::ValueType::VOID;
        }

        bool isNumeric(value::ValueType type)
        {
            return type == value::ValueType::INT || type == value::ValueType::FLOAT;
        }

        // One of them is a primitive; "" when they have no type in common.
        std::string besidePrimitive(const ConditionalType::Branch& left, const ConditionalType::Branch& right)
        {
            const value::ValueType leftPrimitive = primitiveOf(left.type);
            const value::ValueType rightPrimitive = primitiveOf(right.type);
            const bool mayBeNull = left.mayBeNull || right.mayBeNull;
            if (leftPrimitive != value::ValueType::VOID && leftPrimitive == rightPrimitive)
            {
                return mayBeNull ? TypeConversionUtils::boxClassOf(leftPrimitive)
                                 : TypeConversionUtils::getTypeDisplayName(leftPrimitive);
            }
            return isNumeric(leftPrimitive) && isNumeric(rightPrimitive) && !mayBeNull ? "float" : "";
        }
    }

    ConditionalType::ConditionalType(const environment::Environment& environment, const TypeValidator& validator)
        : environment(environment)
        , validator(validator)
        , projector(environment)
    {
    }

    bool ConditionalType::isPrimitive(const std::string& type)
    {
        return std::any_of(std::begin(PRIMITIVES), std::end(PRIMITIVES), [&type](value::ValueType primitive) {
            return TypeConversionUtils::getTypeDisplayName(primitive) == type;
        });
    }

    ConditionalType::Result ConditionalType::of(const Branch& left, const Branch& right) const
    {
        const Branch a{TypeConversionUtils::stripNullable(left.type), left.mayBeNull};
        const Branch b{TypeConversionUtils::stripNullable(right.type), right.mayBeNull};
        const bool mayBeNull = a.mayBeNull || b.mayBeNull;
        if (!isKnownType(a.type) || !isKnownType(b.type))
        {
            return {Kind::Unknown, "", mayBeNull};
        }
        const std::string type = typeOf(a, b);
        if (type.empty())
        {
            // Null beside a primitive, and its box class is not imported: each
            // of them is still checked against what the value is used for.
            const bool hasNull = a.type == "null" || b.type == "null";
            return {hasNull ? Kind::Unknown : Kind::None, "", mayBeNull};
        }
        return {Kind::Known, type, mayBeNull && !isPrimitive(type)};
    }

    std::string ConditionalType::typeOf(const Branch& left, const Branch& right) const
    {
        if (left.type == right.type)
        {
            return left.type;
        }
        if (left.type == "null" || right.type == "null")
        {
            return besideNull(left.type == "null" ? right.type : left.type);
        }
        if (isPrimitive(left.type) || isPrimitive(right.type))
        {
            return besidePrimitive(left, right);
        }
        return commonSupertype(left.type, right.type);
    }

    std::string ConditionalType::besideNull(const std::string& other) const
    {
        if (!isPrimitive(other))
        {
            return other;
        }
        const std::string box = TypeConversionUtils::boxClassOf(primitiveOf(other));
        return environment.findClass(box) ? box : "";
    }

    bool ConditionalType::isKnownType(const std::string& type) const
    {
        std::string base = type;
        while (TypeConversionUtils::hasArraySuffix(base))
        {
            base = TypeConversionUtils::stripNullable(TypeConversionUtils::peelArrayDimension(base));
        }
        base = TypeConversionUtils::extractBaseTypeName(base);
        return type == "null" || isPrimitive(base) || base == "Object" || environment.findClass(base) ||
            environment.findInterface(base) || validator.isTypeParameterInScope(base) ||
            ::types::BuiltinPromise::isNamedBy(base, &environment);
    }

    std::string ConditionalType::commonSupertype(const std::string& left, const std::string& right) const
    {
        if (fits(left, right))
        {
            return left;
        }
        if (fits(right, left))
        {
            return right;
        }
        std::vector<std::string> common = supertypesOf(left);
        std::erase_if(common, [&](const std::string& type) { return !fits(type, right); });
        std::vector<std::string> interfaces;
        for (const std::string& type : common)
        {
            if (environment.findClass(TypeConversionUtils::extractBaseTypeName(type)))
            {
                return type;  // the nearest one: a class has one parent
            }
            const bool isNearest = std::none_of(common.begin(), common.end(), [&](const std::string& other) {
                return other != type && fits(type, other);
            });
            if (isNearest)
            {
                interfaces.push_back(type);
            }
        }
        return interfaces.size() == 1 ? interfaces.front() : "Object";
    }

    std::vector<std::string> ConditionalType::supertypesOf(const std::string& type) const
    {
        std::vector<std::string> found;
        std::vector<std::string> level{type};
        while (!level.empty())
        {
            std::vector<std::string> above;
            for (const std::string& current : level)
            {
                for (const std::string& declared : directSupertypes(current))
                {
                    const std::string supertype = TypeConversionUtils::stripNullable(declared);
                    if (supertype != "Object" && std::find(found.begin(), found.end(), supertype) == found.end())
                    {
                        found.push_back(supertype);
                        above.push_back(supertype);
                    }
                }
            }
            level = std::move(above);
        }
        return found;
    }

    std::vector<std::string> ConditionalType::directSupertypes(const std::string& type) const
    {
        if (TypeConversionUtils::hasArraySuffix(type))
        {
            return {};
        }
        const std::string base = TypeConversionUtils::extractBaseTypeName(type);
        if (!environment.findClass(base) && !environment.findInterface(base))
        {
            return validator.boundsOfTypeParameter(type);
        }
        const auto bindings = projector.bindParameters(
            base, ::types::TypeSubstitutionService().extractTypeArguments(type));
        return projector.substitutedSupertypes(
            base, bindings.value_or(std::unordered_map<std::string, std::string>{}));
    }

    bool ConditionalType::fits(const std::string& target, const std::string& source) const
    {
        return validator.classifyObjectAssignment(target, source) == TypeValidator::ObjectAssignability::Ok;
    }
}
