#pragma once

#include "../value/ValueType.hpp"
#include "../value/ParameterType.hpp"
#include "UnifiedType.hpp"
#include "TypeDescriptors.hpp"
#include "../errors/TypeException.hpp"
#include "../errors/TypeConversionException.hpp"
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>

namespace environment::registry { class TypeCatalog; }

namespace types {

    /**
     * Context information for type conversion operations
     */
    struct TypeConversionContext {
        std::string sourceLocation;
        std::string operation;
        std::vector<std::string> typeHints;

        TypeConversionContext(const std::string& location = "", const std::string& op = "")
            : sourceLocation(location), operation(op) {}
    };

    /**
     * Utility class for improved type conversion with comprehensive error handling
     */
    class TypeConversionUtils {
    public:
        /**
         * Convert generic type to ValueType with comprehensive error handling
         */
        static value::ValueType convertWithContext(
            const UnifiedTypePtr& type,
            const std::unordered_map<std::string, std::string>& substitutionMap,
            environment::registry::TypeCatalog& catalog,
            const TypeConversionContext& context = TypeConversionContext());

        /**
         * Validate type compatibility between two types
         */
        static bool areTypesCompatible(value::ValueType sourceType, value::ValueType targetType);

        /**
         * Check if a type can be implicitly converted to another
         */
        static bool canImplicitlyConvert(value::ValueType from, value::ValueType to);

        /**
         * PHASE 4 / MYT-649: `className` is the box class of `primitive`
         * (Int/int, Float/float, Bool/bool, String/string). An object reaches a
         * primitive slot only as its box, and is unboxed there.
         */
        static bool isBoxClassFor(value::ValueType primitive, const std::string& className);

        /** The box class of a primitive type ("Int" for INT); "" for any other type. */
        static std::string boxClassOf(value::ValueType primitive);

        /**
         * Get type suggestions for unknown type names
         */
        static std::vector<std::string> getTypeSuggestions(
            const std::string& unknownType,
            environment::registry::TypeCatalog& catalog);

        /**
         * Validate array type dimensions and element types
         */
        static bool validateArrayType(const std::string& typeName,
                                    std::string& elementType,
                                    int& dimensions,
                                    environment::registry::TypeCatalog& catalog);

        /**
         * Validate generic type instantiation
         */
        static bool validateGenericInstantiation(const std::string& genericType,
                                               const std::vector<std::string>& typeArguments,
                                               std::string& errorMessage,
                                               environment::registry::TypeCatalog& catalog);

        // ---- getTypeDisplayName overloads ----------------------------------
        //
        // Two overloads, used in different layers: the enum-only form for
        // error-message paths where only a ValueType is in scope, and the
        // ParameterType form (MYT-282) for signature / overload-resolution
        // paths that need precise array names.
        //
        /**
         * Get human-readable type name for ValueType. Returns "array" for
         * ARRAY-tag inputs — element-type information is unavailable here
         * by design; use the ParameterType overload when it's available.
         */
        static std::string getTypeDisplayName(value::ValueType type);

        /**
         * MYT-282: precise display name for a parameter type — preserves
         * `int[]`, `Animal[]`, etc. for ARRAY tags (instead of the coarse
         * "array" string the enum-only overload returns) and falls through
         * to the class/interface name for OBJECT tags. Used for method
         * signatures, overload-resolution keys, and error messages where
         * element type information matters.
         */
        static std::string getTypeDisplayName(const value::ParameterType& paramType);

        /**
         * Check if a string represents a valid type name
         */
        static bool isValidTypeName(const std::string& typeName);

        /**
         * Convert type name string to ValueType enum
         * @param typeName Type name (e.g., "int", "float", "string", "bool", "void")
         * @return Corresponding ValueType enum value
         */
        static value::ValueType stringToValueType(const std::string& typeName);

        /**
         * Extract base class name from generic type (e.g., "Box<Int>" -> "Box")
         * @param typeName Full type name potentially including generics
         * @return Base class name without generic parameters
         */
        static std::string extractBaseTypeName(const std::string& typeName);

