#include "AstPositionIndex.hpp"

#include "../../../mType/ast/ASTNode.hpp"
#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodNode.hpp"
#include "../../../mType/ast/nodes/classes/ConstructorNode.hpp"
#include "../../../mType/ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodCallNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../mType/ast/nodes/functions/FunctionNode.hpp"
#include "../../../mType/ast/nodes/functions/FunctionCallNode.hpp"

namespace mtype::lsp {

namespace {

// Preorder: visit the node, then its children (forEachChild, in
// AstPositionIndex_Children.cpp). Returns true to short-circuit traversal.
bool descend(const ast::ASTNode* node,
             const std::function<bool(const ast::ASTNode*)>& visit) {
    if (!node) return false;
    if (visit(node)) return true;
    return forEachChild(node, [&visit](const ast::ASTNode* child) {
        return descend(child, visit);
    });
}

bool descendList(const std::vector<std::unique_ptr<ast::ASTNode>>& nodes,
                 const std::function<bool(const ast::ASTNode*)>& visit) {
    for (const auto& n : nodes) {
        if (descend(n.get(), visit)) return true;
    }
    return false;
}

// Depth-first: `path` holds the chain from the root to `node` while `node`
// is being searched, and the full chain to the first match on success.
bool pathTo(const ast::ASTNode* node,
            const std::function<bool(const ast::ASTNode*)>& match,
            std::vector<const ast::ASTNode*>& path) {
    path.push_back(node);
    if (match(node)) return true;
    if (forEachChild(node, [&](const ast::ASTNode* child) { return pathTo(child, match, path); })) {
        return true;
    }
    path.pop_back();
    return false;
}

// Is the cursor inside the identifier-window anchored at this node's parse
// location? The parser anchors MethodCallNode / FunctionCallNode at the
// start of the method/function name token (ExpressionParser.cpp:591), so the
// match window is [loc.col, loc.col + identifier.length()). All comparisons
// in 1-based AST coordinates.
bool cursorOnIdentifier(const ast::ASTNode& node,
                        int astLine, int astCol,
                        const std::string& identifier) {
    const auto& loc = node.getLocation();
    if (loc.getLine() != astLine) return false;
    int startCol = loc.getColumn();
    int endCol = startCol + static_cast<int>(identifier.size());
    return astCol >= startCol && astCol < endCol;
}

bool cursorAfterNodeAnchorOnSameLine(const ast::ASTNode& node, int astLine, int astCol) {
    const auto& loc = node.getLocation();
    return loc.getLine() == astLine && astCol >= loc.getColumn();
}

}  // namespace

bool walkAst(const ast::ASTNode* node,
             const std::function<bool(const ast::ASTNode*)>& visit) {
    return descend(node, visit);
}

bool walkAst(const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
             const std::function<bool(const ast::ASTNode*)>& visit) {
    return descendList(roots, visit);
}

std::vector<const ast::ASTNode*> findPathTo(
    const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
    const std::function<bool(const ast::ASTNode*)>& match) {
    std::vector<const ast::ASTNode*> path;
    for (const auto& root : roots) {
        if (root && pathTo(root.get(), match, path)) return path;
    }
    return {};
}

const ast::nodes::classes::MethodCallNode* findMethodCallAt(
    const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
    int line, int col,
    const std::string& methodName) {

    const int astLine = line + 1;
    const int astCol = col + 1;
    const ast::nodes::classes::MethodCallNode* match = nullptr;

    walkAst(roots, [&](const ast::ASTNode* n) -> bool {
        auto* call = dynamic_cast<const ast::nodes::classes::MethodCallNode*>(n);
        if (!call) return false;
        if (call->getMethodName() != methodName) return false;
        if (!cursorOnIdentifier(*call, astLine, astCol, methodName)) return false;
        match = call;
        return true;
    });

    return match;
}

const ast::nodes::classes::MemberAccessNode* findMemberAccessAt(
    const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
    int line, int col,
    const std::string& memberName) {

    const int astLine = line + 1;
    const int astCol = col + 1;
    const ast::nodes::classes::MemberAccessNode* match = nullptr;

    walkAst(roots, [&](const ast::ASTNode* n) -> bool {
        auto* access = dynamic_cast<const ast::nodes::classes::MemberAccessNode*>(n);
        if (!access) return false;
        if (access->getMemberName() != memberName) return false;
        if (!cursorOnIdentifier(*access, astLine, astCol, memberName)) return false;
        match = access;
        return true;
    });

    return match;
}

const ast::nodes::classes::SuperMethodCallNode* findSuperMethodCallAt(
    const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
    int line, int col,
    const std::string& methodName) {

    const int astLine = line + 1;
    const int astCol = col + 1;
    const ast::nodes::classes::SuperMethodCallNode* match = nullptr;

    walkAst(roots, [&](const ast::ASTNode* n) -> bool {
        auto* call = dynamic_cast<const ast::nodes::classes::SuperMethodCallNode*>(n);
        if (!call) return false;
        if (call->getMethodName() != methodName) return false;
        if (!cursorAfterNodeAnchorOnSameLine(*call, astLine, astCol)) return false;
        match = call;
        return true;
    });

    return match;
}

const ast::nodes::functions::FunctionCallNode* findFunctionCallAt(
    const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
    int line, int col,
    const std::string& functionName) {

    const int astLine = line + 1;
    const ast::nodes::functions::FunctionCallNode* match = nullptr;

    // Unlike MethodCallNode, the parser anchors FunctionCallNode at the token
    // AFTER the argument list (ExpressionParser.cpp parseFunctionCall passes
    // tokenStream.current().location, not the name token's callLocation), so
    // an identifier-window column match can never hit when the cursor is on
    // the call name. Match by line + name instead — same relaxation
    // findSuperMethodCallAt uses. Ambiguous only when one line contains two
    // calls to the same function, which line-granularity callers accept.
    walkAst(roots, [&](const ast::ASTNode* n) -> bool {
        auto* call = dynamic_cast<const ast::nodes::functions::FunctionCallNode*>(n);
        if (!call) return false;
        if (call->getFunctionName() != functionName) return false;
        if (call->getLocation().getLine() != astLine) return false;
        match = call;
        return true;
    });

    (void)col;  // see anchor note above — column cannot discriminate
    return match;
}

const ast::ASTNode* findEnclosingCallable(
    const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
    int line, int col) {

    const int astLine = line + 1;
    const ast::ASTNode* enclosing = nullptr;

    // Walk all callables; pick the one whose body's source-anchor line is the
    // largest value <= cursor line. Without source-end ranges this is
    // necessarily approximate, but for typical mType source layouts (one
    // statement per line, function bodies follow the opening brace) it
    // resolves to the right callable for the cases we care about.
    walkAst(roots, [&](const ast::ASTNode* n) -> bool {
        int loc = -1;
        if (auto* f = dynamic_cast<const ast::nodes::functions::FunctionNode*>(n)) {
            loc = f->getLocation().getLine();
        } else if (auto* m = dynamic_cast<const ast::nodes::classes::MethodNode*>(n)) {
            loc = m->getLocation().getLine();
        } else if (auto* k = dynamic_cast<const ast::nodes::classes::ConstructorNode*>(n)) {
            loc = k->getLocation().getLine();
        } else {
            return false;
        }
        if (loc <= astLine) {
            if (!enclosing || loc > enclosing->getLocation().getLine()) {
                enclosing = n;
            }
        }
        return false;
    });

    (void)col;  // unused — we match by line only
    return enclosing;
}

const ast::nodes::classes::ClassNode* findEnclosingClass(
    const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
    int line, int col) {

    const int astLine = line + 1;
    const ast::nodes::classes::ClassNode* enclosing = nullptr;

    walkAst(roots, [&](const ast::ASTNode* n) -> bool {
        auto* cls = dynamic_cast<const ast::nodes::classes::ClassNode*>(n);
        if (!cls) return false;
        int loc = cls->getLocation().getLine();
        if (loc <= astLine) {
            if (!enclosing || loc > enclosing->getLocation().getLine()) {
                enclosing = cls;
            }
        }
        return false;
    });

    (void)col;  // unused, class matching is line-based for now.
    return enclosing;
}

}  // namespace mtype::lsp
