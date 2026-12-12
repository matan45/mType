#include "CallSiteScanner.hpp"

#include "BestEffortLexer.hpp"
#include "DeclarationAtCursor.hpp"
#include "../utils/TokenOffsets.hpp"

#include "../../../mType/diagnostics/SourceFileCache.hpp"
#include "../../../mType/token/TokenType.hpp"

#include <cctype>
#include <cstddef>
#include <unordered_map>

namespace mtype::lsp::analysis
{
    namespace
    {
        using token::Token;
        using token::TokenType;

        // Never a real document URI or path, so the SourceFileCache entry the
        // Lexer publishes can't clobber an open document's snippet source.
        constexpr const char* kScratchPath = "<mtype-lsp-signature-help>";
        constexpr std::size_t kNone = static_cast<std::size_t>(-1);
        constexpr int kMaxReceiverTokens = 256;
        static_assert(kNone == utils::TokenOffsets::npos, "one 'no offset' value");

        // Byte offset of a 0-based (line, character), clamped to that line's end.
        std::size_t offsetAt(const std::string& content, int line, int character)
        {
            std::size_t pos = 0;
            for (int l = 0; l < line; ++l) {
                const std::size_t nl = content.find('\n', pos);
                if (nl == std::string::npos) return content.size();
                pos = nl + 1;
            }
            std::size_t lineEnd = content.find('\n', pos);
            if (lineEnd == std::string::npos) lineEnd = content.size();
            const std::size_t want = pos + static_cast<std::size_t>(character < 0 ? 0 : character);
            return want < lineEnd ? want : lineEnd;
        }

        bool isTypeArgumentToken(TokenType t)
        {
            switch (t) {
                case TokenType::IDENTIFIER: case TokenType::INT: case TokenType::FLOAT:
                case TokenType::BOOL: case TokenType::STRING_TYPE: case TokenType::VOID:
                case TokenType::COMMA: case TokenType::DOT: case TokenType::LBRACKET:
                case TokenType::RBRACKET: case TokenType::QUESTION:
                    return true;
                default:
                    return false;
            }
        }

        // A closed type-argument list is followed by these (ExpressionParser's
        // lookahead takes `(`; `[`, `)` and `::` cover `new X<T>[`, casts and
        // `X<T>::m`). Anything else after a closed `<...>` is a comparison.
        bool followsTypeArguments(TokenType t)
        {
            return t == TokenType::LPAREN || t == TokenType::LBRACKET
                || t == TokenType::RPAREN || t == TokenType::SCOPE;
        }

        enum class FrameKind { Paren, Bracket, Brace, Interp };

        struct Frame
        {
            FrameKind kind;
            int commas = 0;
            std::optional<CallSite> call;  // set for a call's argument list
            bool typed = false;            // a token since the opener or the last top-level comma
        };

        class Scanner
        {
        public:
            Scanner(const std::vector<Token>& tokens, const std::string& text)
                : tokens_(tokens), offsets_(text) {}

            std::optional<CallSite> run();

        private:
            void step(std::size_t& i);
            void popThrough(FrameKind kind);
            void popAbove(FrameKind kind);
            void endStatement();
            std::size_t typeArgumentsEnd(std::size_t lt) const;
            std::optional<CallSite> classify(std::size_t lparen) const;
            std::optional<CallSite> classifyName(std::size_t nameIdx) const;
            std::size_t receiverStart(std::size_t last) const;
            std::size_t elementStart(std::size_t last) const;
            std::size_t matchingOpen(std::size_t close) const;
            std::string word(std::size_t i) const;
            std::string slice(std::size_t first, std::size_t last) const;

            const std::vector<Token>& tokens_;
            utils::TokenOffsets offsets_;
            std::vector<Frame> frames_;
            // Closing `>` / `>>` of a type-argument list -> the `<` that opened it.
            std::unordered_map<std::size_t, std::size_t> typeArgOpen_;
        };