        /**
         * MYT-610: a type name without whitespace ("Pair<Num, Tag>" ->
         * "Pair<Num,Tag>"). Parser strings join type arguments with ",",
         * GenericType::toString() and the runtime with ", "; type names are
         * compared in this form.
         */
        static std::string canonicalTypeName(const std::string& typeName);

        /**
         * Strip the trailing '?' nullable suffix from a type name.
         * Returns the input unchanged if it does not end with '?'.
         * @param typeName Type name potentially ending with '?' (e.g., "Box?")
         * @return Type name without nullable suffix (e.g., "Box")
         */
        static std::string stripNullable(const std::string& typeName);

        /**
         * MYT-499: the type name without the `?` of its type arguments
         * ("Sink<Apple?>?" -> "Sink<Apple>?"). A nested `?` is recorded and
         * shown but never tells two types apart; the outer one is left to the
         * caller (stripNullable).
         */
        static std::string eraseNullableArguments(const std::string& typeName);

        /**
         * Check whether a type name ends with the nullable '?' suffix.
         */
        static bool isNullableType(const std::string& typeName);

        /**
         * MYT-599: whether a type name is an array type spelled with a `[]`
         * suffix ("Num[]", "int[][]", "Box<Int>[]", "Num[]?"). A `[]` that only
         * appears inside generic arguments ("Box<Num[]>") does not count; testing
         * `find("[]")` anywhere in the name misclassified those as arrays.
         * Callers that also accept the "Array<T>" spelling check it separately.
         */
        static bool hasArraySuffix(const std::string& typeName);

        /**
         * MYT-599: the element type of an array type name, with the trailing
         * nullable '?' and every trailing `[]` removed ("Num[][]" -> "Num",
         * "Box<Num[]>[]" -> "Box<Num[]>"). Returns the name without its '?' when
         * it has no array suffix.
         */
        static std::string arrayElementTypeName(const std::string& typeName);

        /**
         * MYT-600: the number of trailing `[]` after stripping a trailing '?'
         * ("Num[][]" -> 2, "Box<Num[]>" -> 0).
         */
        static int arrayDimensionCount(const std::string& typeName);

        /**
         * MYT-600: removes exactly one trailing `[]` after stripping a trailing
         * '?' ("Num[][]" -> "Num[]", "Num[]?" -> "Num"). Unlike
         * arrayElementTypeName, the inner dimensions are kept. A name with no
         * array suffix is returned without its '?'.
         */
        static std::string peelArrayDimension(const std::string& typeName);

        /**
         * Check whether a type name represents a generic type parameter
         * (single uppercase letter like T, K, V, E, R).
         */
        static bool isGenericTypeParameter(const std::string& typeName);

        /**
         * Check whether a type expression contains an unresolved generic type
         * parameter anywhere inside it, e.g. "T", "Predicate<T>", or
         * "Map<K, List<V>>".
         */
        static bool containsGenericTypeParameter(const std::string& typeName);

        /**
         * MYT-603: the identifiers of a type expression, in order
         * ("Pair<T, Box<Num>>[]" -> Pair, T, Box, Num). Punctuation, spaces,
         * `[]` and `?` are skipped.
         */
        static std::vector<std::string> typeIdentifiers(const std::string& typeName);

    private:
        /**
         * Handle conversion of generic type parameters
         */
        static value::ValueType handleGenericParameter(
            const UnifiedTypePtr& type,
            const std::unordered_map<std::string, std::string>& substitutionMap,
            environment::registry::TypeCatalog& catalog);

        /**
         * Handle conversion of concrete types
         */
        static value::ValueType handleConcreteType(
            const UnifiedTypePtr& type,
            environment::registry::TypeCatalog& catalog);

        /**
         * Handle conversion of parameterized types
         */
        static value::ValueType handleParameterizedType(
            const UnifiedTypePtr& type,
            environment::registry::TypeCatalog& catalog);

        /**
         * Calculate string similarity for type suggestions
         */
        static double calculateStringSimilarity(const std::string& str1, const std::string& str2);
    };

} // namespace types
