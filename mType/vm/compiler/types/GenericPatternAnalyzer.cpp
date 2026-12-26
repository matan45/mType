#include "GenericPatternAnalyzer.hpp"
#include <cstddef>
#include "TypeParameterRename.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include <algorithm>

namespace vm::compiler::types
{
    bool GenericPatternAnalyzer::isTypeParameter(
        const std::string& typeName,
        const std::unordered_set<std::string>& declaredTypeParams
    )
    {
        // Type parameter must be in the declared set
        return declaredTypeParams.find(typeName) != declaredTypeParams.end();
    }

    std::unordered_set<std::string> GenericPatternAnalyzer::nestedTypeParameters(
        const std::string& typeExpression,
        const std::unordered_set<std::string>& declaredTypeParams
    )
    {
        std::unordered_set<std::string> nested;
        if (!isTypeParameter(::types::TypeConversionUtils::stripNullable(typeExpression), declaredTypeParams))
        {
            for (const auto& name : ::types::TypeConversionUtils::typeIdentifiers(typeExpression))
            {
                if (isTypeParameter(name, declaredTypeParams))
                {
                    nested.insert(name);
                }
            }
        }
        return nested;
    }

    std::vector<TypeBinding> GenericPatternAnalyzer::matchPattern(
        const std::string& patternType,
        const std::string& concreteType,
        const std::unordered_set<std::string>& declaredTypeParams
    ) const
    {
        std::vector<TypeBinding> bindings;

        // Perform recursive matching
        bool matches = matchPatternRecursive(patternType, concreteType, declaredTypeParams, bindings);

        if (!matches)
        {
            // Pattern doesn't match - return empty bindings
            return {};
        }

        return bindings;
    }

    bool GenericPatternAnalyzer::matchPatternRecursive(
        const std::string& pattern,
        const std::string& concrete,
        const std::unordered_set<std::string>& declaredTypeParams,
        std::vector<TypeBinding>& bindings
    ) const
    {
        // Trim whitespace from both types
        std::string patternTrimmed = pattern;
        std::string concreteTrimmed = concrete;

        // Remove leading/trailing whitespace
        auto trim = [](std::string& s) {
            s.erase(0, s.find_first_not_of(" \t"));
            s.erase(s.find_last_not_of(" \t") + 1);
        };
        trim(patternTrimmed);
        trim(concreteTrimmed);

        // The `T?` of a `T?[]` or a `Box<T?>` takes an `Int?`: T is Int.
        if (::types::TypeConversionUtils::isNullableType(patternTrimmed))
        {
            patternTrimmed = ::types::TypeConversionUtils::stripNullable(patternTrimmed);
            concreteTrimmed = ::types::TypeConversionUtils::stripNullable(concreteTrimmed);
        }

        // Base case 1: Pattern is a type parameter (e.g., "T")
        if (isTypeParameter(patternTrimmed, declaredTypeParams))
        {
            // Bind this type parameter to the concrete type. An unknown
            // argument type ("") says nothing about T (MYT-600).
            if (!concreteTrimmed.empty())
            {
                bindings.push_back(TypeBinding(patternTrimmed, concreteTrimmed));
            }
            return true;
        }

        // MYT-600: a trailing `[]` is an array dimension, not part of a name
        // (`"T[]"` used to be compared with `"Num[]"` as a plain name).
        if (::types::TypeConversionUtils::hasArraySuffix(patternTrimmed) ||
            ::types::TypeConversionUtils::hasArraySuffix(concreteTrimmed))
        {
            return matchArrayPattern(patternTrimmed, concreteTrimmed, declaredTypeParams, bindings);
        }

        return matchGenericArguments(patternTrimmed, concreteTrimmed, declaredTypeParams, bindings);
    }

