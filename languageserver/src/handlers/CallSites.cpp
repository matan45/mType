#include "CallSites.hpp"

#include "../analysis/AstPositionIndex.hpp"
#include "../analysis/TypeHierarchy.hpp"
#include "../utils/LSPUtils.hpp"

#include <algorithm>
#include <optional>
#include <utility>

namespace mtype::lsp::callhier {

namespace {

bool isCall(const ::ast::ASTNode* node) {
    return dynamic_cast<const nc::MethodCallNode*>(node) || dynamic_cast<const nf::FunctionCallNode*>(node)
        || dynamic_cast<const nc::NewNode*>(node) || dynamic_cast<const nc::SuperMethodCallNode*>(node)
        || dynamic_cast<const nc::ThisConstructorCallNode*>(node)
        || dynamic_cast<const nc::SuperConstructorCallNode*>(node);
}

void visitNodes(const ::ast::ASTNode* node, AstPath& path, const std::function<void(const AstPath&)>& visit) {
    path.push_back(node);
    visit(path);
    forEachChild(node, [&](const ::ast::ASTNode* child) {
        visitNodes(child, path, visit);
        return false;
    });
    path.pop_back();
}

std::string unqualified(const std::string& name) {
    const std::string base = analysis::TypeHierarchy::baseName(name);
    const std::size_t scope = base.rfind("::");
    return scope == std::string::npos ? base : base.substr(scope + 2);
}

// The word at the call; `this` and `super` for the calls of a constructor.
std::string writtenName(const ::ast::ASTNode& call) {
    if (auto* method = dynamic_cast<const nc::MethodCallNode*>(&call)) return method->getMethodName();
    if (auto* function = dynamic_cast<const nf::FunctionCallNode*>(&call)) return unqualified(function->getFunctionName());
    if (auto* inherited = dynamic_cast<const nc::SuperMethodCallNode*>(&call)) return inherited->getMethodName();
    if (auto* created = dynamic_cast<const nc::NewNode*>(&call)) return unqualified(created->getClassName());
    return dynamic_cast<const nc::ThisConstructorCallNode*>(&call) ? "this" : "super";
}

bool startsAfter(const ::errors::SourceLocation& loc, const token::Token& tok) {
    if (loc.getLine() != tok.location.getLine()) return loc.getLine() < tok.location.getLine();
    return loc.getColumn() < tok.location.getColumn();
}

// Back from the `)` at `index` to the `(` that it closes.
std::optional<std::size_t> openingParenthesis(const std::vector<token::Token>& tokens, std::size_t index) {
    int depth = 0;
    for (std::size_t i = index + 1; i-- > 0;) {
        if (tokens[i].type == token::TokenType::RPAREN) ++depth;
        if (tokens[i].type == token::TokenType::LPAREN && --depth == 0) return i;
    }
    return std::nullopt;
}

// The parser places `f(...)` and `new C(...)` behind their `)`, which may be
// lines below the name. Every other call is placed at or before its name.
const token::Token* nameTokenOf(const Document& doc, const ::ast::ASTNode& call, const std::string& name) {
    const auto& tokens = doc.tokens;
    const auto isName = [&](const token::Token& tok) {
        return tok.length == name.size() && utils::tokenText(&doc, tok) == name;
    };
    const auto next = std::upper_bound(tokens.begin(), tokens.end(), call.getLocation(), startsAfter);
    std::size_t at = static_cast<std::size_t>(next - tokens.begin());
    if (at == 0) return nullptr;
    --at;  // the token at the call's location
    const bool placedBehind = dynamic_cast<const nf::FunctionCallNode*>(&call)
        || dynamic_cast<const nc::NewNode*>(&call) || dynamic_cast<const nc::MethodCallNode*>(&call);
    if (isName(tokens[at])) return &tokens[at];
    if (placedBehind && at > 0 && tokens[at - 1].type == token::TokenType::RPAREN) {
        const auto open = openingParenthesis(tokens, at - 1);
        // Type arguments may stand between the name and the `(`.
        for (std::size_t i = open.value_or(0); i-- > 0;) {
            if (isName(tokens[i])) return &tokens[i];
            if (tokens[i].type == token::TokenType::SEMICOLON) break;
        }
        return nullptr;
    }
    // `super.m(...)` and a statement `C::m(...)`. The boxing of `Int i = 1;` is
    // a `new Int(1)` without a name of its own.
    for (std::size_t i = at; i < tokens.size(); ++i) {
        if (isName(tokens[i])) return &tokens[i];
        if (tokens[i].type == token::TokenType::LPAREN || tokens[i].type == token::TokenType::SEMICOLON) break;
    }
    return nullptr;
}

} // namespace

void forEachNode(const Document& doc, const std::function<void(const AstPath&)>& visit) {
    if (const auto* program = getProgram(&doc)) {
        AstPath path;
        visitNodes(program, path, visit);
    }
}

void forEachCall(const Document& doc, const std::function<void(const AstPath&)>& visit) {
    forEachNode(doc, [&visit](const AstPath& path) {
        if (isCall(path.back())) visit(path);
    });
}

TypeNode enclosingType(const AstPath& path) {
    TypeNode type;
    if (path.size() > 1) {  // a type is always a statement of the program
        type.cls = dynamic_cast<const nc::ClassNode*>(path[1]);
        type.iface = dynamic_cast<const nc::InterfaceNode*>(path[1]);
    }
    return type;
}

const ::ast::ASTNode* enclosingCallable(const AstPath& path) {
    for (const auto* node : path) {
        if (dynamic_cast<const nf::FunctionNode*>(node) || dynamic_cast<const nc::MethodNode*>(node)
            || dynamic_cast<const nc::ConstructorNode*>(node)) {
            return node;
        }
    }
    return nullptr;
}

std::string calledName(const AstPath& path) {
    const auto& call = *path.back();
    const bool ownConstructor = dynamic_cast<const nc::ThisConstructorCallNode*>(&call) != nullptr;
    if (!ownConstructor && !dynamic_cast<const nc::SuperConstructorCallNode*>(&call)) return writtenName(call);
    const auto* cls = enclosingType(path).cls;
    if (!cls) return "";
    if (ownConstructor) return cls->getClassName();
    return cls->hasParentClass() ? unqualified(cls->getParentClassName()) : "";
}

Range callNameRange(const Document& doc, const ::ast::ASTNode& call) {
    const std::string name = writtenName(call);
    if (const auto* tok = nameTokenOf(doc, call, name)) return tokenRange(tok->location, name.size());
    // The AST is that of an earlier text, or the tokens end at a lexer error.
    return nameTokenRange(&doc, call.getLocation(), name);
}

std::optional<std::size_t> callNameToken(const Document& doc, const ::ast::ASTNode& call) {
    const auto* tok = nameTokenOf(doc, call, writtenName(call));
    if (!tok) return std::nullopt;
    return static_cast<std::size_t>(tok - doc.tokens.data());
}

AstPath callAt(const Document& doc, const Position& pos, const std::string& word) {
    AstPath found;
    forEachCall(doc, [&](const AstPath& path) {
        if (!found.empty() || writtenName(*path.back()) != word) return;
        if (rangeContains(callNameRange(doc, *path.back()), pos)) found = path;
    });
    return found;
}

} // namespace mtype::lsp::callhier
