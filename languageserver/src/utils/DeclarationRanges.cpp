#include "DeclarationRanges.hpp"

#include <algorithm>

#include "../../../mType/token/TokenType.hpp"

namespace mtype::lsp::utils {

namespace {

using TT = token::TokenType;

// LSP positions are 0-based; SourceLocation is 1-based. Centralize so
// drift between handlers never bites us.
Position fromLoc(const errors::SourceLocation& loc) {
    Position p;
    p.line = std::max(0, loc.getLine() - 1);
    p.character = std::max(0, loc.getColumn() - 1);
    return p;
}

Position endOf(const token::Token& tok) {
    Position end = fromLoc(tok.location);
    end.character += static_cast<int>(tok.length);
    return end;
}

// `;` and `}` are one character, whatever length the lexer gave them.
Position behind(const token::Token& tok) {
    Position end = fromLoc(tok.location);
    end.character += 1;
    return end;
}

} // namespace

DeclarationRanges::DeclarationRanges(const std::string& content,
                                     const std::vector<token::Token>& tokens)
    : tokens_(tokens), offsets_(content) {}

DeclarationRanges::Ranges DeclarationRanges::of(const errors::SourceLocation& loc,
                                                const std::string& name) const {
    Ranges ranges;
    ranges.name = nameRange(loc, name);
    ranges.whole = declRange(loc, ranges.name);
    return ranges;
}

// The lexer drops comments entirely and emits string literals as
// STRING_LITERAL (not IDENTIFIER), so neither can produce a false
// positive, as a substring scan of the raw source could. The token can be
// missing for a stale AST after a destructive edit.
Range DeclarationRanges::nameRange(const errors::SourceLocation& loc,
                                   const std::string& name) const {
    Range r;
    r.start = fromLoc(loc);
    r.end = r.start;
    if (name.empty()) return r;

    const bool wantConstructor = (name == "constructor");
    for (std::size_t i = tokenIndexAt(loc); i < tokens_.size(); ++i) {
        const auto& tok = tokens_[i];
        const bool found = wantConstructor
            ? tok.type == TT::CONSTRUCTOR
            : tok.type == TT::IDENTIFIER && tok.length == name.size() && offsets_.text(tok) == name;
        if (!found) continue;
        r.start = fromLoc(tok.location);
        r.end = endOf(tok);
        return r;
    }
    return r;
}

// Lexer emits strings/comments as whole tokens, so this is safe against
// `}` characters inside literals.
Range DeclarationRanges::declRange(const errors::SourceLocation& loc, const Range& name) const {
    Range r;
    r.start = fromLoc(loc);
    // On the name's line, so the range stays visually localized.
    r.end = name.end;
    r.end.character = std::max(name.end.character, offsets_.endOfLine(name.end.line).character);

    const auto begin = tokens_.begin() + static_cast<std::ptrdiff_t>(tokenIndexAt(loc));
    const auto end = std::find_if(begin, tokens_.end(), [](const token::Token& tok) {
        return tok.type == TT::LBRACE || tok.type == TT::SEMICOLON;
    });
    if (end == tokens_.end()) return r;
    if (end->type == TT::SEMICOLON) {
        r.end = behind(*end);
        return r;
    }
    const std::size_t close = closingBrace(static_cast<std::size_t>(end - tokens_.begin()));
    r.end = close < tokens_.size() ? behind(tokens_[close]) : endOf(tokens_.back());
    return r;
}

std::size_t DeclarationRanges::tokenIndexAt(const errors::SourceLocation& loc) const {
    const auto isBefore = [&loc](const token::Token& tok) {
        const int line = tok.location.getLine();
        return line < loc.getLine() || (line == loc.getLine() && tok.location.getColumn() < loc.getColumn());
    };
    return static_cast<std::size_t>(
        std::partition_point(tokens_.begin(), tokens_.end(), isBefore) - tokens_.begin());
}

std::size_t DeclarationRanges::closingBrace(std::size_t open) const {
    int depth = 0;
    for (std::size_t i = open; i < tokens_.size(); ++i) {
        if (tokens_[i].type == TT::LBRACE) depth++;
        else if (tokens_[i].type == TT::RBRACE && --depth == 0) return i;
    }
    return tokens_.size();
}

} // namespace mtype::lsp::utils
