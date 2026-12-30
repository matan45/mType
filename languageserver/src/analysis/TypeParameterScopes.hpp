#pragma once

#include "TokenScopes.hpp"

#include <cstddef>
#include <functional>
#include <vector>

namespace mtype::lsp::analysis
{
    // MYT-756 — the type parameters with one name that a document declares, and
    // how far each reaches: `T` in `class Box<T> {}` and `function <T> f(T a)`.
    class TypeParameterScopes
    {
    public:
        // `isName` tells whether the token at an index is that name.
        TypeParameterScopes(const std::vector<token::Token>& tokens, const TokenScopes& scopes,
                            const std::function<bool(std::size_t)>& isName);

        // The token that declares the type parameter which the name means at
        // `token`; kNoToken where it means none.
        std::size_t declarationFor(std::size_t token) const;

    private:
        struct Scope
        {
            TokenRange range;
            std::size_t declaration = 0;  // token
            std::size_t around = 0;       // index of the scope around this one, or kNoToken
        };
        void add(TokenRange range, std::size_t declaration);
        // From `scope` outwards the first one that reaches `token`.
        std::size_t reaching(std::size_t scope, std::size_t token) const;

        std::vector<Scope> scopes_;  // in the order of the text
    };
}
