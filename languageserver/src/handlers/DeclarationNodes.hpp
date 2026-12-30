// Internal helpers for the functions, types and members that a document
// declares, shared by the call hierarchy, Find References and rename. Not a
// public LSP header: do not include it from outside src/handlers.
#pragma once

#include "../DocumentManager.hpp"
#include "../utils/LSPTypes.hpp"
#include "../../../mType/ast/nodes/functions/FunctionNode.hpp"
#include "../../../mType/ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/ast/nodes/classes/InterfaceNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodNode.hpp"
#include "../../../mType/ast/nodes/classes/ConstructorNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodCallNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperConstructorCallNode.hpp"
#include "../../../mType/ast/nodes/classes/ThisConstructorCallNode.hpp"
#include "../../../mType/ast/nodes/classes/NewNode.hpp"
#include "../../../mType/ast/nodes/statements/ProgramNode.hpp"
#include "../../../mType/ast/nodes/expressions/VariableNode.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace mtype::lsp::callhier {

namespace nf = ::ast::nodes::functions;
namespace nc = ::ast::nodes::classes;
namespace ns = ::ast::nodes::statements;
namespace ne = ::ast::nodes::expressions;

inline constexpr const char* kKindFunction = "function";
inline constexpr const char* kKindMethod = "method";
inline constexpr const char* kKindConstructor = "constructor";

inline Position toLspPosition(const ::errors::SourceLocation& loc) {
    int line = loc.getLine() - 1;
    int col = loc.getColumn() - 1;
    return Position{std::max(0, line), std::max(0, col)};
}

inline Range tokenRange(const ::errors::SourceLocation& loc, std::size_t length) {
    Position start = toLspPosition(loc);
    return Range{start, Position{start.line, start.character + static_cast<int>(length)}};
}

// Source-text scan that locates an identifier token in a line of the text.
// mType AST SourceLocations are inconsistent — FunctionNode/ClassNode/
// MethodCallNode point at the name token, but MethodNode points at the
// pre-modifier start. Rather than special-case each, we look up the actual
// name in the source text. Returns -1 if not found.
inline int findTokenColumn(std::string_view line, const std::string& name, int startCol0Based) {
    if (name.empty()) return -1;
    std::size_t search = static_cast<std::size_t>(std::max(0, startCol0Based));
    while (search < line.size()) {
        std::size_t pos = line.find(name, search);
        if (pos == std::string_view::npos) return -1;
        char prev = pos > 0 ? line[pos - 1] : ' ';
        char next = pos + name.size() < line.size() ? line[pos + name.size()] : ' ';
        bool wordBoundaryPrev = !(std::isalnum(static_cast<unsigned char>(prev)) || prev == '_');
        bool wordBoundaryNext = !(std::isalnum(static_cast<unsigned char>(next)) || next == '_');
        if (wordBoundaryPrev && wordBoundaryNext) {
            return static_cast<int>(pos);
        }
        search = pos + 1;
    }
    return -1;
}

// Range for an identifier token whose declaration/call lives at `loc`.
// Falls back to tokenRange(loc, name.size()) if the source scan misses.
inline Range nameTokenRange(const Document* doc, const ::errors::SourceLocation& loc,
                             const std::string& name) {
    if (doc && doc->tokenOffsets) {
        int line = std::max(0, loc.getLine() - 1);
        int startCol = std::max(0, loc.getColumn() - 1);
        const std::string_view text = doc->tokenOffsets->lineText(line);
        // Search from the location's column first; if not found, retry from
        // the line start: the location may be on a later token.
        int col = findTokenColumn(text, name, startCol);
        if (col < 0) col = findTokenColumn(text, name, 0);
        if (col >= 0) {
            return Range{Position{line, col},
                         Position{line, col + static_cast<int>(name.size())}};
        }
    }
    return tokenRange(loc, name.size());
}

