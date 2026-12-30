#pragma once
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>
#include "../../token/TokenType.hpp"

namespace ast
{
    class ASTNode;
}

namespace parser
{
    class TokenStream;
    class ParserContextState;

    /// @brief Shared parser utilities — operations that don't fit neatly into a
    /// single grammar region and are used by multiple top-level parsers.
    /// Specialized helpers live in their own headers: NameValidator,
    /// QualifiedNameParser, ParameterParser, AccessModifierParser.
    class ParserUtils
    {
    public:
        /// @brief Parse binary operators with left-associative precedence.
        /// Each operator grows the tree counted in `state`.
        [[nodiscard]] static std::unique_ptr<ast::ASTNode> parseBinaryOperators(
            TokenStream& stream,
            ParserContextState& state,
            std::function<std::unique_ptr<ast::ASTNode>()> parseNext,
            const std::vector<token::TokenType>& operators);

        /// @brief Convert compound assignment operator to its binary operator.
        [[nodiscard]] static token::TokenType compoundToBinaryOperator(token::TokenType compoundOp);

        /// @brief Whether a parsed type argument keeps its `?`. Inheritance
        /// clauses and `new` do (MYT-499, MYT-727: `implements Sink<Apple?>`
        /// binds T to `Apple?`); constraints drop it.
        enum class NullableArguments { Drop, Keep };

        /// @brief Parse a comma-separated list of interfaces, optionally with
        /// generic parameters. Used by both extends and implements clauses.
        [[nodiscard]] static std::vector<std::string> parseInterfaceList(
            TokenStream& stream,
            std::string_view keywordName);

        /// @brief Parse a nested generic expression with depth tracking,
        /// preserving the textual representation with no space after commas
        /// (e.g. "Map<String,List<Int[]>>"). Array suffixes are kept, `?` as
        /// `nullable` says, and any other unexpected token is a ParseException.
        [[nodiscard]] static std::string parseNestedGenericExpression(
            TokenStream& stream, NullableArguments nullable = NullableArguments::Drop);

        /// @brief Consume `[` `]` after a type and append "[]". Shared with the
        /// call-site type-argument parser (ExpressionParser, MYT-600).
        static void appendArraySuffix(TokenStream& stream, std::string& result);

        /// @brief Append a primitive keyword that starts an array type (`int[]`);
        /// a bare primitive throws the shared primitive-in-generic error.
        static void appendPrimitiveArrayElement(
            TokenStream& stream,
            std::string& result,
            std::string_view primitiveName,
            std::string_view boxedName);

    private:
        /// @brief Consume a '>' or '>>' and lower depth (a '>>' at depth 1
        /// leaves its second half pending on the stream for the caller).
        static void appendClosingAngle(TokenStream& stream, std::string& result, int& depth);

        /// @brief Append one non-angle token of a type argument list, or throw.
        static void appendGenericArgumentToken(TokenStream& stream, std::string& result, NullableArguments nullable);

        /// @brief Consume a `?` after a type, appending it when `nullable` says so.
        static void appendNullableSuffix(TokenStream& stream, std::string& result, NullableArguments nullable);

        /// @brief Whether `text` ends where a type does: a name, '>' or ']'.
        [[nodiscard]] static bool endsWithType(const std::string& text);

        /// @brief Throw a uniform "primitive in generic argument" ParseException.
        /// Shared between parseNestedGenericExpression and TypeParser so error
        /// messages stay identical across `implements`/`extends`/constraint
        /// paths and regular type-position parses.
        [[noreturn]] static void throwPrimitiveInGeneric(
            TokenStream& stream,
            std::string_view primitiveName,
            std::string_view boxedName);

        ParserUtils() = delete;
        ~ParserUtils() = delete;
        ParserUtils(const ParserUtils&) = delete;
        ParserUtils& operator=(const ParserUtils&) = delete;
    };
}
