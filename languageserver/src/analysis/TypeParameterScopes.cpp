#include "TypeParameterScopes.hpp"

#include "DeclarationAtCursor.hpp"

#include <algorithm>

namespace mtype::lsp::analysis
{
    using TT = token::TokenType;

    // `<T, K extends Foo<K>>` of a class, an interface or a function.
    TypeParameterScopes::TypeParameterScopes(const std::vector<token::Token>& tokens, const TokenScopes& scopes,
                                             const std::function<bool(std::size_t)>& isName)
    {
        const auto typeBefore = [&tokens](std::size_t index, std::size_t distance) {
            return index >= distance ? tokens[index - distance].type : TT::END;
        };
        for (std::size_t i = 1; i < tokens.size(); ++i) {
            if (tokens[i].type != TT::LESS) continue;
            const TT before = typeBefore(i, 1);
            const TT keyword = typeBefore(i, 2);
            const bool ofType = before == TT::IDENTIFIER && (keyword == TT::CLASS || keyword == TT::INTERFACE);
            const bool ofFunction = before == TT::FUNCTION || (before == TT::ASYNC && keyword == TT::FUNCTION);
            if (!ofType && !ofFunction) continue;
            int depth = 0;
            for (std::size_t k = i; k < tokens.size(); ++k) {
                if (tokens[k].type == TT::LESS) ++depth;
                if (tokens[k].type == TT::GREATER) --depth;
                if (tokens[k].type == TT::RIGHT_SHIFT) depth -= 2;
                if (depth <= 0) break;
                const bool startsName = typeBefore(k, 1) == TT::COMMA || k == i + 1;
                if (depth == 1 && startsName && isName(k)) add({i, scopes.declarationEnd(k)}, k);
            }
        }
    }

    void TypeParameterScopes::add(TokenRange range, std::size_t declaration)
    {
        // The first one of `<T, T>` counts.
        if (!scopes_.empty() && scopes_.back().range.first == range.first) return;
        const std::size_t around = scopes_.empty() ? kNoToken : reaching(scopes_.size() - 1, range.first);
        scopes_.push_back({range, declaration, around});
    }

    std::size_t TypeParameterScopes::reaching(std::size_t scope, std::size_t token) const
    {
        while (scope != kNoToken && scopes_[scope].range.last < token) scope = scopes_[scope].around;
        return scope;
    }

    std::size_t TypeParameterScopes::declarationFor(std::size_t token) const
    {
        const auto behind = std::upper_bound(scopes_.begin(), scopes_.end(), token,
                                             [](std::size_t at, const Scope& scope) { return at < scope.range.first; });
        if (behind == scopes_.begin()) return kNoToken;
        // Those before it either end before `token` too or are around it.
        const std::size_t scope = reaching(static_cast<std::size_t>(behind - scopes_.begin()) - 1, token);
        return scope != kNoToken ? scopes_[scope].declaration : kNoToken;
    }
}
