#include "OverloadResolver.hpp"
#include <cstddef>
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/TypeCatalog.hpp"
#include "../types/SupertypeProjector.hpp"
#include "../types/TypeParameterSpelling.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"
#include "../../../environment/registry/FunctionalMethod.hpp"
#include "../../../environment/registry/InterfaceDefinition.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include <algorithm>
#include <climits>

namespace vm::compiler::overload
{
    namespace
    {
        constexpr int OBJECT_DISTANCE = 900;  // Object ranks behind every other supertype
    }

    bool ParameterConversion::isBetterThan(const ParameterConversion& other) const
    {
        if (!isValid() || !other.isValid()) {
            return isValid();
        }

        if (conversionType != other.conversionType) {
            return conversionType < other.conversionType;
        }

        return inheritanceDistance < other.inheritanceDistance;
    }

    bool CandidateMatch::isViable() const
    {
        // Empty conversions (0 parameters) is viable.
        for (const auto& conversion : conversions) {
            if (!conversion.isValid()) {
                return false;
            }
        }
        return true;
    }

    void CandidateMatch::calculateScore()
    {
        if (!isViable()) {
            totalScore = INT_MAX;
            return;
        }

        totalScore = 0;
        for (const auto& conversion : conversions) {
            totalScore += static_cast<int>(conversion.conversionType) * 1000 + conversion.inheritanceDistance;
        }
    }

    bool CandidateMatch::isBetterThan(const CandidateMatch& other) const
    {
        if (!isViable() || !other.isViable()) {
            return isViable();
        }

        // Better if ANY parameter is better and NONE are worse.
        bool hasBetter = false;
        for (size_t i = 0; i < conversions.size() && i < other.conversions.size(); ++i) {
            if (conversions[i].isBetterThan(other.conversions[i])) {
                hasBetter = true;
            } else if (other.conversions[i].isBetterThan(conversions[i])) {
                return false;
            }
        }
        return hasBetter;
    }

    bool CandidateMatch::isEquivalentTo(const CandidateMatch& other) const
    {
        if (conversions.size() != other.conversions.size()) {
            return false;
        }

        for (size_t i = 0; i < conversions.size(); ++i) {
            if (conversions[i].conversionType != other.conversions[i].conversionType ||
                conversions[i].inheritanceDistance != other.conversions[i].inheritanceDistance) {
                return false;
            }
        }
        return true;
    }

    static std::vector<std::string> parseTypeArguments(const std::string& parameterizedType) {
        return ::types::TypeSubstitutionService().extractTypeArguments(parameterizedType);
    }

    // MYT-608: a type parameter is a name the candidate or its scope declares
    // (T, Item, T1). A class or interface never is, even with a short name:
    // `Bx<Num>` used to match as a generic parameter (lowest priority) because
    // user classes are not in the catalog's type map, and a longer class name
    // then failed to resolve. Nor is a `T` of the code the call is in, which is
    // a type of its own there (MYT-750); the spelling decides only for a caller
    // that knows no scope.
    bool OverloadResolver::isTypeParameter(const std::string& typeName, const environment::Environment& environment,
                                           const TypeParameterNames* typeParameters) {
        return typeParameters ? typeParameters->contains(typeName)
                              : vm::compiler::types::TypeParameterSpelling::matches(environment, typeName);
    }

    static std::string removeSpaces(std::string text) {
        text.erase(std::remove(text.begin(), text.end(), ' '), text.end());
        return text;
    }

    // The class or interface name without `?` (some paths keep it in the name)
    // and without spaces between type arguments; empty for an untyped object.
    static std::string plainObjectName(const value::ParameterType& type) {
        if (type.isClass()) {
            return removeSpaces(::types::TypeConversionUtils::stripNullable(type.getClassName()));
        }
        return type.isInterface()
            ? removeSpaces(::types::TypeConversionUtils::stripNullable(type.getInterfaceName())) : std::string{};
    }

    bool OverloadResolver::takesNull(const value::ParameterType& parameter, const environment::Environment& environment,
                                     const TypeParameterNames* typeParameters)
    {
        const auto& name = parameter.className ? parameter.className
            : parameter.interfaceName ? parameter.interfaceName : parameter.arrayElementTypeName;
        return parameter.nullable || (parameter.basicType == value::ValueType::OBJECT && !name) ||
               (name && (::types::TypeConversionUtils::isNullableType(*name) ||
                         (typeParameters && isTypeParameter(*name, environment, typeParameters))));
    }

