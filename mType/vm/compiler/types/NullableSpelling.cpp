#include "NullableSpelling.hpp"
#include <cstddef>
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

namespace vm::compiler::types
{
    namespace
    {
        // The box class of a primitive type name; "" for any other type.
        std::string boxName(const std::string& typeName)
        {
            if (typeName == "int") return "Int";
            if (typeName == "float") return "Float";
            if (typeName == "bool") return "Bool";
            if (typeName == "string") return "String";
            return "";
        }

        // None for an array, whose `<` belongs to its elements.
        std::vector<std::string> typeArgumentsOf(const std::string& type)
        {
            const std::string plain = ::types::TypeConversionUtils::stripNullable(type);
            return ::types::TypeConversionUtils::hasArraySuffix(plain)
                ? std::vector<std::string>{} : ::types::TypeSubstitutionService().extractTypeArguments(plain);
        }

        std::string withTypeArguments(const std::string& type, const std::vector<std::string>& typeArguments)
        {
            std::string written;
            for (const std::string& argument : typeArguments)
            {
                written += (written.empty() ? "" : ",") + argument;
            }
            return ::types::TypeConversionUtils::extractBaseTypeName(type) + "<" + written + ">" +
                (::types::TypeConversionUtils::isNullableType(type) ? "?" : "");
        }

        std::string nullable(const std::string& type)
        {
            const bool isFixed = !boxName(type).empty() || ::types::TypeConversionUtils::isNullableType(type);
            return isFixed ? type : type + "?";
        }

        // `P<A?,Box<B?>>` for `P<A,Box<B>>`.
        std::string nullableInside(const std::string& type)
        {
            auto typeArguments = typeArgumentsOf(type);
            for (std::string& argument : typeArguments)
            {
                argument = nullableInside(argument);
            }
            return typeArguments.empty() ? nullable(type) : withTypeArguments(type, typeArguments);
        }
    }

    bool NullableSpelling::isPrimitive(const std::string& typeName)
    {
        return !boxName(typeName).empty();
    }

    std::string NullableSpelling::of(const std::string& typeName)
    {
        const std::string box = boxName(typeName);
        return box.empty() ? "'" + typeName + "?'" : "the box type '" + box + "?'";
    }

    std::string NullableSpelling::ofArray(const std::string& elementTypeName)
    {
        const std::string box = boxName(elementTypeName);
        return "'" + (box.empty() ? elementTypeName : box) + "?[]'";
    }

    bool NullableSpelling::addsNullElements(std::string target, std::string source)
    {
        using ::types::TypeConversionUtils;
        while (TypeConversionUtils::hasArraySuffix(target) && TypeConversionUtils::hasArraySuffix(source))
        {
            target = TypeConversionUtils::peelArrayDimension(target);
            source = TypeConversionUtils::peelArrayDimension(source);
            if (TypeConversionUtils::isNullableType(source) && !TypeConversionUtils::isNullableType(target))
            {
                return true;
            }
        }
        return false;
    }

    std::vector<std::vector<std::string>> NullableSpelling::takingNull(const std::vector<std::string>& typeArguments)
    {
        using ::types::TypeConversionUtils;
        std::vector<std::vector<std::string>> all;
        std::vector<std::string> everywhere;
        for (size_t i = 0; i < typeArguments.size(); ++i)
        {
            auto changed = typeArguments;
            for (const auto& inside : takingNull(typeArgumentsOf(typeArguments[i])))
            {
                changed[i] = withTypeArguments(typeArguments[i], inside);
                all.push_back(changed);
            }
            if (TypeConversionUtils::hasArraySuffix(TypeConversionUtils::stripNullable(typeArguments[i])))
            {
                const std::string element = TypeConversionUtils::arrayElementTypeName(typeArguments[i]);
                changed[i] = nullable(element) + typeArguments[i].substr(element.size());
                all.push_back(changed);
            }
            changed[i] = nullable(typeArguments[i]);
            all.push_back(changed);
            everywhere.push_back(nullableInside(typeArguments[i]));
        }
        if (!everywhere.empty())
        {
            all.push_back(everywhere);
        }
        return all;
    }
}
