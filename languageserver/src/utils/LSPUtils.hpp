#pragma once

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <string>

#include "../DocumentManager.hpp"
#include "../../../mType/token/Token.hpp"
#include "../../../mType/token/TokenType.hpp"

namespace mtype::lsp::utils
{
    // The source text of one of the document's tokens ("" when it can't be
    // located). Token::stringValue is no substitute: it views the buffer of
    // a lexer that is gone by the time a handler runs. MYT-756 — the
    // document keeps its line starts, so a loop over all names stays linear.
    inline std::string tokenText(const Document* doc, const token::Token& tok)
    {
        if (!doc || !doc->tokenOffsets) return {};
        return doc->tokenOffsets->text(tok);
    }

    // Whether the token is the identifier `name`.
    inline bool isNamed(const Document& doc, const token::Token& tok, const std::string& name)
    {
        // The length first: it takes no copy of the text.
        return tok.type == token::TokenType::IDENTIFIER && tok.length == name.size() && tokenText(&doc, tok) == name;
    }

    // Calls `visit(start, word)` for each run of letters, digits and `_` in
    // the line. To look for many names at once: one regex for all of them
    // tries each name at each place.
    template <typename Visit>
    void forEachWord(const std::string& line, Visit visit)
    {
        const auto isWord = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; };
        for (std::size_t start = 0; start < line.size(); ++start) {
            if (!isWord(line[start])) continue;
            const auto behind = std::find_if_not(line.begin() + static_cast<std::ptrdiff_t>(start), line.end(), isWord);
            const std::size_t end = static_cast<std::size_t>(behind - line.begin());
            visit(start, line.substr(start, end - start));
            start = end;
        }
    }
}
