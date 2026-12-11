#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "../utils/LSPTypes.hpp"
#include "../utils/TypeHierarchyItem.hpp"
#include "../DocumentManager.hpp"
#include "../analysis/WorkspaceSymbolIndex.hpp"

namespace mtype::lsp {

// MYT-435 — the type hierarchy requests, over the workspace type graph
// (MYT-432), so supertypes and subtypes in files the editor hasn't opened
// count.
//
//   - prepare: the class or interface named at the cursor (a declaration or
//     a use). When several files declare the name, the one the document
//     sees: its own, else the one it imports; else all of them.
//   - supertypes: the `extends` and `implements` targets, each item's detail
//     the clause as written (`Container<T>`). A class without `extends`
//     also gets the implicit `Object`, when the workspace declares one
//     (the stdlib's Object.mt). Interfaces never reach Object.
//   - subtypes: the types that extend or implement it; `Object`'s are also
//     every class declared without `extends`.
//
// Items carry `data` = {kind, name, uri}. Empty lists, never errors.
class TypeHierarchyHandler {
public:
    TypeHierarchyHandler(DocumentManager* docMgr,
                         std::shared_ptr<analysis::WorkspaceSymbolIndex> workspaceIndex);

    std::vector<TypeHierarchyItem> prepare(const std::string& uri, const Position& position) const;
    std::vector<TypeHierarchyItem> supertypes(const TypeHierarchyItem& item) const;
    std::vector<TypeHierarchyItem> subtypes(const TypeHierarchyItem& item) const;

    // `class Box<T>` / `interface Shape`.
    static std::string describe(const analysis::TypeDecl& decl);

private:
    std::optional<analysis::TypeDecl> declarationOf(const TypeHierarchyItem& item) const;

    DocumentManager* documentManager_;
    std::shared_ptr<analysis::WorkspaceSymbolIndex> workspaceIndex_;
};

} // namespace mtype::lsp
