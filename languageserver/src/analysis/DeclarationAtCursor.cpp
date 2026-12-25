#include "DeclarationAtCursor.hpp"

#include "../../../mType/token/TokenType.hpp"

namespace mtype::lsp::analysis
{
    namespace
    {
        using token::Token;
        using token::TokenType;

        bool isModifier(TokenType t)
        {
            switch (t) {
                case TokenType::PUBLIC: case TokenType::PRIVATE: case TokenType::PROTECTED:
                case TokenType::STATIC: case TokenType::ABSTRACT: case TokenType::FINAL:
                case TokenType::ASYNC:
                    return true;
                default:
                    return false;
            }
        }

        // Top-level parameters in the list opened by `(` at `lparen`. Inside a
        // parameter list every `<` opens type arguments.
        std::size_t parameterCount(const std::vector<Token>& tokens, std::size_t lparen)
        {
            int depth = 0;
            std::size_t commas = 0;
            bool any = false;
            for (std::size_t i = lparen + 1; i < tokens.size(); ++i) {
                const TokenType t = tokens[i].type;
                if (t == TokenType::RPAREN && depth == 0) break;
                if (t == TokenType::END) break;
                any = true;
                if (t == TokenType::LPAREN || t == TokenType::LBRACKET || t == TokenType::LESS) ++depth;
                else if (t == TokenType::RPAREN || t == TokenType::RBRACKET || t == TokenType::GREATER) --depth;
                else if (t == TokenType::RIGHT_SHIFT) depth -= 2;
                else if (t == TokenType::COMMA && depth == 0) ++commas;
            }
            return any ? commas + 1 : 0;
        }

        bool hasStaticModifier(const std::vector<Token>& tokens, std::size_t functionIdx)
        {
            for (std::size_t k = functionIdx; k-- > 0 && isModifier(tokens[k].type);) {
                if (tokens[k].type == TokenType::STATIC) return true;
            }
            return false;
        }
    }

    std::size_t functionKeywordBefore(const std::vector<Token>& tokens, std::size_t nameIdx)
    {
        if (nameIdx == 0 || nameIdx > tokens.size()) return kNoToken;
        std::size_t k = nameIdx - 1;
        const TokenType closer = tokens[k].type;
        if (closer == TokenType::GREATER || closer == TokenType::RIGHT_SHIFT) {
            // Back over the balanced `<...>` to its opening `<`. Type parameter
            // lists are short; a `>` that is a comparison must not cost a walk
            // to the start of the file (the call-site scanner asks per `(`).
            constexpr std::size_t kMaxTypeParameterTokens = 64;
            int depth = 0;
            for (;; --k) {
                const TokenType t = tokens[k].type;
                if (t == TokenType::GREATER) ++depth;
                else if (t == TokenType::RIGHT_SHIFT) depth += 2;
                else if (t == TokenType::LESS && --depth == 0) break;
                if (k == 0 || nameIdx - k > kMaxTypeParameterTokens) return kNoToken;
            }
            if (k == 0) return kNoToken;
            --k;
        }
        if (tokens[k].type == TokenType::ASYNC && k > 0) --k;
        return tokens[k].type == TokenType::FUNCTION ? k : kNoToken;
    }

    std::size_t identifierTokenAt(const std::vector<Token>& tokens, int line, int character)
    {
        for (std::size_t i = 0; i < tokens.size(); ++i) {
            const Token& tok = tokens[i];
            if (tok.type != TokenType::IDENTIFIER || tok.location.getLine() != line + 1) continue;
            const int start = tok.location.getColumn() - 1;
            const int end = start + static_cast<int>(tok.length);
            if (character >= start && character <= end) return i;
        }
        return kNoToken;
    }

    std::string enclosingTypeName(const std::vector<Token>& tokens, const utils::TokenOffsets& offsets,
                                  std::size_t index)
    {
        std::vector<std::string> bodies;  // one per open `{`: its type's name, or ""
        std::string pending;               // a type whose body hasn't opened yet
        bool expectName = false;
        for (std::size_t i = 0; i < index && i < tokens.size(); ++i) {
            switch (tokens[i].type) {
                case TokenType::CLASS:
                case TokenType::INTERFACE: expectName = true; break;
                case TokenType::IDENTIFIER:
                    if (expectName) pending = offsets.text(tokens[i]);
                    expectName = false;
                    break;
                case TokenType::LBRACE: bodies.push_back(pending); pending.clear(); break;
                case TokenType::RBRACE: if (!bodies.empty()) bodies.pop_back(); break;
                case TokenType::SEMICOLON: pending.clear(); expectName = false; break;
                default: break;
            }
        }
        for (auto it = bodies.rbegin(); it != bodies.rend(); ++it) {
            if (!it->empty()) return *it;
        }
        return {};
    }

    std::optional<MethodDeclaration> methodDeclarationAt(const std::vector<Token>& tokens,
                                                         const utils::TokenOffsets& offsets, int line, int character)
    {
        const std::size_t idx = identifierTokenAt(tokens, line, character);
        if (idx == kNoToken) return std::nullopt;
        const std::size_t functionIdx = functionKeywordBefore(tokens, idx);
        if (functionIdx == kNoToken) return std::nullopt;
        if (idx + 1 >= tokens.size() || tokens[idx + 1].type != TokenType::LPAREN) return std::nullopt;

        MethodDeclaration decl;
        decl.owner = enclosingTypeName(tokens, offsets, idx);
        if (decl.owner.empty()) return std::nullopt;  // a top-level function
        decl.name = offsets.text(tokens[idx]);
        decl.arity = parameterCount(tokens, idx + 1);
        decl.isStatic = hasStaticModifier(tokens, functionIdx);
        decl.line = tokens[idx].location.getLine() - 1;
        return decl;
    }
}
