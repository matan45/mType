#include "OverloadResolver.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../types/TypeConversionUtils.hpp"

// Array arguments. A variable keeps its array type; a literal is built as the
// type of the parameter it is passed to.
namespace vm::compiler::overload
{
    namespace
    {
        using ::types::TypeConversionUtils;

        std::string comparedArrayType(const value::ParameterType& array)
        {
            return TypeConversionUtils::eraseNullableArguments(TypeConversionUtils::canonicalTypeName(
                TypeConversionUtils::stripNullable(array.getArrayTypeName())));
        }

        // A type parameter of the calling code: `T` or `Item`, which names no
        // type that is known here.
        bool isOpenElement(const value::ParameterType& element, const environment::Environment& environment)
        {
            if (!element.isClass())
            {
                return false;
            }
            const std::string name = TypeConversionUtils::extractBaseTypeName(
                TypeConversionUtils::stripNullable(element.getClassName()));
            return !environment.findClass(name) && !environment.findInterface(name) &&
                   !::types::BuiltinPromise::isNamedBy(name, &environment);
        }

        bool takesObjects(const value::ParameterType& type)
        {
            return type.basicType == value::ValueType::OBJECT || type.basicType == value::ValueType::ARRAY;
        }

        // An element whose type is not known. An object does not fit an array
        // of primitives, whatever its class.
        bool isUntypedElement(const value::ParameterType& element, const value::ParameterType& target)
        {
            const bool isObject =
                element.basicType == value::ValueType::OBJECT && !element.className && !element.interfaceName;
            return element.basicType == value::ValueType::VOID || (isObject && takesObjects(target));
        }
    }

    value::ParameterType OverloadResolver::elementType(const value::ParameterType& array)
    {
        return boundParameter(typeNameToParameterType(
            array.getArrayTypeName().substr(0, array.getArrayTypeName().rfind('['))), {});
    }

    ConversionType OverloadResolver::arrayConversion(
        const value::ParameterType& from,
        const value::ParameterType& to,
        const environment::Environment& environment,
        const TypeParameterNames* typeParameters)
    {
        if (comparedArrayType(from) == comparedArrayType(to))
        {
            return ConversionType::EXACT_MATCH;
        }
        const auto source = elementType(from);
        const auto target = elementType(to);
        const auto elements = getConversionType(source, target, environment, typeParameters);
        if (elements == ConversionType::EXACT_MATCH || elements == ConversionType::GENERIC_PARAMETER)
        {
            return elements;
        }
        return takesObjects(target) && isOpenElement(source, environment) ? ConversionType::GENERIC_PARAMETER
                                                                          : ConversionType::INCOMPATIBLE;
    }

    ParameterConversion OverloadResolver::literalConversion(
        const value::ParameterType& literal,
        const value::ParameterType& arrayParameter,
        const environment::Environment& environment,
        const TypeParameterNames* typeParameters)
    {
        const auto& elements = *literal.literalElements;
        if (elements.empty())
        {
            // `[]` is an int[] where nothing else is asked for.
            return comparedArrayType(literal) == comparedArrayType(arrayParameter)
                ? ParameterConversion(ConversionType::EXACT_MATCH)
                : ParameterConversion(ConversionType::INHERITANCE, 1);
        }
        const auto target = elementType(arrayParameter);
        ParameterConversion worst(ConversionType::EXACT_MATCH);
        for (const auto& element : elements)
        {
            auto conversion = analyzeParameterConversion(element, target, environment, typeParameters);
            if (!conversion.isValid() && isUntypedElement(element, target))
            {
                conversion = ParameterConversion(ConversionType::GENERIC_PARAMETER, 1);
            }
            // A literal does not unbox its elements: `[new Int(1)]` is no int[].
            if (!conversion.isValid() || conversion.conversionType == ConversionType::UNBOXING)
            {
                return {};
            }
            if (worst.isBetterThan(conversion))
            {
                worst = conversion;
            }
        }
        // One step nearer than its elements: `Object[]` and `Object` both take
        // `[new Dog()]`, and the array type says more.
        --worst.inheritanceDistance;
        return worst;
    }
}
