#include "TokenScopes.hpp"

#include "DeclarationAtCursor.hpp"

namespace mtype::lsp::analysis
{
    using TT = token::TokenType;

    namespace
    {
        bool opens(TT type) { return type == TT::LPAREN || type == TT::LBRACKET || type == TT::LBRACE; }
        bool closes(TT type) { return type == TT::RPAREN || type == TT::RBRACKET || type == TT::RBRACE; }
    }

    TokenScopes::TokenScopes(const std::vector<token::Token>& tokens)
        : tokens_(tokens), openers_(tokens.size(), kNoToken), closers_(tokens.size(), kNoToken)
    {
        std::vector<std::size_t> open;
        for (std::size_t i = 0; i < tokens.size(); ++i)
        {
            openers_[i] = open.empty() ? kNoToken : open.back();
            if (opens(tokens[i].type)) open.push_back(i);
            if (!closes(tokens[i].type) || open.empty()) continue;
            closers_[open.back()] = i;
            open.pop_back();
        }
    }

    TT TokenScopes::typeAt(std::size_t index) const
    {
        return index < tokens_.size() ? tokens_[index].type : TT::END;
    }

    TokenRange TokenScopes::all() const { return {0, tokens_.empty() ? 0 : tokens_.size() - 1}; }

    std::size_t TokenScopes::openerAround(std::size_t token) const
    {
        return token < openers_.size() ? openers_[token] : kNoToken;
    }

    // The last token for a bracket that nothing closes.
    std::size_t TokenScopes::closerOf(std::size_t open) const
    {
        return open < closers_.size() && closers_[open] != kNoToken ? closers_[open] : all().last;
    }

    // The first token from `index` on that ends what is there: a `;`, or
    // the bracket that closes one before `index`.
    std::size_t TokenScopes::endFrom(std::size_t index) const
    {
        for (std::size_t i = index; i < tokens_.size(); ++i)
        {
            const TT type = typeAt(i);
            if (opens(type)) i = closerOf(i);
            else if (closes(type) || type == TT::SEMICOLON) return i;
        }
        return all().last;
    }

    std::size_t TokenScopes::endOfLambda(std::size_t arrow) const
    {
        return typeAt(arrow + 1) == TT::LBRACE ? closerOf(arrow + 1) : endFrom(arrow + 1);
    }

    // Where the body behind the `)` at `close` ends: of a function also
    // behind `: type`, of a constructor behind `: super(...)`. kNoToken
    // when no body follows.
    std::size_t TokenScopes::endOfBody(std::size_t close) const
    {
        if (typeAt(close + 1) == TT::LBRACE) return closerOf(close + 1);
        if (typeAt(close + 1) != TT::COLON) return kNoToken;
        for (std::size_t i = close + 2; i < tokens_.size(); ++i)
        {
            const TT type = typeAt(i);
            if (type == TT::LBRACE) return closerOf(i);
            if (type == TT::SEMICOLON) return i;
            if (closes(type)) return kNoToken;
            if (opens(type)) i = closerOf(i);
        }
        return kNoToken;
    }

    // The first token of the statement or declaration whose bracket is at `open`.
    std::size_t TokenScopes::headOf(std::size_t open) const
    {
        for (std::size_t i = open; i-- > 0;)
        {
            const TT type = typeAt(i);
            if (type == TT::SEMICOLON || type == TT::LBRACE || type == TT::RBRACE) return i + 1;
        }
        return 0;
    }

    bool TokenScopes::isTypeBody(std::size_t open) const
    {
        if (typeAt(open) != TT::LBRACE) return false;
        for (std::size_t i = headOf(open); i < open; ++i)
        {
            if (typeAt(i) == TT::CLASS || typeAt(i) == TT::INTERFACE) return true;
        }
        return false;
    }

    TokenRange TokenScopes::ofVariable(std::size_t token) const
    {
        // `x -> x + 1`, and `case Dog x -> ...`.
        if (typeAt(token + 1) == TT::ARROW) return {token, endOfLambda(token + 1)};
        for (std::size_t open = openerAround(token); open != kNoToken; open = openerAround(open))
        {
            const std::size_t close = closerOf(open);
            if (typeAt(open) == TT::LBRACE) return {open, close};
            if (typeAt(open) != TT::LPAREN) continue;
            if (typeAt(close + 1) == TT::ARROW) return {open, endOfLambda(close + 1)};
            // A loop without braces, or the arguments of a call: the block around it.
            if (const std::size_t end = endOfBody(close); end != kNoToken) return {open, end};
        }
        return all();
    }

    TokenRange TokenScopes::callableAround(std::size_t token) const
    {
        TokenRange around = all();
        for (std::size_t open = openerAround(token); open != kNoToken; open = openerAround(open))
        {
            if (isTypeBody(open)) break;
            around = {headOf(open), closerOf(open)};
        }
        return around;
    }

    std::size_t TokenScopes::declarationEnd(std::size_t token) const
    {
        for (std::size_t i = token; i < tokens_.size(); ++i)
        {
            if (typeAt(i) == TT::LBRACE) return closerOf(i);
            if (typeAt(i) == TT::RBRACE || typeAt(i) == TT::SEMICOLON) return i;
        }
        return tokens_.size();
    }

    bool TokenScopes::isConstructorParameter(std::size_t token) const
    {
        const std::size_t open = openerAround(token);
        if (open == kNoToken || open == 0 || typeAt(open - 1) != TT::CONSTRUCTOR) return false;
        return typeAt(token + 1) == TT::COMMA || typeAt(token + 1) == TT::RPAREN;
    }
}
