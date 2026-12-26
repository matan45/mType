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

    // For the variable that `token` declares: the block around it, or the head
    // and body of its function, loop, catch or lambda.
    TokenRange scopeOfVariable(const std::vector<token::Token>& tokens, std::size_t token);

    // The function, method or constructor around `token`, with its head. In
    // top-level code the outermost statement, or all tokens.
    TokenRange callableAround(const std::vector<token::Token>& tokens, std::size_t token);

    // Where the class, interface or function with `token` in its head ends:
    // its `}`, or its `;` without a body.
    std::size_t declarationEnd(const std::vector<token::Token>& tokens, std::size_t token);

    // Whether `token` is the name of a parameter of a constructor.
    bool isConstructorParameter(const std::vector<token::Token>& tokens, std::size_t token);
}
