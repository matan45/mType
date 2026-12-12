#include "TypeHierarchyHandler.hpp"

#include "internal/TypeGraphQueries.hpp"
#include "../utils/UriUtils.hpp"

#include <algorithm>
#include <chrono>
#include <unordered_set>

namespace mtype::lsp {

namespace {

constexpr const char* kObject = "Object";

TypeHierarchyItem itemFor(const analysis::TypeDecl& decl, std::string detail) {
    const bool isInterface = decl.kind == analysis::TypeDeclKind::Interface;
    TypeHierarchyItem item;
    item.name = decl.name;
    item.kind = isInterface ? SymbolKind::Interface : SymbolKind::Class;
    item.detail = std::move(detail);
    item.uri = decl.fileUri;
    item.range = decl.declRange;
    item.selectionRange = decl.nameRange;
    item.data = json{{"kind", isInterface ? "interface" : "class"}, {"name", decl.name}, {"uri", decl.fileUri}};
    return item;
}

bool hasExtends(const analysis::TypeDecl& decl) {
    return std::any_of(decl.supertypes.begin(), decl.supertypes.end(),
        [](const analysis::SupertypeEdge& e) { return e.relation == analysis::SupertypeRelation::Extends; });
}

// Appends `decl` unless an item for the same declaration is already there.
void appendOnce(std::vector<TypeHierarchyItem>& out, std::unordered_set<std::string>& seen,
                const analysis::TypeDecl& decl, std::string detail) {
    if (seen.insert(decl.fileUri + '\n' + decl.name).second) out.push_back(itemFor(decl, std::move(detail)));
}

bool sameDecl(const analysis::TypeDecl& a, const analysis::TypeDecl& b) {
    return a.name == b.name && a.fileUri == b.fileUri;
}

// The one Object a class without `extends` extends, among the workspace's
// `objects`: one its own file declares, else the best for a reference from
// it (the stdlib's Object.mt over a test fixture's own `class Object {}`).
std::optional<analysis::TypeDecl> implicitObjectFor(const analysis::TypeDecl& cls,
                                                    std::vector<analysis::TypeDecl> objects) {
    if (objects.empty()) return std::nullopt;
    for (const auto& object : objects) {
        if (object.fileUri == cls.fileUri) return object;
    }
    internal::orderForReference(objects, cls.fileUri);
    return objects.front();
}

} // namespace

TypeHierarchyHandler::TypeHierarchyHandler(DocumentManager* docMgr,
                                           std::shared_ptr<analysis::WorkspaceSymbolIndex> workspaceIndex)
    : documentManager_(docMgr), workspaceIndex_(std::move(workspaceIndex)) {}

std::string TypeHierarchyHandler::describe(const analysis::TypeDecl& decl) {
    std::string out = decl.kind == analysis::TypeDeclKind::Interface ? "interface " : "class ";
    out += decl.name;
    if (!decl.genericParams.empty()) {
        out += "<";
        for (std::size_t i = 0; i < decl.genericParams.size(); ++i) {
            if (i > 0) out += ", ";
            out += decl.genericParams[i];
        }
        out += ">";
    }
    return out;
}

std::vector<TypeHierarchyItem> TypeHierarchyHandler::prepare(const std::string& uri, const Position& position) const {
    const auto* doc = documentManager_->getDocument(uri);
    if (!doc || !workspaceIndex_) return {};
    workspaceIndex_->waitForReady(std::chrono::milliseconds(200));

    const std::string word = documentManager_->getWordAtPosition(uri, position.line, position.character);
    if (word.empty()) return {};
    const auto& graph = workspaceIndex_->typeGraph();
    const std::string name = internal::unaliasedTypeName(*doc, word);  // `import { Shape as Sh }`
    const auto decls = graph.findTypes(name);
    if (decls.empty()) return {};

    // The declaration this document sees: its own, else the imported one;
    // failing both, every declaration, the likeliest first (the editor opens
    // the first item).
    const std::string docUri = UriUtils::canonicalFileUri(uri);
    std::string preferred = docUri;
    if (std::none_of(decls.begin(), decls.end(), [&](const analysis::TypeDecl& d) { return d.fileUri == docUri; })) {
        preferred = internal::declaredTypeUri(*doc, graph, name);
    }
    auto chosen = internal::declarationsOf(graph, name, preferred);
    internal::orderForReference(chosen, docUri);
    std::vector<TypeHierarchyItem> out;
    for (const auto& decl : chosen) out.push_back(itemFor(decl, describe(decl)));
    return out;
}

std::vector<TypeHierarchyItem> TypeHierarchyHandler::supertypes(const TypeHierarchyItem& item) const {
    const auto decl = declarationOf(item);
    if (!decl) return {};
    const auto& graph = workspaceIndex_->typeGraph();

    std::vector<TypeHierarchyItem> out;
    std::unordered_set<std::string> seen;
    // A class without `extends` extends the implicit Object (never Object itself).
    if (decl->kind == analysis::TypeDeclKind::Class && decl->name != kObject && !hasExtends(*decl)) {
        if (auto object = implicitObjectFor(*decl, graph.findTypes(kObject))) {
            appendOnce(out, seen, *object, "class Object (implicit)");
        }
    }
    for (const auto& edge : decl->supertypes) {
        for (const auto& parent : internal::declarationsOf(graph, edge.name, edge.uriHint)) {
            appendOnce(out, seen, parent, edge.spelling);
        }
    }
    return out;
}

std::vector<TypeHierarchyItem> TypeHierarchyHandler::subtypes(const TypeHierarchyItem& item) const {
    const auto decl = declarationOf(item);
    if (!decl) return {};
    const auto& graph = workspaceIndex_->typeGraph();

    std::vector<TypeHierarchyItem> out;
    std::unordered_set<std::string> seen;
    for (const auto& child : graph.directSubtypes(decl->name, decl->fileUri)) appendOnce(out, seen, child, describe(child));
    if (decl->kind == analysis::TypeDeclKind::Class && decl->name == kObject) {
        // The root classes whose implicit Object is this one (supertypes' rule).
        const auto objects = graph.findTypes(kObject);
        for (const auto& root : graph.rootClasses()) {
            const auto object = implicitObjectFor(root, objects);
            if (object && sameDecl(*object, *decl)) appendOnce(out, seen, root, describe(root));
        }
    }
    return out;
}

// The declaration an item names: `data` {name, uri} when the client echoed
// it back, else the item's own name and uri.
std::optional<analysis::TypeDecl> TypeHierarchyHandler::declarationOf(const TypeHierarchyItem& item) const {
    if (!workspaceIndex_) return std::nullopt;
    std::string name = item.name;
    std::string uri = item.uri;
    if (item.data && item.data->is_object()) {
        const json& data = *item.data;
        if (data.contains("name") && data["name"].is_string()) name = data["name"].get<std::string>();
        if (data.contains("uri") && data["uri"].is_string()) uri = data["uri"].get<std::string>();
    }
    const auto decls = workspaceIndex_->typeGraph().findTypes(name);
    const std::string canonical = uri.empty() ? std::string{} : UriUtils::canonicalFileUri(uri);
    for (const auto& decl : decls) {
        if (decl.fileUri == canonical) return decl;
    }
    if (decls.size() == 1) return decls.front();
    return std::nullopt;
}

} // namespace mtype::lsp
