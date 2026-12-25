#pragma once

#include <string>

#include "../DocumentManager.hpp"
#include "../../../mType/token/Token.hpp"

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
}
