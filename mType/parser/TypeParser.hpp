#pragma once
#include "TokenStream.hpp"
#include "../value/ValueType.hpp"
#include "../token/TokenType.hpp"
#include "../ast/GenericType.hpp"
#include "../types/UnifiedType.hpp"
#include <unordered_map>
#include <unordered_set>
#include <string>
#include <string_view>

namespace parser
{
    using namespace value;
    using namespace token;

    // Forward declaration for recursive TypeInfo
    struct TypeInfo;

    /// @brief Holds complete type information including generic parameters with recursive support
    struct TypeInfo
    {
        ValueType baseType;
        std::string className; // For custom classes
        bool isNullable = false; // Whether the type is nullable (T? syntax)

        // No collection-specific fields needed anymore

        // Default constructor
        TypeInfo() : baseType(ValueType::VOID)
        {
        }

        // Constructor for simple types
        TypeInfo(ValueType type) : baseType(type)
        {
        }

        // Constructor for object types
        TypeInfo(ValueType type, const std::string& className) : baseType(type), className(className)
        {
        }

        // No collection-specific constructors needed anymore

        // No collection-specific helper methods needed anymore

        // Convert TypeInfo to string representation (for backward compatibility)
        std::string toString() const;
    };

    /// @brief Centralized type parsing utility with optimized lookups
    /// Eliminates code duplication across parsers
    class TypeParser
    {
    private:
        // Static lookup tables for O(1) type resolution
        static const std::unordered_map<TokenType, ValueType> tokenTypeMap;
        static const std::unordered_map<std::string_view, ValueType> stringTypeMap;
        static const std::unordered_set<TokenType> assignmentOperators;

    public:
        /// @brief Parse ValueType from token stream (legacy method)
        [[nodiscard]] static ValueType parseType(TokenStream& stream);

        /// @brief Parse complete type information including generics
        [[nodiscard]] static TypeInfo parseTypeInfo(TokenStream& stream);

        /// @brief Parse type information and convert to GenericType (for new generic system)
        [[nodiscard]] static std::shared_ptr<ast::GenericType> parseGenericType(TokenStream& stream);

        /// @brief The type up to a `?` after it, for places where that `?` may
        /// begin a conditional (`x isClassOf Q ? [] : b`);
        /// parseNullableSuffix() takes it otherwise.
        [[nodiscard]] static std::shared_ptr<ast::GenericType> parseNonNullType(TokenStream& stream);

        /// @brief Consume the `?` after `type` and make it nullable (a primitive cannot be)
        static void parseNullableSuffix(TokenStream& stream, ast::GenericType& type);

        /// @brief Refuse `void` for something that holds a value: only a function returns it.
        /// `place` names it: "A parameter"
        static void requireValueType(ValueType type, const std::string& place, const errors::SourceLocation& location);
        static void requireValueType(const ast::GenericType& type, const std::string& place,
                                     const errors::SourceLocation& location);

        /// @brief Parse type with class name for object types (legacy method)
        [[nodiscard]] static std::pair<ValueType, std::string> parseTypeWithClassName(TokenStream& stream);

        /// @brief Check if token is assignment operator
        [[nodiscard]] static bool isAssignmentOperator(TokenType tokenType) noexcept;

        /// @brief Convert TokenType to ValueType (for built-in types only)
        [[nodiscard]] static ValueType tokenToValueType(TokenType tokenType) noexcept;

        /// @brief Convert string to ValueType (for identifier-based types)
        [[nodiscard]] static ValueType stringToValueType(std::string_view typeName) noexcept;

        /// @brief Create TypeInfo from class name string (handles basic types and custom classes)
        [[nodiscard]] static TypeInfo createTypeInfoFromClassName(const std::string& className);

        /// @brief Convert TypeInfo to GenericType (for new generic system)
        [[nodiscard]] static std::shared_ptr<ast::GenericType> convertTypeInfoToGenericType(const TypeInfo& typeInfo);

        /// @brief Convert GenericType to TypeInfo (eliminates parseTypeInfo duplication)
        [[nodiscard]] static TypeInfo
        convertGenericTypeToTypeInfo(const std::shared_ptr<ast::GenericType>& genericType);

        // ============== UnifiedType Support (New Type System) ==============

        /// @brief Parse type and return UnifiedType (new unified type system)
        [[nodiscard]] static types::UnifiedTypePtr parseUnifiedType(TokenStream& stream);

        /// @brief Convert GenericType to UnifiedType
        [[nodiscard]] static types::UnifiedTypePtr
        convertGenericTypeToUnifiedType(const std::shared_ptr<ast::GenericType>& genericType);

        /// @brief Convert UnifiedType to GenericType (for backward compatibility)
        [[nodiscard]] static std::shared_ptr<ast::GenericType>
        convertUnifiedTypeToGenericType(const types::UnifiedTypePtr& unifiedType);

        /// @brief Convert TypeInfo to UnifiedType
        [[nodiscard]] static types::UnifiedTypePtr
        convertTypeInfoToUnifiedType(const TypeInfo& typeInfo);

    private:
        // Helper for qualified name parsing (Class::member)
        static std::string parseQualifiedName(TokenStream& stream);

        // `nesting` counts the `<...>` and `[]` of the whole type: the code
        // that walks a type recurses once per level.
        static std::shared_ptr<ast::GenericType> parseNestedGenericType(TokenStream& stream, int& nesting);
        // The `?[]` of `Int?[]` is left when `takesNullableElements` is false.
        static std::shared_ptr<ast::GenericType> parseNestedNonNullType(TokenStream& stream, int& nesting,
                                                                        bool takesNullableElements = true);
        static void countNesting(const TokenStream& stream, int& nesting);
    };
}