    ConversionType OverloadResolver::getConversionType(
        const value::ParameterType& from,
        const value::ParameterType& to,
        const environment::Environment& environment,
        const TypeParameterNames* typeParameters)
    {
        const auto& catalog = *environment.getTypeCatalog();
        // Generic-parameter check must precede exact match. Single capitals
        // like T/K/V should be detected before any other check so they get
        // GENERIC_PARAMETER's lowest priority (= 10).
        if (to.basicType == value::ValueType::OBJECT && to.className.has_value()) {
            // `U? x` of a generic class has its `?` in the name.
            const std::string className = ::types::TypeConversionUtils::stripNullable(to.className.value());

            std::string baseClassName = className;
            size_t anglePos = className.find('<');
            if (anglePos != std::string::npos) {
                baseClassName = className.substr(0, anglePos);
            }

            if (isTypeParameter(baseClassName, environment, typeParameters)) {
                return ConversionType::GENERIC_PARAMETER;
            }

            // Parameterized type containing generic parameters like "Mapper<K, String>".
            if (anglePos != std::string::npos) {

                if (from.basicType == value::ValueType::OBJECT && from.className.has_value()) {
                    const std::string fromClassName =
                        ::types::TypeConversionUtils::stripNullable(from.className.value());
                    std::string fromBaseClass = fromClassName;
                    size_t fromAngle = fromClassName.find('<');
                    if (fromAngle != std::string::npos) {
                        fromBaseClass = fromClassName.substr(0, fromAngle);
                    }

                    if (fromBaseClass == baseClassName) {
                        // Same base — structural comparison of type arguments.
                        auto fromArgs = parseTypeArguments(fromClassName);
                        auto toArgs = parseTypeArguments(className);

                        if (fromArgs.size() != toArgs.size()) {
                            return ConversionType::INCOMPATIBLE;
                        }

                        bool allExact = true;

                        for (size_t i = 0; i < fromArgs.size(); ++i) {
                            const std::string& fromArg = fromArgs[i];
                            const std::string& toArg = toArgs[i];

                            if (isTypeParameter(toArg, environment, typeParameters)) {
                                allExact = false;
                            } else if (fromArg == toArg) {
                                // Exact on this argument.
                            } else {
                                return ConversionType::INCOMPATIBLE;
                            }
                        }

                        if (allExact) {
                            return ConversionType::EXACT_MATCH;
                        } else {
                            // Distance is set in analyzeParameterConversion
                            // based on how many type args are generic.
                            return ConversionType::GENERIC_PARAMETER;
                        }
                    }
                }
            }
        }

        // Legacy generic representation (OBJECT without className).
        if (to.basicType == value::ValueType::OBJECT && !to.className.has_value() && !to.interfaceName.has_value()) {
            return ConversionType::GENERIC_PARAMETER;
        }

        if (from == to) {
            return ConversionType::EXACT_MATCH;
        }
        if (from.basicType == to.basicType && to.nullable) {
            auto plain = to;  // `A` for an `A?`
            plain.nullable = false;
            if (from == plain) {
                return ConversionType::EXACT_MATCH;
            }
        }

        if (from.basicType == value::ValueType::INT && to.basicType == value::ValueType::FLOAT) {
            return ConversionType::NUMERIC_WIDENING;
        }

        // Auto-boxing: primitive -> wrapper class.
        if (from.basicType != value::ValueType::OBJECT && to.basicType == value::ValueType::OBJECT) {
            std::string fromTypeName = ::types::TypeConversionUtils::getTypeDisplayName(from.basicType);
            std::string boxClassName = catalog.getBoxClassName(fromTypeName);

            if (to.isClass() && boxClassName == ::types::TypeConversionUtils::stripNullable(to.getClassName())) {
                return ConversionType::AUTO_BOXING;
            }
        }

        const ConversionType toSupertype =
            supertypeConversion(from, to, environment, typeParameters).conversionType;
        if (toSupertype != ConversionType::INCOMPATIBLE) {
            return toSupertype;
        }

        // MYT-721: a box argument for its primitive parameter, which the call
        // unboxes. With several overloads such a call had no match at all.
        if (from.basicType == value::ValueType::OBJECT && from.isClass() &&
            ::types::TypeConversionUtils::isBoxClassFor(
                to.basicType, ::types::TypeConversionUtils::stripNullable(from.getClassName()))) {
            return ConversionType::UNBOXING;
        }

        // null is assignable to any object or array reference (treated as exact).
        if (from.basicType == value::ValueType::NULL_TYPE) {
            if (to.basicType == value::ValueType::OBJECT || to.basicType == value::ValueType::ARRAY) {
                return ConversionType::EXACT_MATCH;
            }
        }

        // Parameterized generics (Box<Int> vs Box<String>) require exact match.
        if (from.basicType == value::ValueType::OBJECT && to.basicType == value::ValueType::OBJECT) {
            if (from.className.has_value() && to.className.has_value()) {
                bool fromHasGenericParams = from.className.value().find('<') != std::string::npos;
                bool toHasGenericParams = to.className.value().find('<') != std::string::npos;

                if (fromHasGenericParams && toHasGenericParams) {
                    if (from.className == to.className && from.interfaceName == to.interfaceName) {
                        return ConversionType::EXACT_MATCH;
                    }
                    return ConversionType::INCOMPATIBLE;
                }
            }
        }

        if (from.isArray() && to.isArray()) {
            return arrayConversion(from, to, environment, typeParameters);
        }

        // Primitive-to-primitive compatibility. OBJECT was handled above.
        if (from.basicType != value::ValueType::OBJECT && to.basicType != value::ValueType::OBJECT) {
            if (::types::TypeConversionUtils::areTypesCompatible(from.basicType, to.basicType)) {
                return ConversionType::EXACT_MATCH;
            }
        }

        return ConversionType::INCOMPATIBLE;
    }