        std::optional<CallSite> Scanner::run()
        {
            for (std::size_t i = 0; i < tokens_.size(); ++i) step(i);
            for (auto it = frames_.rbegin(); it != frames_.rend(); ++it) {
                if (it->kind == FrameKind::Brace) return std::nullopt;  // inside a block, not an argument
                if (it->kind == FrameKind::Paren && it->call) {
                    CallSite site = *it->call;
                    site.activeParameter = it->commas;
                    site.argumentTyped = it->typed;
                    return site;
                }
            }
            return std::nullopt;
        }

        void Scanner::step(std::size_t& i)
        {
            // Any token but a separating comma is part of the current argument
            // (an opener too: `f(g(` has started f's first argument).
            const bool separator = tokens_[i].type == TokenType::COMMA && !frames_.empty()
                && frames_.back().kind == FrameKind::Paren;
            if (!frames_.empty() && !separator) frames_.back().typed = true;
            switch (tokens_[i].type) {
                case TokenType::LPAREN: frames_.push_back(Frame{FrameKind::Paren, 0, classify(i)}); break;
                case TokenType::RPAREN: popThrough(FrameKind::Paren); break;
                case TokenType::LBRACKET: frames_.push_back(Frame{FrameKind::Bracket}); break;
                case TokenType::RBRACKET: popThrough(FrameKind::Bracket); break;
                case TokenType::LBRACE: frames_.push_back(Frame{FrameKind::Brace}); break;
                case TokenType::RBRACE: popThrough(FrameKind::Brace); break;
                case TokenType::INTERP_STRING_BEGIN: frames_.push_back(Frame{FrameKind::Interp}); break;
                case TokenType::INTERP_STRING_MIDDLE: popAbove(FrameKind::Interp); break;
                case TokenType::INTERP_STRING_END: popThrough(FrameKind::Interp); break;
                case TokenType::COMMA:
                    if (separator) {
                        ++frames_.back().commas;
                        frames_.back().typed = false;
                    }
                    break;
                case TokenType::SEMICOLON: endStatement(); break;
                case TokenType::LESS: {
                    // Type arguments carry no argument commas: skip them whole.
                    const std::size_t end = typeArgumentsEnd(i);
                    if (end == kNone) break;
                    if (end < tokens_.size()) typeArgOpen_[end] = i;
                    i = end;
                    break;
                }
                default: break;
            }
        }

        // Closes the innermost `kind` frame and everything opened inside it. A
        // `)` / `]` never reaches past an open block: inside `foo(() -> { ... })`
        // the `)` of a `for (...)` header, whose `(` a `;` already dropped, must
        // not close foo's argument list.
        void Scanner::popThrough(FrameKind kind)
        {
            for (std::size_t k = frames_.size(); k-- > 0;) {
                if (frames_[k].kind == kind) {
                    frames_.resize(k);
                    return;
                }
                if (frames_[k].kind == FrameKind::Brace) return;
            }
            // An unmatched closer: leave the frames alone.
        }

        void Scanner::popAbove(FrameKind kind)
        {
            for (std::size_t k = frames_.size(); k-- > 0;) {
                if (frames_[k].kind == kind) {
                    frames_.resize(k + 1);
                    return;
                }
            }
        }

        // `;` ends a statement, so a call left open before it is abandoned. In
        // a `for (init; cond; step)` header this drops the `for (` frame too,
        // which is harmless: a call in the header opens after the `;`, and the
        // header's `)` then finds no paren to close.
        void Scanner::endStatement()
        {
            while (!frames_.empty() && frames_.back().kind != FrameKind::Brace) frames_.pop_back();
        }

