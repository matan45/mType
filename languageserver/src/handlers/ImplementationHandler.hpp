#pragma once

#include <memory>
#include <string>
#include <vector>
#include "../utils/LSPTypes.hpp"
#include "../DocumentManager.hpp"
#include "../analysis/DeclarationAtCursor.hpp"
#include "../analysis/TypeMemberMatcher.hpp"
#include "../analysis/WorkspaceSymbolIndex.hpp"

namespace mtype::lsp {

// MYT-433 — textDocument/implementation over the workspace type graph
// (MYT-432), so implementations in files the editor hasn't opened count.
//
//   - On a type name: every transitive subtype (classes extending it,
//     classes implementing it, interfaces extending it).
//   - On a method declaration in a class or interface: the concrete
//     methods below its owner that override or implement it.
//   - On a method call `recv.m(...)`: the same for the receiver's static
//     type, plus the concrete method that type has or inherits itself.
//
// A method matches by name and arity, and by parameter types (substituted
// through each `extends` / `implements` clause) when the base's are known.
// Abstract methods, interface signatures and static methods are never
// implementations. Always a list, empty when there is nothing to show.
class ImplementationHandler {
public:
    ImplementationHandler(DocumentManager* docMgr,
                          std::shared_ptr<analysis::WorkspaceSymbolIndex> workspaceIndex);

    std::vector<Location> handleImplementation(const std::string& uri, const Position& position) const;

private:
    // The method implementations are looked for, and where to start.
    struct MethodTarget {
        std::string typeName;    // the base type: the owner, or the receiver's static type
        std::string typeUri;     // its declaring file when known (canonical), else ""
        analysis::MethodShape shape;
        bool includeOwnConcrete = false;  // a call site: the base's own (or inherited) concrete method too
    };

    std::vector<Location> declarationImplementations(const analysis::MethodDeclaration& decl,
                                                     const std::string& uri) const;
    std::vector<Location> callImplementations(const Document& doc, const Position& position,
                                              const std::string& word, bool& handled) const;
    std::vector<Location> typeImplementations(const Document& doc, const std::string& uri,
                                              const std::string& word) const;
    std::vector<Location> methodImplementations(const MethodTarget& target) const;
    void appendOwnConcrete(const MethodTarget& target, std::vector<Location>& out) const;
    void applyOwnMethod(MethodTarget& target, int preferLine) const;

    DocumentManager* documentManager_;
    std::shared_ptr<analysis::WorkspaceSymbolIndex> workspaceIndex_;
};

} // namespace mtype::lsp