    bool GenericPatternAnalyzer::matchGenericArguments(
        const std::string& patternTrimmed,
        const std::string& concreteTrimmed,
        const std::unordered_set<std::string>& declaredTypeParams,
        std::vector<TypeBinding>& bindings
    ) const
    {
        // Base case 2: Both are non-generic types (exact match required)
        std::string patternBase = substitutionService.extractBaseTypeName(patternTrimmed);
        std::string concreteBase = substitutionService.extractBaseTypeName(concreteTrimmed);

        std::vector<std::string> patternArgs = substitutionService.extractTypeArguments(patternTrimmed);
        std::vector<std::string> concreteArgs = substitutionService.extractTypeArguments(concreteTrimmed);

        // Base type names must match
        if (patternBase != concreteBase)
        {
            return false;  // Different base types - no match
        }

        // If no generic arguments, types match
        if (patternArgs.empty() && concreteArgs.empty())
        {
            return true;
        }

        // Generic argument counts must match
        if (patternArgs.size() != concreteArgs.size())
        {
            return false;  // Different number of type arguments - no match
        }

        // Recursively match each type argument
        for (size_t i = 0; i < patternArgs.size(); ++i)
        {
            if (!matchPatternRecursive(patternArgs[i], concreteArgs[i], declaredTypeParams, bindings))
            {
                return false;  // Nested argument doesn't match
            }
        }

        return true;
    }

    bool GenericPatternAnalyzer::matchArrayPattern(
        const std::string& pattern,
        const std::string& concrete,
        const std::unordered_set<std::string>& declaredTypeParams,
        std::vector<TypeBinding>& bindings
    ) const
    {
        using ::types::TypeConversionUtils;

        // Both sides must be arrays: `Bx<T>[]` does not match a `Bx<Num>`, and
        // a `Bx<T>` pattern does not match a `Bx<Num>[]`.
        if (!TypeConversionUtils::hasArraySuffix(pattern) || !TypeConversionUtils::hasArraySuffix(concrete))
        {
            return false;
        }

        std::string patternElement = TypeConversionUtils::peelArrayDimension(pattern);
        std::string concreteElement = TypeConversionUtils::peelArrayDimension(concrete);

        if (isTypeParameter(patternElement, declaredTypeParams) &&
            TypeConversionUtils::stringToValueType(concreteElement) != value::ValueType::OBJECT)
        {
            return true; // `T[]` against `int[]`: a primitive cannot bind T
        }

        return matchPatternRecursive(patternElement, concreteElement, declaredTypeParams, bindings);
    }

    void GenericPatternAnalyzer::mergeBindings(
        std::unordered_map<std::string, std::string>& existingBindings,
        const std::vector<TypeBinding>& newBindings,
        const std::string& contextInfo,
        const errors::SourceLocation& location
    ) const
    {
        for (const auto& binding : newBindings)
        {
            auto it = existingBindings.find(binding.parameterName);

            if (it == existingBindings.end())
            {
                // First binding for this parameter
                existingBindings[binding.parameterName] = binding.concreteType;
            }
            else if (it->second != binding.concreteType)
            {
                // Conflicting binding detected
                throw errors::TypeException(
                    "Type inference conflict for parameter '" + TypeParameterRename::undo(binding.parameterName) + "': " +
                    "previously inferred as '" + it->second + "', " +
                    "but " + contextInfo + " suggests '" + binding.concreteType + "'",
                    location
                );
            }
            // else: same binding, no conflict
        }
    }

    std::unordered_map<std::string, std::string> GenericPatternAnalyzer::inferTypeBindings(
        const std::vector<std::string>& parameterPatterns,
        const std::vector<std::string>& argumentTypes,
        const std::unordered_set<std::string>& declaredTypeParams,
        const errors::SourceLocation& location
    ) const
    {
        std::unordered_map<std::string, std::string> bindings;

        // Match each parameter pattern against its corresponding argument type
        size_t matchCount = std::min(parameterPatterns.size(), argumentTypes.size());

        for (size_t i = 0; i < matchCount; ++i)
        {
            const std::string& pattern = parameterPatterns[i];
            const std::string& concrete = argumentTypes[i];

            // Perform pattern matching
            std::vector<TypeBinding> paramBindings = matchPattern(pattern, concrete, declaredTypeParams);

            // Merge bindings, checking for conflicts
            std::string contextInfo = "argument " + std::to_string(i + 1) +
                                     " (pattern: " + pattern + ", actual: " + concrete + ")";
            mergeBindings(bindings, paramBindings, contextInfo, location);
        }

        return bindings;
    }
}