        // The `>` / `>>` closing the type arguments that `<` at `lt` opens;
        // tokens_.size() when they run unclosed to the caret; kNone when the
        // `<` is a comparison. Mirrors ExpressionParser's lookahead: only type
        // tokens inside, and a closed list must be followed by `(` (or `[`,
        // `)`, `::`). Unclosed at the caret, only `new X<` reads as type
        // arguments, so `f(a < b, |` and `f(MAX < n, |` still count commas.
        std::size_t Scanner::typeArgumentsEnd(std::size_t lt) const
        {
            if (lt == 0 || tokens_[lt - 1].type != TokenType::IDENTIFIER) return kNone;
            int depth = 1;
            for (std::size_t j = lt + 1; j < tokens_.size(); ++j) {
                const TokenType t = tokens_[j].type;
                if (t == TokenType::LESS) ++depth;
                else if (t == TokenType::GREATER) --depth;
                else if (t == TokenType::RIGHT_SHIFT) depth -= 2;
                else if (!isTypeArgumentToken(t)) return kNone;
                if (depth < 0) return kNone;
                if (depth == 0) {
                    if (j + 1 == tokens_.size()) return j;
                    return followsTypeArguments(tokens_[j + 1].type) ? j : kNone;
                }
            }
            const bool afterNew = lt >= 2 && tokens_[lt - 2].type == TokenType::NEW;
            return afterNew ? tokens_.size() : kNone;
        }

        std::optional<CallSite> Scanner::classify(std::size_t lparen) const
        {
            if (lparen == 0) return std::nullopt;
            std::size_t nameIdx = lparen - 1;
            // `f<T>(` / `new Box<Int>(`: the name is before the type arguments.
            if (auto it = typeArgOpen_.find(nameIdx); it != typeArgOpen_.end()) {
                if (it->second == 0) return std::nullopt;
                nameIdx = it->second - 1;
            }
            if (tokens_[nameIdx].type == TokenType::SUPER) {
                CallSite site;
                site.kind = CalleeKind::SuperConstructor;
                return site;
            }
            if (tokens_[nameIdx].type != TokenType::IDENTIFIER) return std::nullopt;  // if (, (a + b), ...
            return classifyName(nameIdx);
        }

        std::optional<CallSite> Scanner::classifyName(std::size_t nameIdx) const
        {
            // A declaration's parameter list: `function f(`, `function <R> map(`.
            if (functionKeywordBefore(tokens_, nameIdx) != kNoToken) return std::nullopt;
            CallSite site;
            site.name = word(nameIdx);
            const TokenType before = nameIdx > 0 ? tokens_[nameIdx - 1].type : TokenType::END;
            switch (before) {
                case TokenType::AT:  // an annotation's arguments
                    return std::nullopt;
                case TokenType::NEW:
                    site.kind = CalleeKind::Constructor;
                    return site;
                case TokenType::DOT:
                case TokenType::QUESTION_DOT:
                    site.kind = CalleeKind::Method;
                    if (nameIdx >= 2) {
                        const std::size_t start = receiverStart(nameIdx - 2);
                        if (start != kNone) site.receiverText = slice(start, nameIdx - 2);
                    }
                    return site;
                case TokenType::SCOPE:
                    site.kind = CalleeKind::StaticMethod;
                    if (nameIdx >= 2 && tokens_[nameIdx - 2].type == TokenType::IDENTIFIER) {
                        site.receiverText = word(nameIdx - 2);
                    }
                    return site;
                default:
                    break;
            }
            if (site.name == "this") {
                site.kind = CalleeKind::ThisConstructor;
                site.name.clear();
            }
            return site;
        }

        // The first token of the receiver expression whose last token is
        // `last`: a postfix chain such as `a.b()[0].c` or `new Foo()`.
        std::size_t Scanner::receiverStart(std::size_t last) const
        {
            std::size_t k = last;
            for (int guard = 0; guard < kMaxReceiverTokens; ++guard) {
                k = elementStart(k);
                if (k == kNone) return kNone;
                if (k >= 2) {
                    const TokenType link = tokens_[k - 1].type;
                    if (link == TokenType::DOT || link == TokenType::QUESTION_DOT || link == TokenType::SCOPE) {
                        k -= 2;
                        continue;
                    }
                }
                if (k >= 1 && tokens_[k - 1].type == TokenType::NEW) return k - 1;
                return k;
            }
            return kNone;
        }

