#pragma once

#include "../../../mType/token/Token.hpp"

#include <cstddef>
#include <vector>

namespace mtype::lsp::analysis
{
    // Tokens from the first one to the last one, both included.
    struct TokenRange
    {
        std::size_t first = 0;
        std::size_t last = 0;

        bool holds(std::size_t token) const { return first <= token && token <= last; }
    };

    // MYT-756 — how far a name reaches, read from the brackets of a text that
    // parsed. Each range has at least all places where the name is visible.
    // Pairs the brackets once: one object answers for all tokens of a document.
    class TokenScopes
    {
    public:
        // Borrows `tokens`.
        explicit TokenScopes(const std::vector<token::Token>& tokens);

        // For the variable that `token` declares: the block around it, or the
        // head and body of its function, loop, catch or lambda.
        TokenRange ofVariable(std::size_t token) const;

        // The function, method or constructor around `token`, with its head. In
        // top-level code the outermost statement, or all tokens.
        TokenRange callableAround(std::size_t token) const;

        // Where the class, interface or function with `token` in its head ends:
        // its `}`, or its `;` without a body.
        std::size_t declarationEnd(std::size_t token) const;

        // Whether `token` is the name of a parameter of a constructor.
        bool isConstructorParameter(std::size_t token) const;

        // The innermost bracket around `token`, itself left out; kNoToken for none.
        std::size_t openerAround(std::size_t token) const;

    private:
        token::TokenType typeAt(std::size_t index) const;
        TokenRange all() const;
        std::size_t closerOf(std::size_t open) const;
        std::size_t endFrom(std::size_t index) const;
        std::size_t endOfLambda(std::size_t arrow) const;
        std::size_t endOfBody(std::size_t close) const;
        std::size_t headOf(std::size_t open) const;
        bool isTypeBody(std::size_t open) const;

        const std::vector<token::Token>& tokens_;
        std::vector<std::size_t> openers_;  // of each token: the innermost bracket around it
        std::vector<std::size_t> closers_;  // of each bracket that opens: the one that closes it
    };
}
