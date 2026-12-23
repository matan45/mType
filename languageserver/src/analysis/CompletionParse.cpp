#include "CompletionParse.hpp"

#include "AstPositionIndex.hpp"

#include "../utils/MemoryFileReader.hpp"

#include "../../../mType/ast/ASTNode.hpp"
#include "../../../mType/ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodCallNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../mType/ast/nodes/expressions/VariableNode.hpp"
#include "../../../mType/ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../mType/diagnostics/SourceFileCache.hpp"
#include "../../../mType/lexer/Lexer.hpp"
#include "../../../mType/parser/Parser.hpp"
#include "../../../mType/services/ImportManager.hpp"

#include <algorithm>
#include <cctype>

namespace mtype::lsp::analysis
{
    namespace
    {
        // The Lexer constructor publishes its input to the shared
        // SourceFileCache under the scratch path; drop it on every exit.
        struct ScratchCacheGuard
        {
            ScratchCacheGuard() = default;
            ScratchCacheGuard(const ScratchCacheGuard&) = delete;
            ScratchCacheGuard& operator=(const ScratchCacheGuard&) = delete;
            ~ScratchCacheGuard() { diagnostics::SourceFileCache::instance().invalidate(kCompletionScratchPath); }
        };

        std::unique_ptr<lexer::Lexer> scratchLexer(const std::string& text)
        {
            auto reader = std::make_unique<MemoryFileReader>();
            reader->setContent(kCompletionScratchPath, text);
            return std::make_unique<lexer::Lexer>(kCompletionScratchPath, std::move(reader));
        }

        // The whole text as a program, or null on any lexer/parser error.
        std::unique_ptr<ast::ASTNode> parseProgramText(const std::string& text)
        {
            ScratchCacheGuard guard;
            try {
                auto lexer = scratchLexer(text);
                parser::Parser parser(*lexer, std::make_unique<services::ImportManager>(),
                                      parser::ImportAliasMode::AsWritten);
                return parser.parseProgram();
            } catch (...) {
                return nullptr;
            }
        }

        bool isIdentifierChar(char c)
        {
            return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
        }

        // Bare / Semicolon / Call: the placeholder goes in at the caret, the
        // suffix after the rest of the identifier the caret sits in.
        std::string spliced(const std::string& text, std::size_t caret, const std::string& suffix)
        {
            std::size_t tailEnd = caret;
            while (tailEnd < text.size() && isIdentifierChar(text[tailEnd])) ++tailEnd;
            return text.substr(0, caret) + kCompletionPlaceholder + text.substr(caret, tailEnd - caret)
                + suffix + text.substr(tailEnd);
        }

        // The brackets still open at the end of `text`, outermost first;
        // nullopt if the text doesn't lex (an unterminated string or comment,
        // a stray closer).
        std::optional<std::vector<token::TokenType>> openBrackets(const std::string& text)
        {
            ScratchCacheGuard guard;
            std::vector<token::TokenType> open;
            try {
                auto lexer = scratchLexer(text);
                for (auto tok = lexer->getNextToken(); tok.type != token::TokenType::END;
                     tok = lexer->getNextToken()) {
                    switch (tok.type) {
                    case token::TokenType::LPAREN:
                    case token::TokenType::LBRACE:
                    case token::TokenType::LBRACKET:
                        open.push_back(tok.type);
                        break;
                    case token::TokenType::RPAREN:
                    case token::TokenType::RBRACE:
                    case token::TokenType::RBRACKET:
                        if (open.empty()) return std::nullopt;
                        open.pop_back();
                        break;
                    default:
                        break;
                    }
                }
            } catch (...) {
                return std::nullopt;
            }
            return open;
        }

        // Closes `open` innermost first. The placeholder is an expression, so
        // a `;` ends it before the first `}`; after a `}` the statement it
        // closed is complete, and a `)`/`]` reopens an expression (a lambda
        // block body inside a call) — never a stray `;` in a class body.
        // MYT-533 — LineCut's head ends at a line boundary, after a complete
        // statement or declaration, so it starts with no pending expression.
        std::string closersFor(const std::vector<token::TokenType>& open, bool pendingExpression = true)
        {
            std::string closers;
            for (auto it = open.rbegin(); it != open.rend(); ++it) {
                if (*it == token::TokenType::LBRACE) {
                    if (pendingExpression) closers += ';';
                    closers += '}';
                    pendingExpression = false;
                } else {
                    closers += (*it == token::TokenType::LPAREN) ? ')' : ']';
                    pendingExpression = true;
                }
            }
            if (pendingExpression) closers += ';';
            return closers;
        }

