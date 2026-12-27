#pragma once

#include "../../../mType/token/Token.hpp"
#include "../utils/TokenOffsets.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace mtype::lsp::analysis
{
    // MYT-756 — which class or interface is around each token of a document,
    // read in one pass: one object answers for all of its tokens.
    class EnclosingTypes
    {
    public:
        // `offsets` are those of the text the tokens were lexed from. Keeps
        // nothing of either.
        EnclosingTypes(const std::vector<token::Token>& tokens, const utils::TokenOffsets& offsets);

        // The innermost type whose body holds the token at `index`; "" at top
        // level (or inside a function's body outside any type).
        const std::string& at(std::size_t index) const;

    private:
        // The tokens from `first` on, up to the next stretch.
        struct Stretch
        {
            std::size_t first = 0;
            std::string type;
        };
        std::vector<Stretch> stretches_;  // in the order of the text; the first one starts at 0
    };
}