        // The first token of one chain element ending at `last`: a name, a
        // literal, `name(...)` / `name<T>(...)`, `(...)`, or `x[...]`.
        std::size_t Scanner::elementStart(std::size_t last) const
        {
            std::size_t k = last;
            for (int guard = 0; guard < kMaxReceiverTokens; ++guard) {
                const TokenType t = tokens_[k].type;
                if (t == TokenType::RBRACKET) {
                    const std::size_t open = matchingOpen(k);
                    if (open == kNone || open == 0) return kNone;
                    k = open - 1;  // the indexed expression
                    continue;
                }
                if (t == TokenType::RPAREN) {
                    const std::size_t open = matchingOpen(k);
                    if (open == kNone) return kNone;
                    if (open == 0) return open;
                    std::size_t callee = open - 1;
                    if (auto it = typeArgOpen_.find(callee); it != typeArgOpen_.end() && it->second > 0) {
                        callee = it->second - 1;
                    }
                    const TokenType ct = tokens_[callee].type;
                    return ct == TokenType::IDENTIFIER || ct == TokenType::SUPER ? callee : open;
                }
                const bool simple = t == TokenType::IDENTIFIER || t == TokenType::SUPER
                    || t == TokenType::STRING_LITERAL || t == TokenType::INT_NUMBER
                    || t == TokenType::FLOAT_NUMBER;
                return simple ? k : kNone;
            }
            return kNone;
        }

        std::size_t Scanner::matchingOpen(std::size_t close) const
        {
            const TokenType closeType = tokens_[close].type;
            const TokenType openType = closeType == TokenType::RPAREN ? TokenType::LPAREN : TokenType::LBRACKET;
            int depth = 0;
            for (std::size_t k = close + 1; k-- > 0;) {
                if (tokens_[k].type == closeType) ++depth;
                else if (tokens_[k].type == openType && --depth == 0) return k;
            }
            return kNone;
        }

        std::string Scanner::word(std::size_t i) const
        {
            return offsets_.text(tokens_[i]);
        }

        // Source text from the start of token `first` to the end of `last`
        // (a string literal's raw extent, escapes included).
        std::string Scanner::slice(std::size_t first, std::size_t last) const
        {
            return offsets_.slice(offsets_.start(tokens_[first]), offsets_.end(tokens_[last]));
        }
    }

    std::optional<CallSite> findCallSiteInTokens(const std::vector<token::Token>& tokens, const std::string& text)
    {
        return Scanner(tokens, text).run();
    }

    std::optional<CallSite> findCallSite(const std::string& content, int line, int character)
    {
        std::string text = content.substr(0, offsetAt(content, line, character));
        LexedTokens lexed;
        // A lexer error is sticky (BestEffortLexer): the tokens stop there. One
        // on an earlier line, such as an unfinished call above the caret's
        // function closed by `}`, would hide every call after it, so lexing
        // starts again on the line after the error. One on the caret's own
        // line (an open string being typed) keeps the tokens before it.
        constexpr int kMaxRestarts = 16;
        for (int attempt = 0; attempt <= kMaxRestarts; ++attempt) {
            lexed = lexBestEffort(kScratchPath, text);
            diagnostics::SourceFileCache::instance().invalidate(kScratchPath);
            if (!lexed.error || attempt == kMaxRestarts) break;
            const int errorLine = lexed.error->primarySpan.start.getLine();  // 1-based
            const std::size_t restart = errorLine >= 1 ? offsetAt(text, errorLine, 0) : std::string::npos;
            if (restart == std::string::npos || restart >= text.size() || restart == 0) break;
            const std::size_t nl = text.rfind('\n', restart - 1);
            if (nl == std::string::npos || nl + 1 != restart) break;  // the error is on the last line
            text.erase(0, restart);
        }
        if (!lexed.tokens.empty() && lexed.tokens.back().type == TokenType::END) lexed.tokens.pop_back();
        return findCallSiteInTokens(lexed.tokens, text);
    }
}
