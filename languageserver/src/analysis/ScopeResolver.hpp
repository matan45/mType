#pragma once

#include <memory>
#include <vector>

#include "CompletionScope.hpp"

namespace ast { class ASTNode; }
namespace environment { class Environment; }

namespace mtype::lsp::analysis
{
    // MYT-427 — the bindings in scope at the end of `path` (a root -> caret
    // ancestor chain, e.g. CompletionParseResult::path), following the
    // compiler's scoping rules (vm/compiler):
    //   - a container contributes only the declarations before the child on
    //     the path (statement order, not line numbers), so a declaration's
    //     own right-hand side never sees it;
    //   - top-level typed declarations are globals, visible in a function or
    //     class body only when declared before it;
    //   - each function, method and constructor starts afresh (globals stay),
    //     then binds its parameters — also visible in `: super(...)`;
    //   - if/else, loop, try, catch and match-arm bodies are their own scopes;
    //     all switch cases share one; a `for` init is visible in the
    //     condition, update and body; a for-each variable in the body only;
    //   - lambdas bind their parameters and keep the enclosing bindings
    //     (captures);
    //   - an untyped first assignment `x = rhs;` declares a local only inside
    //     a function, method, constructor or lambda, when `x` isn't already
    //     bound or a field of the enclosing class, and isn't `x = x op ...`
    //     (which is how `x += 1` parses). Its type comes from `rhs`, through
    //     the bindings before it and `env` (optional).
    // Deliberate deviation: a bare `{ }` block is a scope here. The compiler
    // doesn't open one inside a function (StatementCompiler::compileBlock),
    // against its own comment that anonymous blocks should scope.
    //
    // The result borrows the AST `path` points into.
    CompletionScope resolveScope(const std::vector<const ast::ASTNode*>& path,
                                 const std::shared_ptr<environment::Environment>& env = nullptr);
}
