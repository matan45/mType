#include "TokenScopes.hpp"

#include "DeclarationAtCursor.hpp"

namespace mtype::lsp::analysis
{
    namespace
    {
        using Tokens = std::vector<token::Token>;
        using TT = token::TokenType;

        TT typeAt(const Tokens& tokens, std::size_t index)
        {
            return index < tokens.size() ? tokens[index].type : TT::END;
        }

        bool opens(TT type) { return type == TT::LPAREN || type == TT::LBRACKET || type == TT::LBRACE; }
        bool closes(TT type) { return type == TT::RPAREN || type == TT::RBRACKET || type == TT::RBRACE; }

        TokenRange allOf(const Tokens& tokens) { return {0, tokens.empty() ? 0 : tokens.size() - 1}; }

        // The innermost bracket around `index`; kNoToken for none.
        std::size_t openerBefore(const Tokens& tokens, std::size_t index)
        {
            int closed = 0;
            for (std::size_t i = index; i-- > 0;)
            {
                if (closes(typeAt(tokens, i))) ++closed;
                else if (opens(typeAt(tokens, i)) && closed-- == 0) return i;
            }
            return kNoToken;
        }

        // The first token from `index` on that ends what is there: a `;`, or
        // the bracket that closes one before `index`.
        std::size_t endFrom(const Tokens& tokens, std::size_t index)
        {
            int open = 0;
            for (std::size_t i = index; i < tokens.size(); ++i)
            {
                const TT type = typeAt(tokens, i);
                if (opens(type)) ++open;
                else if (closes(type) && open-- == 0) return i;
                else if (type == TT::SEMICOLON && open == 0) return i;
            }
            return allOf(tokens).last;
        }

        // The bracket that closes the one at `open`.
        std::size_t closerOf(const Tokens& tokens, std::size_t open)
        {
            int depth = 0;
            for (std::size_t i = open; i < tokens.size(); ++i)
            {
                if (opens(typeAt(tokens, i))) ++depth;
                else if (closes(typeAt(tokens, i)) && --depth == 0) return i;
            }
            return allOf(tokens).last;
        }

        std::size_t endOfLambda(const Tokens& tokens, std::size_t arrow)
        {
            return typeAt(tokens, arrow + 1) == TT::LBRACE ? closerOf(tokens, arrow + 1) : endFrom(tokens, arrow + 1);
        }

        // Where the body behind the `)` at `close` ends: of a function also
        // behind `: type`, of a constructor behind `: super(...)`. kNoToken
        // when no body follows.
        std::size_t endOfBody(const Tokens& tokens, std::size_t close)
        {
            if (typeAt(tokens, close + 1) == TT::LBRACE) return closerOf(tokens, close + 1);
            if (typeAt(tokens, close + 1) != TT::COLON) return kNoToken;
            int open = 0;
            for (std::size_t i = close + 2; i < tokens.size(); ++i)
            {
                const TT type = typeAt(tokens, i);
                if (open == 0 && type == TT::LBRACE) return closerOf(tokens, i);
                if (open == 0 && type == TT::SEMICOLON) return i;
                if (opens(type)) ++open;
                else if (closes(type) && open-- == 0) return kNoToken;
            }
            return kNoToken;
        }

        // The first token of the statement or declaration whose bracket is at `open`.
        std::size_t headOf(const Tokens& tokens, std::size_t open)
        {
            for (std::size_t i = open; i-- > 0;)
            {
                const TT type = typeAt(tokens, i);
                if (type == TT::SEMICOLON || type == TT::LBRACE || type == TT::RBRACE) return i + 1;
            }
            return 0;
        }

        bool isTypeBody(const Tokens& tokens, std::size_t open)
        {
            if (typeAt(tokens, open) != TT::LBRACE) return false;
            for (std::size_t i = headOf(tokens, open); i < open; ++i)
            {
                if (typeAt(tokens, i) == TT::CLASS || typeAt(tokens, i) == TT::INTERFACE) return true;
            }
            return false;
        }
    }

    TokenRange scopeOfVariable(const Tokens& tokens, std::size_t token)
    {
        // `x -> x + 1`, and `case Dog x -> ...`.
        if (typeAt(tokens, token + 1) == TT::ARROW) return {token, endOfLambda(tokens, token + 1)};
        for (std::size_t open = openerBefore(tokens, token); open != kNoToken; open = openerBefore(tokens, open))
        {
            const std::size_t close = closerOf(tokens, open);
            if (typeAt(tokens, open) == TT::LBRACE) return {open, close};
            if (typeAt(tokens, open) != TT::LPAREN) continue;
            if (typeAt(tokens, close + 1) == TT::ARROW) return {open, endOfLambda(tokens, close + 1)};
            // A loop without braces, or the arguments of a call: the block around it.
            if (const std::size_t end = endOfBody(tokens, close); end != kNoToken) return {open, end};
        }
        return allOf(tokens);
    }

    TokenRange callableAround(const Tokens& tokens, std::size_t token)
    {
        TokenRange around = allOf(tokens);
        for (std::size_t open = openerBefore(tokens, token); open != kNoToken; open = openerBefore(tokens, open))
        {
            if (isTypeBody(tokens, open)) break;
            around = {headOf(tokens, open), closerOf(tokens, open)};
        }
        return around;
    }

    std::size_t declarationEnd(const Tokens& tokens, std::size_t token)
    {
        int braces = 0;
        for (std::size_t i = token; i < tokens.size(); ++i)
        {
            if (typeAt(tokens, i) == TT::LBRACE) ++braces;
            if (typeAt(tokens, i) == TT::RBRACE && --braces <= 0) return i;
            if (typeAt(tokens, i) == TT::SEMICOLON && braces == 0) return i;
        }
        return tokens.size();
    }

    bool isConstructorParameter(const Tokens& tokens, std::size_t token)
    {
        const std::size_t open = openerBefore(tokens, token);
        if (open == kNoToken || open == 0 || typeAt(tokens, open - 1) != TT::CONSTRUCTOR) return false;
        return typeAt(tokens, token + 1) == TT::COMMA || typeAt(tokens, token + 1) == TT::RPAREN;
    }
}
