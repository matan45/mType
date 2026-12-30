#include "ImplementationHandler.hpp"

#include "internal/TypeGraphQueries.hpp"
#include "../analysis/AstPositionIndex.hpp"
#include "../analysis/DeclarationAtCursor.hpp"
#include "../analysis/MemberAtCursor.hpp"
#include "../analysis/TypeHierarchy.hpp"
#include "../utils/UriUtils.hpp"

#include "../../../mType/ast/nodes/classes/MethodCallNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperMethodCallNode.hpp"

#include <algorithm>
#include <chrono>
#include <optional>
#include <tuple>
#include <unordered_set>

namespace mtype::lsp {

namespace {

constexpr int kMaxDepth = analysis::TypeHierarchy::kMaxDepth;

std::string declKey(const analysis::TypeDecl& decl) {
    return decl.fileUri + '\n' + decl.name;
}

void sortUnique(std::vector<Location>& locations) {
    auto key = [](const Location& l) {
        return std::make_tuple(l.uri, l.range.start.line, l.range.start.character);
    };
    std::sort(locations.begin(), locations.end(),
              [&](const Location& a, const Location& b) { return key(a) < key(b); });
    locations.erase(std::unique(locations.begin(), locations.end(),
                                [&](const Location& a, const Location& b) { return key(a) == key(b); }),
                    locations.end());
}

// The arguments of the call whose method name is under the cursor; unknown
// when the AST has no such call (a stale or failed parse).
std::optional<std::size_t> callArity(const Document& doc, const Position& position, const std::string& name) {
    if (const auto* call = findMethodCallAt(doc.ast, position.line, position.character, name)) {
        return call->getArguments().size();
    }
    if (const auto* call = findSuperMethodCallAt(doc.ast, position.line, position.character, name)) {
        return call->getArguments().size();
    }
    return std::nullopt;
}

} // namespace

ImplementationHandler::ImplementationHandler(DocumentManager* docMgr,
                                             std::shared_ptr<analysis::WorkspaceSymbolIndex> workspaceIndex)
    : documentManager_(docMgr), workspaceIndex_(std::move(workspaceIndex)) {}

std::vector<Location> ImplementationHandler::handleImplementation(const std::string& uri,
                                                                   const Position& position) const {
    const auto* doc = documentManager_->getDocument(uri);
    if (!doc || !workspaceIndex_) return {};
    workspaceIndex_->waitForReady(std::chrono::milliseconds(200));

    const std::string word = documentManager_->getWordAtPosition(uri, position.line, position.character);
    if (word.empty()) return {};

    if (doc->tokenOffsets) {
        if (auto decl = analysis::methodDeclarationAt(doc->tokens, *doc->tokenOffsets,
                                                      position.line, position.character)) {
            return declarationImplementations(*decl, uri);
        }
    }
    bool handled = false;
    auto calls = callImplementations(*doc, position, word, handled);
    if (handled) return calls;
    return typeImplementations(*doc, uri, word);
}

std::vector<Location> ImplementationHandler::declarationImplementations(const analysis::MethodDeclaration& decl,
                                                                        const std::string& uri) const {
    if (decl.isStatic) return {};  // a static method is hidden, never overridden

    MethodTarget target;
    target.typeName = decl.owner;
    target.typeUri = UriUtils::canonicalFileUri(uri);
    target.shape.name = decl.name;
    target.shape.arity = decl.arity;
    applyOwnMethod(target, decl.line);
    return methodImplementations(target);
}

std::vector<Location> ImplementationHandler::callImplementations(const Document& doc, const Position& position,
                                                                 const std::string& word, bool& handled) const {
    if (!doc.environment || doc.ast.empty()) return {};
    const auto member = analysis::memberAtCursor(doc.environment, doc.ast, doc.tokens,
                                                 position.line, position.character, word);
    if (!member) return {};
    handled = true;
    // A field has no implementations, and a static call binds to one class.
    if (member->isField || member->isStatic) return {};

    MethodTarget target;
    // A receiver typed through an aliased import (`import { Shape as Sh }`)
    // names the original type in the graph.
    target.typeName = internal::unaliasedTypeName(doc, analysis::TypeHierarchy::baseName(member->receiverType));
    if (target.typeName.empty()) return {};
    target.typeUri = internal::declaredTypeUri(doc, workspaceIndex_->typeGraph(), target.typeName);
    target.shape.name = member->name;
    target.shape.arity = callArity(doc, position, member->name);
    if (target.shape.arity) applyOwnMethod(target, -1);
    target.includeOwnConcrete = true;
    return methodImplementations(target);
}

std::vector<Location> ImplementationHandler::typeImplementations(const Document& doc, const std::string& uri,
                                                                 const std::string& word) const {
    const auto& graph = workspaceIndex_->typeGraph();
    const std::string name = internal::unaliasedTypeName(doc, word);
    const auto decls = graph.findTypes(name);
    if (decls.empty()) return {};

    const std::string docUri = UriUtils::canonicalFileUri(uri);
    const bool declaredHere = std::any_of(decls.begin(), decls.end(),
        [&](const analysis::TypeDecl& d) { return d.fileUri == docUri; });
    const std::string scope = declaredHere ? docUri : internal::declaredTypeUri(doc, graph, name);

    std::vector<Location> out;
    for (const auto& sub : graph.transitiveSubtypes(name, scope)) {
        out.push_back(internal::nameLocation(sub.fileUri, sub.nameRange));
    }
    sortUnique(out);
    return out;
}

// Breadth-first below the base type, carrying what each level binds the
// base's generic parameters to, so parameter types compare as the subtype
// spells them (`T` in Box<T> is `Int` in `IntBox extends Box<Int>`).
std::vector<Location> ImplementationHandler::methodImplementations(const MethodTarget& target) const {
    const auto& graph = workspaceIndex_->typeGraph();
    struct Level { analysis::TypeDecl decl; analysis::TypeArgMap bindings; };

    std::vector<Location> out;
    std::unordered_set<std::string> visited;
    std::vector<Level> frontier;
    for (auto& root : internal::declarationsOf(graph, target.typeName, target.typeUri)) {
        visited.insert(declKey(root));
        auto bindings = analysis::identityBindings(root.genericParams);
        frontier.push_back({std::move(root), std::move(bindings)});
    }
    if (target.includeOwnConcrete) appendOwnConcrete(target, out);

    for (int depth = 0; !frontier.empty() && depth < kMaxDepth; ++depth) {
        std::vector<Level> next;
        for (const auto& level : frontier) {
            for (auto& child : graph.directSubtypes(level.decl.name, level.decl.fileUri)) {
                if (!visited.insert(declKey(child)).second) continue;
                const auto* edge = internal::edgeTo(child, level.decl);
                auto bindings = analysis::composeBindings(level.bindings,
                    edge ? analysis::edgeBindings(level.decl.genericParams, *edge) : analysis::TypeArgMap{});
                for (const auto& m : graph.membersOf(child.name, child.fileUri)) {
                    if (analysis::implementsMethod(m, target.shape, bindings)) {
                        out.push_back(internal::nameLocation(child.fileUri, m.nameRange));
                    }
                }
                next.push_back({std::move(child), std::move(bindings)});
            }
        }
        frontier = std::move(next);
    }
    sortUnique(out);
    return out;
}

// The concrete method the base class itself runs for the call: its own, or
// the nearest one up its `extends` chain. Interfaces have none.
void ImplementationHandler::appendOwnConcrete(const MethodTarget& target, std::vector<Location>& out) const {
    const auto& graph = workspaceIndex_->typeGraph();
    auto decls = internal::declarationsOf(graph, target.typeName, target.typeUri);
    analysis::MethodShape byArity{target.shape.name, target.shape.arity, std::nullopt};
    for (int depth = 0; decls.size() == 1 && depth < kMaxDepth; ++depth) {
        const auto& decl = decls.front();
        if (decl.kind != analysis::TypeDeclKind::Class) return;
        const auto& shape = depth == 0 ? target.shape : byArity;  // param types are the base's own
        for (const auto& m : graph.membersOf(decl.name, decl.fileUri)) {
            if (analysis::implementsMethod(m, shape, analysis::identityBindings(decl.genericParams))) {
                out.push_back(internal::nameLocation(decl.fileUri, m.nameRange));
                return;
            }
        }
        const auto parent = std::find_if(decl.supertypes.begin(), decl.supertypes.end(),
            [](const analysis::SupertypeEdge& e) { return e.relation == analysis::SupertypeRelation::Extends; });
        if (parent == decl.supertypes.end()) return;
        decls = internal::declarationsOf(graph, parent->name, parent->uriHint);
    }
}

// The base type's own declaration of the target method, when it has exactly
// one with that name and arity (or one on `preferLine`): its declared
// parameter types tell same-arity overloads apart, and its own type
// parameters line up with an implementation's. Left unset otherwise.
void ImplementationHandler::applyOwnMethod(MethodTarget& target, int preferLine) const {
    const auto& graph = workspaceIndex_->typeGraph();
    std::vector<analysis::TypeMember> candidates;
    for (const auto& decl : internal::declarationsOf(graph, target.typeName, target.typeUri)) {
        for (auto& m : graph.membersOf(decl.name, decl.fileUri)) {
            if (m.kind == analysis::TypeMemberKind::Method && m.name == target.shape.name
                && target.shape.arity && m.arity == *target.shape.arity) {
                candidates.push_back(std::move(m));
            }
        }
    }
    const analysis::TypeMember* own = candidates.size() == 1 ? &candidates.front() : nullptr;
    for (const auto& m : candidates) {
        if (m.nameRange.start.line == preferLine) own = &m;
    }
    if (!own) return;
    target.shape.paramTypes = own->paramTypes;
    target.shape.typeParams = own->typeParams;
}

} // namespace mtype::lsp
