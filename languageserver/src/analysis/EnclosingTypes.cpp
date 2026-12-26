#include "EnclosingTypes.hpp"

#include <algorithm>
#include <iterator>
#include <utility>

namespace mtype::lsp::analysis
{
    using token::TokenType;

    EnclosingTypes::EnclosingTypes(const std::vector<token::Token>& tokens, const utils::TokenOffsets& offsets)
        : stretches_{{0, ""}}
    {
        std::vector<std::string> around;  // of each open `{`: the type outside of it
        std::string pending;              // a type whose body hasn't opened yet
        bool expectName = false;
        for (std::size_t i = 0; i < tokens.size(); ++i) {
            switch (tokens[i].type) {
                case TokenType::CLASS:
                case TokenType::INTERFACE: expectName = true; break;
                case TokenType::IDENTIFIER:
                    if (expectName) pending = offsets.text(tokens[i]);
                    expectName = false;
                    break;
                case TokenType::LBRACE:
                    around.push_back(stretches_.back().type);
                    if (!pending.empty()) stretches_.push_back({i + 1, std::exchange(pending, "")});
                    break;
                case TokenType::RBRACE:
                    if (around.empty()) break;
                    if (around.back() != stretches_.back().type) stretches_.push_back({i + 1, around.back()});
                    around.pop_back();
                    break;
                case TokenType::SEMICOLON: pending.clear(); expectName = false; break;
                default: break;
            }
        }
    }

    const std::string& EnclosingTypes::at(std::size_t index) const
    {
        const auto next = std::upper_bound(stretches_.begin(), stretches_.end(), index,
                                           [](std::size_t token, const Stretch& stretch) { return token < stretch.first; });
        return std::prev(next)->type;
    }
}