    ParameterConversion OverloadResolver::lambdaConversion(
        size_t parameterCount,
        const value::ParameterType& parameterType,
        const environment::Environment& environment,
        const TypeParameterNames* typeParameters)
    {
        const std::string target = plainObjectName(parameterType);
        if (target == "Object") {
            return {ConversionType::INHERITANCE, OBJECT_DISTANCE};
        }
        if (isTypeParameter(target, environment, typeParameters)) {
            return {ConversionType::GENERIC_PARAMETER, 1};
        }
        const auto interfaceDef = environment.findInterface(::types::TypeConversionUtils::extractBaseTypeName(target));
        const auto method = interfaceDef
            ? runtimeTypes::klass::FunctionalMethod::of(environment, *interfaceDef) : std::nullopt;
        return method && method->signature->parameters.size() == parameterCount
            ? ParameterConversion(ConversionType::EXACT_MATCH) : ParameterConversion();
    }

    // An argument of a type parameter is what its bounds are, one step on.
    static ParameterConversion boundsConversion(
        const std::vector<std::string>& bounds,
        const value::ParameterType& parameterType,
        const environment::Environment& environment,
        const OverloadResolver::TypeParameterNames* typeParameters)
    {
        ParameterConversion best;
        for (const auto& bound : bounds) {
            auto conversion = OverloadResolver::analyzeParameterConversion(
                value::ParameterType::forClass(bound), parameterType, environment, typeParameters);
            if (conversion.conversionType == ConversionType::EXACT_MATCH ||
                conversion.conversionType == ConversionType::INHERITANCE) {
                conversion = {ConversionType::INHERITANCE, conversion.inheritanceDistance + 2};
                best = conversion.isBetterThan(best) ? conversion : best;
            }
        }
        return best;
    }

    ParameterConversion OverloadResolver::supertypeConversion(
        const value::ParameterType& argumentType,
        const value::ParameterType& parameterType,
        const environment::Environment& environment,
        const TypeParameterNames* typeParameters)
    {
        const bool isArray = argumentType.basicType == value::ValueType::ARRAY;
        if ((argumentType.basicType != value::ValueType::OBJECT && !isArray) ||
            parameterType.basicType != value::ValueType::OBJECT) {
            return {};
        }

        // Every reference is an Object: also an untyped one, a promise and an
        // array (MYT-724), which have no declared supertypes.
        const std::string target = plainObjectName(parameterType);
        if (target == "Object") {
            return {ConversionType::INHERITANCE, OBJECT_DISTANCE};
        }
        if (isArray) {
            return {};
        }
        const std::string source = plainObjectName(argumentType);
        if (argumentType.bounds && source != target) {
            return boundsConversion(*argumentType.bounds, parameterType, environment, typeParameters);
        }
        if (source.empty() || target.empty()) {
            return {};
        }
        if (source == target) {
            return {ConversionType::INHERITANCE, 0};  // `T` for a `T?`, which has its `?` in the name
        }

        const std::string targetBase = ::types::TypeConversionUtils::extractBaseTypeName(target);
        const auto supertype = vm::compiler::types::SupertypeProjector(environment).farthest(source, targetBase);
        if (!supertype) {
            return {};
        }
        // `Bx<Num>` is a `Source<Num>`, not a `Source<Int>`.
        if (supertype->steps > 0 && target != targetBase && removeSpaces(supertype->type) != target) {
            const auto arguments = getConversionType(
                value::ParameterType::forClass(removeSpaces(supertype->type)),
                value::ParameterType::forClass(target), environment, typeParameters);
            if (arguments != ConversionType::EXACT_MATCH) {
                return {arguments};
            }
        }
        const bool isInterface = environment.findInterface(targetBase) != nullptr;
        return {ConversionType::INHERITANCE, 2 * supertype->steps - (isInterface ? 1 : 0)};
    }

