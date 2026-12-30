#pragma once

#include <optional>
#include <string>
#include <vector>

#include "../../../mType/diagnostics/Diagnostic.hpp"
#include "../../../mType/token/Token.hpp"

namespace mtype::lsp::analysis {

/**
 * MYT-535 — the token list of a text that may not lex.
 *
 * The parser keeps only a short lookahead, so token-based features lex the
 * content a second time. A lexer error (a stray or mismatched bracket, an
 * unexpected character such as `'`, an unterminated string) is sticky: the
 * lexer throws without advancing, so there is nothing to resume. The tokens
 * read before it are kept; they have no trailing END, which is how a caller
 * tells a partial list from a full one.
 */
struct LexedTokens {
    std::vector<token::Token> tokens;
    std::optional<::diagnostics::Diagnostic> error;  // set when lexing stopped early
};

// Never throws. Stateless, so safe on the workspace indexer's threads.
// The tokens' stringValue views die with the lexer when this returns: read
// a token's text from `content` (utils::TokenOffsets), not from the token.
LexedTokens lexBestEffort(const std::string& uri, const std::string& content);

// Appends `diagnostic` unless `diagnostics` already holds the same report:
// the same code, message and primary start (file, line, column). The parse
// and the token pass lex the same text, so the first lexer error they meet
// is the same report; the same message at another place is not.
void appendUnlessReported(std::vector<::diagnostics::Diagnostic>& diagnostics,
                          ::diagnostics::Diagnostic diagnostic);

} // namespace mtype::lsp::analysis
