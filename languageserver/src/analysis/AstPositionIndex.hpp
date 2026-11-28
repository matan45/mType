#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace ast { class ASTNode; }
namespace ast::nodes::classes {
    class ClassNode;
    class MemberAccessNode;
    class MethodCallNode;
    class SuperMethodCallNode;
}
namespace ast::nodes::functions { class FunctionCallNode; class FunctionNode; }

// Namespace stays `mtype::lsp` (not `mtype::lsp::analysis`) so that the
// engine-side `::analysis::OverrideAnnotationChecker` / `UnusedVariableAnalyzer`
// references in DocumentManager.cpp resolve to the root namespace and don't
// get shadowed by an inner one.
namespace mtype::lsp {

// MYT-359 — light-weight AST traversal helpers used by ReceiverTypeResolver.
//
// AST nodes only carry a single (line, column) point (the parse anchor) — not
// a source range — so matching "the node at the cursor" is by anchor, not
// envelope. For MethodCallNode and FunctionCallNode the parser anchors the
// node at the method/function-name token (see ExpressionParser.cpp:591), so
// matching against the cursor's identifier-span column-window is reliable
// when the cursor is on the call name (which is exactly when the LSP
// invokes go-to-def / hover for a call).

// Calls `visit(node)` for every node reachable from `node`. If `visit`
// returns true, traversal stops immediately and walkAst returns true.
bool walkAst(const ast::ASTNode* node,
             const std::function<bool(const ast::ASTNode*)>& visit);

bool walkAst(const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
             const std::function<bool(const ast::ASTNode*)>& visit);

// MYT-427 — calls `fn(child)` for each direct, non-null child of `node` in
// source order, and returns true as soon as `fn` does. This is the single
// definition of "the children of a node" behind walkAst and findPathTo
// (AstPositionIndex_Children.cpp). A constructor's `: super(...)` initializer
// is a child, visited before its body.
bool forEachChild(const ast::ASTNode* node,
                  const std::function<bool(const ast::ASTNode*)>& fn);

// MYT-427 — the chain of nodes from a root down to the first node (preorder)
// for which `match` returns true, both ends included. Empty when nothing
// matches. CompletionParse uses it to find the caret placeholder's ancestors.
std::vector<const ast::ASTNode*> findPathTo(
    const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
    const std::function<bool(const ast::ASTNode*)>& match);

// Finds the MethodCallNode whose method-name token sits at LSP (line, col)
// (both 0-based) and whose method name matches `methodName`. Returns null
// when no such call is found. Caller is expected to treat the returned
// pointer as a borrow with lifetime tied to the underlying document AST.
const ast::nodes::classes::MethodCallNode* findMethodCallAt(
    const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
    int line, int col,
    const std::string& methodName);

// MYT-496 — same shape as findMethodCallAt for a field read (`obj.field`,
// `obj?.field`). The parser anchors MemberAccessNode at the member-name token
// too (ExpressionParser.cpp parseMemberAccess). The left-hand side of a plain
// assignment (`obj.f = v`) is NOT a MemberAccessNode — MemberAssignmentNode
// discards it and is anchored at the `=` — so it never matches here.
const ast::nodes::classes::MemberAccessNode* findMemberAccessAt(
    const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
    int line, int col,
    const std::string& memberName);

// Same shape as findMethodCallAt for `super.method(...)` calls.
const ast::nodes::classes::SuperMethodCallNode* findSuperMethodCallAt(
    const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
    int line, int col,
    const std::string& methodName);

// Same shape as findMethodCallAt for free function calls, but matched by
// line + name only: the parser anchors FunctionCallNode at the token AFTER
// the argument list (not the name token), so a column window can't apply.
const ast::nodes::functions::FunctionCallNode* findFunctionCallAt(
    const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
    int line, int col,
    const std::string& functionName);

// Finds the enclosing FunctionNode / MethodNode / ConstructorNode whose
// body contains the LSP cursor. Used by the receiver resolver to pull
// parameter types for a VariableNode that names a parameter. Returns the
// enclosing AST node as a base ASTNode* — callers dispatch via dynamic_cast.
// Returns null if the cursor is at top-level (outside any function body).
const ast::ASTNode* findEnclosingCallable(
    const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
    int line, int col);

// Finds the enclosing ClassNode at the cursor. Best-effort, using source-anchor
// lines only because AST nodes do not currently carry body end ranges.
const ast::nodes::classes::ClassNode* findEnclosingClass(
    const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
    int line, int col);

}  // namespace mtype::lsp
