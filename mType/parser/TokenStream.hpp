#pragma once
#include "../token/Token.hpp"
#include "../token/TokenType.hpp"
#include "../lexer/Lexer.hpp"
#include "ImportAliases.hpp"
#include "TokenFingerprint.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace parser
{
    using namespace token;
    using namespace lexer;
    using namespace errors;

    /// @brief Encapsulates token stream management for parsers
    /// Provides clean interface for token access without tight coupling
    class TokenStream
    {
    private:
        static constexpr std::size_t LOOKAHEAD_CAPACITY = 8;

        Lexer& lexer;
        ImportAliases aliases;
        Token currentToken;
        // Fixed-capacity ring of tokens already pulled from the Lexer but not
        // yet exposed to the parser as currentToken. peek(n) hits this ring in
        // O(1); refills only when the requested slot is empty. Mutable because
        // the refill is a logical cache — IParser::canParse takes
        // const TokenStream&.
        mutable std::array<Token, LOOKAHEAD_CAPACITY> lookahead{};
        mutable std::size_t lookaheadHead = 0;
        mutable std::size_t lookaheadCount = 0;
        bool hasRightShiftPending = false;  // Track if we have a pending > from splitting >>
        std::optional<TokenFingerprint> fingerprint;
        // How the fingerprint takes the last identifier. Held back: whether it
        // names a type or function, which an import alias can stand for, or a
        // variable or member, which it cannot, may show only after it.
        std::optional<std::string> pendingName;
        bool currentIsTypeName = false;

        void recordCurrentToken();
        void recordPendingName();

    public:
        explicit TokenStream(Lexer& lex, ImportAliasMode aliasMode = ImportAliasMode::Resolve);
        ~TokenStream() = default;

        /// @brief Get current token without advancing
        [[nodiscard]] const Token& current() const noexcept { return currentToken; }

        /// @brief Get current token location
        [[nodiscard]] const SourceLocation& location() const noexcept { return currentToken.location; }

        /// @brief The current identifier read as the name of a type or an
        /// annotation: an import alias gives the imported symbol's name.
        [[nodiscard]] std::string typeName();

        /// @brief `name`, the identifier just before the current token, read
        /// as the name of a function or a type
        [[nodiscard]] std::string importedName(const std::string& name);

        /// @brief The import aliases of the file this stream reads
        [[nodiscard]] ImportAliases& importAliases() noexcept { return aliases; }

        /// @brief Advance to next token
        void advance();

        /// @brief Advance over a word that says what holds without it (the
        /// default modifier): the fingerprint is the same with and without it
        void advanceOverDefault();

        /// @brief Starts the fingerprint of the text from the current token on
        void beginFingerprint();

        /// @brief The fingerprint of the text before the current token
        [[nodiscard]] uint64_t endFingerprint();

        /// @brief Check if current token matches type without advancing
        [[nodiscard]] bool check(TokenType type) const noexcept;

        /// @brief Check if at end of input
        [[nodiscard]] bool isAtEnd() const noexcept;

        /// @brief Match current token type and advance if matches
        bool match(TokenType type);

        /// @brief Expect specific token type, advance if matches, throw if not
        void expect(TokenType type);

        /// @brief Expect a GREATER token, handling >> as two > tokens for generics
        /// If current token is RIGHT_SHIFT (>>), converts it to a single GREATER
        /// and leaves the second > for the next call
        void expectGreaterForGeneric();

        /// @brief Check if current token is GREATER or RIGHT_SHIFT (for generic closing)
        [[nodiscard]] bool checkGreaterForGeneric() const noexcept;

        /// @brief check(type) for a token that continues a generic type: the ','
        /// between arguments, or a `[]` / `?` suffix after one. False while half
        /// of a split `>>` is pending, because that '>' comes first and closes
        /// the current list (`Two<One<One<Num>>, Num>`, `Bx<Bx<Num>>[]`).
        [[nodiscard]] bool checkInGenericList(TokenType type) const noexcept;

        /// @brief Peek at next token without advancing
        [[nodiscard]] Token peek() const;

        /// @brief Peek ahead multiple tokens without advancing
        [[nodiscard]] Token peekAhead(size_t offset) const;
    };
}