    ParameterConversion OverloadResolver::analyzeParameterConversion(
        const value::ParameterType& argumentType,
        const value::ParameterType& parameterType,
        const environment::Environment& environment,
        const TypeParameterNames* typeParameters)
    {
        if (argumentType.nullable) {
            if (!takesNull(parameterType, environment, typeParameters)) {
                return {};
            }
            auto withoutNull = argumentType;
            withoutNull.nullable = false;
            return analyzeParameterConversion(withoutNull, parameterType, environment, typeParameters);
        }
        if (argumentType.lambdaParameterCount) {
            return lambdaConversion(*argumentType.lambdaParameterCount, parameterType, environment, typeParameters);
        }
        if (argumentType.literalElements && parameterType.isArray()) {
            return literalConversion(argumentType, parameterType, environment, typeParameters);
        }

        ConversionType convType = getConversionType(argumentType, parameterType, environment, typeParameters);

        if (convType == ConversionType::INCOMPATIBLE) {
            return targetConversion(argumentType, parameterType, environment, typeParameters);
        }

        int distance = 0;
        if (convType == ConversionType::INHERITANCE) {
            distance = supertypeConversion(argumentType, parameterType, environment, typeParameters)
                .inheritanceDistance;
        } else if (convType == ConversionType::GENERIC_PARAMETER) {
            // Fewer generic parameters = better match (lower distance).
            if (parameterType.basicType == value::ValueType::OBJECT && parameterType.className.has_value()) {
                const std::string& paramClassName = parameterType.className.value();

                if (paramClassName.find('<') != std::string::npos) {
                    auto typeArgs = parseTypeArguments(paramClassName);

                    for (const auto& arg : typeArgs) {
                        if (isTypeParameter(arg, environment, typeParameters)) {
                            distance++;
                        }
                    }
                } else {
                    // Simple generic parameter like "T".
                    distance = 1;
                }
            } else {
                // `T[]` says more about an array than `T`.
                distance = parameterType.isArray() ? 0 : 1;
            }
        }

        return ParameterConversion(convType, distance);
    }

    ParameterConversion OverloadResolver::targetConversion(
        const value::ParameterType& argumentType,
        const value::ParameterType& parameterType,
        const environment::Environment& environment,
        const TypeParameterNames* typeParameters)
    {
        auto plain = parameterType;
        plain.nullable = false;
        const std::string target = argumentType.typeForTarget ? plain.toString() : "";
        const auto names = ::types::TypeConversionUtils::typeIdentifiers(target);
        const bool isOpen = std::any_of(names.begin(), names.end(), [&](const std::string& name) {
            return isTypeParameter(name, environment, typeParameters);
        });
        const std::string type = target.empty() || isOpen ? "" : (*argumentType.typeForTarget)(target);
        return type.empty() ? ParameterConversion()
                            : analyzeParameterConversion(boundParameter(typeNameToParameterType(type), {}),
                                                         parameterType, environment, typeParameters);
    }

    ParameterConversion OverloadResolver::analyzeParameterConversion(
        const std::string& argumentTypeName,
        const std::string& parameterTypeName,
        const environment::Environment& environment,
        const TypeParameterNames* typeParameters)
    {
        auto argType = typeNameToParameterType(argumentTypeName);
        auto paramType = typeNameToParameterType(parameterTypeName);

        return analyzeParameterConversion(argType, paramType, environment, typeParameters);
    }

    value::ParameterType OverloadResolver::typeNameToParameterType(const std::string& typeName)
    {
        if (typeName == "int") return value::ParameterType(value::ValueType::INT);
        if (typeName == "float") return value::ParameterType(value::ValueType::FLOAT);
        if (typeName == "bool") return value::ParameterType(value::ValueType::BOOL);
        if (typeName == "string") return value::ParameterType(value::ValueType::STRING);
        if (typeName == "void") return value::ParameterType(value::ValueType::VOID);
        if (typeName == "null") return value::ParameterType(value::ValueType::NULL_TYPE);

        return value::ParameterType::forClass(typeName);
    }

    std::vector<std::pair<std::string, value::ParameterType>> OverloadResolver::getParameters(
        const std::shared_ptr<runtimeTypes::klass::MethodDefinition>& method)
    {
        const auto& allParams = method->getParametersWithTypes();

        // Without the 'this' of an instance method; the language server
        // registers methods without one.
        if (!method->isStatic() && !allParams.empty() && allParams.front().first == "this")
        {
            return std::vector<std::pair<std::string, value::ParameterType>>(
                allParams.begin() + 1, allParams.end());
        }

        return allParams;
    }

    const std::vector<std::pair<std::string, value::ParameterType>>& OverloadResolver::getParameters(
        const std::shared_ptr<runtimeTypes::global::FunctionDefinition>& function)
    {
        return function->getParametersWithTypes();
    }

} // namespace vm::compiler::overload
