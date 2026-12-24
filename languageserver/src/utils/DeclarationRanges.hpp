#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "LSPTypes.hpp"
#include "TokenOffsets.hpp"
#include "../../../mType/errors/SourceLocation.hpp"
#include "../../../mType/token/Token.hpp"

namespace mtype::lsp::utils
{
    // Declaration ranges recovered from a token list. The AST records only
    // where a declaration starts, so the name and the full extent come from
    // the tokens of the same content. Shared by the document outline
    // (DocumentSymbolHandler) and the workspace type graph (MYT-432) so both
    // report identical ranges. All ranges are 0-based LSP ranges. One object
    // serves a whole file.
    class DeclarationRanges
    {
    public:
        struct Ranges
        {
            Range name;  // the outline's `selectionRange`
            Range whole; // the outline's `range`
        };

        // Both must outlive the object.
        DeclarationRanges(const std::string& content, const std::vector<token::Token>& tokens);

        // The declaration of `name` at `loc`. "constructor" is the keyword.
        Ranges of(const errors::SourceLocation& loc, const std::string& name) const;

    private:
        // The first IDENTIFIER token equal to `name` at or after `loc`, the
        // CONSTRUCTOR keyword for "constructor". Falls back to a zero-width
        // range at `loc`.
        Range nameRange(const errors::SourceLocation& loc, const std::string& name) const;

        // From `loc` to the `;` that ends a signature-only declaration, or to
        // the `}` that closes its body. To the end of the name's line when
        // neither is found, and to the last token when the braces never
        // balance (source truncated mid-edit).
        Range declRange(const errors::SourceLocation& loc, const Range& name) const;

        // The first token at or after `loc`; the tokens are in source order.
        std::size_t tokenIndexAt(const errors::SourceLocation& loc) const;

        // The index of the `}` that closes the `{` at `open`, or tokens_.size().
        std::size_t closingBrace(std::size_t open) const;

        const std::vector<token::Token>& tokens_;
        TokenOffsets offsets_;
    };
}
