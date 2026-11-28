#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace ast { class ASTNode; }

namespace mtype::lsp::analysis
{
    // MYT-427 — an AST of the CURRENT editor text at the completion caret.
    //
    // The document's own AST is usually stale while the user types (no `;`
    // yet, so it doesn't parse, and the LSP keeps the last good AST with
    // drifting line numbers). parseForCompletion parses a copy of the text
    // with a placeholder identifier spliced in at the caret, trying, in
    // order:
    //   Bare        the placeholder alone             `d.|`  -> `d.P`
    //   Semicolon   placeholder + `;`                 `d.|`  -> `d.P;`
    //   Call        placeholder + `();`               `new |`-> `new P();`
    //   CutAndClose the text up to the caret, the placeholder, then the
    //               brackets still open there closed  `foo(a.|` -> `foo(a.P);}}`
    // and accepts the first variant whose parse names the placeholder in a
    // reference position (a variable, member, method or function name — never
    // a declaration, type, string or comment). The placeholder joins the
    // identifier characters around the caret (`fo|o` -> `foPo`).
    //
    // Side-effect free: the scratch path the Lexer publishes to
    // diagnostics::SourceFileCache is invalidated after every attempt, and
    // nothing touches the document, its environment or the import cache.
    // Known limit: Parser::parseProgram stops after 1000 top-level
    // statements, so a caret past those finds no placeholder.

    // LineBlanked / LineCut are parseCurrentText's (no placeholder).
    enum class CompletionVariant { Bare, Semicolon, Call, CutAndClose, LineBlanked, LineCut };

    inline constexpr const char* kCompletionPlaceholder = "__mtlsp_caret__";
    inline constexpr const char* kCompletionScratchPath = "<mtype-lsp-completion-parse>";

    struct CompletionParseResult
    {
        // The parsed program (one ProgramNode), owned here: AST nodes borrow
        // nothing from the Lexer or Parser.
        std::vector<std::unique_ptr<ast::ASTNode>> roots;
        // Root (ProgramNode) -> ... -> the node naming the placeholder.
        std::vector<const ast::ASTNode*> path;
        CompletionVariant variant = CompletionVariant::Bare;

        const ast::ASTNode* placeholder() const { return path.empty() ? nullptr : path.back(); }
    };

    // `line` / `character` are 0-based LSP coordinates; `character` counts
    // bytes, like the rest of the completion pipeline, and is clamped to the
    // line's end. nullopt when the position is past the end of the text or no
    // variant parses with the placeholder in a reference position.
    std::optional<CompletionParseResult> parseForCompletion(const std::string& text, int line, int character);

    // MYT-533 — the current text's declarations for a caret where no
    // placeholder can ever land (`extends |`, `implements |`, `@|`, a type
    // position), so general completion sees classes, interfaces, functions
    // and annotations written since the last good parse. No placeholder, so
    // `path` stays empty. Tries, in order:
    //   LineBlanked  the caret's (0-based) `line` replaced by spaces — line
    //                numbers stay put; everything else in the text counts
    //   LineCut      the text before that line, its open brackets closed —
    //                loses whatever is declared from that line down, and
    //                fails when the line before ends mid-statement (`foo(a,`)
    //                or on a dangling annotation
    // nullopt when the line is past the end of the text or neither parses.
    // Side-effect free, like parseForCompletion.
    std::optional<CompletionParseResult> parseCurrentText(const std::string& text, int line);

    // Byte offset of the 0-based LSP (line, character) in `text`, clamped to
    // the end of the line (before a CRLF's '\r'); nullopt past the end of the
    // text. The caret parseForCompletion splices at.
    std::optional<std::size_t> caretOffset(const std::string& text, int line, int character);

    // True when `node` names the placeholder in a reference position:
    // VariableNode, MemberAccessNode / SuperMemberAccessNode member,
    // MethodCallNode / SuperMethodCallNode method, FunctionCallNode function.
    bool namesCompletionPlaceholder(const ast::ASTNode* node);
}