inline bool rangeContains(const Range& r, const Position& p) {
    if (p.line < r.start.line || p.line > r.end.line) return false;
    if (p.line == r.start.line && p.character < r.start.character) return false;
    if (p.line == r.end.line && p.character > r.end.character) return false;
    return true;
}

inline const ns::ProgramNode* getProgram(const Document* doc) {
    if (!doc) return nullptr;
    for (const auto& n : doc->ast) {
        if (auto* p = dynamic_cast<const ns::ProgramNode*>(n.get())) return p;
    }
    return nullptr;
}

inline std::vector<const nf::FunctionNode*> collectFunctionsByName(const Document* doc,
                                                                    const std::string& name) {
    std::vector<const nf::FunctionNode*> out;
    auto* p = getProgram(doc);
    if (!p) return out;
    for (const auto& s : p->getStatements()) {
        if (auto* fn = dynamic_cast<const nf::FunctionNode*>(s.get())) {
            if (fn->getName() == name) out.push_back(fn);
        }
    }
    return out;
}

// A method of a class, or a signature of an interface.
struct MethodDecl {
    std::string name;
    ::errors::SourceLocation location;
    bool isStatic = false;
    std::size_t parameterCount = 0;
    ::ast::AccessModifier access = ::ast::AccessModifier::PUBLIC;
};

// A class or interface declaration: `cls` or `iface` is set.
struct TypeNode {
    const nc::ClassNode* cls = nullptr;
    const nc::InterfaceNode* iface = nullptr;

    explicit operator bool() const { return cls || iface; }
    const std::string& name() const { return cls ? cls->getClassName() : iface->getName(); }
    const ::errors::SourceLocation& location() const { return cls ? cls->getLocation() : iface->getLocation(); }
    // All, or those named `only`.
    std::vector<MethodDecl> methods(const std::string* only = nullptr) const;
    // As written, type arguments included.
    std::vector<std::string> supertypes() const;
};

inline std::vector<MethodDecl> TypeNode::methods(const std::string* only) const {
    std::vector<MethodDecl> out;
    for (const auto& node : cls ? cls->getMethods() : iface->getMethods()) {
        if (auto* m = dynamic_cast<const nc::MethodNode*>(node.get())) {
            if (only && m->getName() != *only) continue;
            out.push_back({m->getName(), m->getLocation(), m->getIsStatic(), m->getParameterCount(),
                           m->getAccessModifier()});
        } else if (auto* signature = dynamic_cast<const nf::FunctionNode*>(node.get())) {
            if (only && signature->getName() != *only) continue;
            out.push_back({signature->getName(), signature->getLocation(), false,
                           signature->getParameterCount(), ::ast::AccessModifier::PUBLIC});
        }
    }
    return out;
}

inline std::vector<std::string> TypeNode::supertypes() const {
    if (iface) return iface->getExtendedInterfaces();
    std::vector<std::string> out = cls->getImplementedInterfaces();
    if (cls->hasParentClass()) out.insert(out.begin(), cls->getParentClassName());
    return out;
}

inline std::vector<TypeNode> collectTypes(const Document* doc) {
    std::vector<TypeNode> out;
    auto* p = getProgram(doc);
    if (!p) return out;
    for (const auto& s : p->getStatements()) {
        TypeNode type;
        type.cls = dynamic_cast<const nc::ClassNode*>(s.get());
        type.iface = dynamic_cast<const nc::InterfaceNode*>(s.get());
        if (type) out.push_back(type);
    }
    return out;
}

inline std::vector<MethodDecl> collectMethodsByName(const TypeNode& type, const std::string& name) {
    return type.methods(&name);
}

inline std::vector<const nc::ConstructorNode*> collectConstructors(const TypeNode& type) {
    std::vector<const nc::ConstructorNode*> out;
    if (!type.cls) return out;
    for (const auto& c : type.cls->getConstructors()) {
        if (auto* cn = dynamic_cast<const nc::ConstructorNode*>(c.get())) out.push_back(cn);
    }
    return out;
}

} // namespace mtype::lsp::callhier