        std::optional<std::string> cutAndClosed(const std::string& text, std::size_t caret)
        {
            const std::string head = text.substr(0, caret);
            auto open = openBrackets(head);
            if (!open) return std::nullopt;
            return head + kCompletionPlaceholder + closersFor(*open);
        }

        std::optional<CompletionParseResult> tryVariant(const std::string& text, CompletionVariant variant)
        {
            auto program = parseProgramText(text);
            if (!program) return std::nullopt;
            CompletionParseResult result;
            result.variant = variant;
            result.roots.push_back(std::move(program));
            result.path = findPathTo(result.roots, namesCompletionPlaceholder);
            if (result.path.empty()) return std::nullopt;
            return result;
        }

        // MYT-533 — a parse that needs no placeholder: any program will do.
        std::optional<CompletionParseResult> tryWholeText(const std::string& text, CompletionVariant variant)
        {
            auto program = parseProgramText(text);
            if (!program) return std::nullopt;
            CompletionParseResult result;
            result.variant = variant;
            result.roots.push_back(std::move(program));
            return result;
        }

        // [start, end) of the 0-based `line`'s text, before its line break
        // (and a CRLF's '\r'); nullopt past the end of the text.
        std::optional<std::pair<std::size_t, std::size_t>> lineSpan(const std::string& text, int line)
        {
            const auto start = caretOffset(text, line, 0);
            if (!start) return std::nullopt;
            std::size_t end = std::min(text.find('\n', *start), text.size());
            if (end > *start && text[end - 1] == '\r') --end;
            return std::make_pair(*start, end);
        }
    }

    std::optional<std::size_t> caretOffset(const std::string& text, int line, int character)
    {
        if (line < 0 || character < 0) return std::nullopt;
        std::size_t lineStart = 0;
        for (int i = 0; i < line; ++i) {
            const std::size_t newline = text.find('\n', lineStart);
            if (newline == std::string::npos) return std::nullopt;
            lineStart = newline + 1;
        }
        std::size_t lineEnd = std::min(text.find('\n', lineStart), text.size());
        if (lineEnd > lineStart && text[lineEnd - 1] == '\r') --lineEnd;
        return std::min(lineStart + static_cast<std::size_t>(character), lineEnd);
    }

    bool namesCompletionPlaceholder(const ast::ASTNode* node)
    {
        auto names = [](const std::string& name) {
            return name.find(kCompletionPlaceholder) != std::string::npos;
        };
        if (auto* n = dynamic_cast<const ast::nodes::expressions::VariableNode*>(node)) return names(n->getName());
        if (auto* n = dynamic_cast<const ast::nodes::classes::MemberAccessNode*>(node)) return names(n->getMemberName());
        if (auto* n = dynamic_cast<const ast::nodes::classes::SuperMemberAccessNode*>(node)) {
            return names(n->getMemberName());
        }
        if (auto* n = dynamic_cast<const ast::nodes::classes::MethodCallNode*>(node)) return names(n->getMethodName());
        if (auto* n = dynamic_cast<const ast::nodes::classes::SuperMethodCallNode*>(node)) {
            return names(n->getMethodName());
        }
        if (auto* n = dynamic_cast<const ast::nodes::functions::FunctionCallNode*>(node)) {
            return names(n->getFunctionName());
        }
        return false;
    }

    std::optional<CompletionParseResult> parseForCompletion(const std::string& text, int line, int character)
    {
        const auto caret = caretOffset(text, line, character);
        if (!caret) return std::nullopt;

        const std::pair<CompletionVariant, const char*> splices[] = {
            {CompletionVariant::Bare, ""},
            {CompletionVariant::Semicolon, ";"},
            {CompletionVariant::Call, "();"},
        };
        for (const auto& [variant, suffix] : splices) {
            if (auto result = tryVariant(spliced(text, *caret, suffix), variant)) return result;
        }
        if (auto closed = cutAndClosed(text, *caret)) {
            return tryVariant(*closed, CompletionVariant::CutAndClose);
        }
        return std::nullopt;
    }

    std::optional<CompletionParseResult> parseCurrentText(const std::string& text, int line)
    {
        const auto span = lineSpan(text, line);
        if (!span) return std::nullopt;
        const auto [start, end] = *span;

        std::string blanked = text;
        std::fill(blanked.begin() + static_cast<std::ptrdiff_t>(start),
                  blanked.begin() + static_cast<std::ptrdiff_t>(end), ' ');
        if (auto result = tryWholeText(blanked, CompletionVariant::LineBlanked)) return result;

        const std::string head = text.substr(0, start);
        auto open = openBrackets(head);
        if (!open) return std::nullopt;
        return tryWholeText(head + closersFor(*open, /*pendingExpression=*/false), CompletionVariant::LineCut);
    }
}
