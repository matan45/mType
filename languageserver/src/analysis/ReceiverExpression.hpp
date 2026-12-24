#pragma once

#include <memory>
#include <string>
#include <vector>

namespace ast { class ASTNode; }
namespace environment { class Environment; }

namespace mtype::lsp::analysis
{
    struct CompletionScope;

    // MYT-496 — types a receiver EXPRESSION given as text, for member
    // completion on chains (`b.get().`, `apples[0].`, `h.apple.`,
    // `App::a.`, `new Foo().`): the document is typically unparseable while
    // the user is typing after the dot, so the receiver text alone is parsed
    // with the real mType Lexer/Parser and typed by ReceiverTypeResolver —
    // the same resolution hover and go-to-definition use on the document
    // AST. Locals, parameters, `this` and `super` resolve against `scope`
    // when given (the caret's CompletionScope, MYT-427), else against
    // `documentAst` (the last good parse) at the cursor.
    //
    // Returns the full spelling of the type its members are looked up on
    // ("Int", "Box<Int>", "Foo[]"), of several for a type parameter with
    // several bounds (ReceiverTypeResolver::memberTypes). Empty when the text
    // isn't exactly one expression or its type can't be resolved.
    // Side-effect free: the scratch Lexer's SourceFileCache entry (published
    // by the Lexer constructor) is dropped before returning.
    std::vector<std::string> resolveReceiverExpressionTypes(
        const std::string& expressionText,
        const std::shared_ptr<environment::Environment>& environment,
        const std::vector<std::unique_ptr<ast::ASTNode>>* documentAst,
        int cursorLine, int cursorCol,
        const CompletionScope* scope = nullptr);
}
