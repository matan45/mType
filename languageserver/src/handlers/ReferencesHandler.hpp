#pragma once

#include <memory>
#include <string>
#include <vector>
#include "../utils/LSPTypes.hpp"
#include "../DocumentManager.hpp"
#include "../analysis/WorkspaceSymbolIndex.hpp"
#include "../protocol/CancellationToken.hpp"

namespace mtype::lsp {

// Find-references handler for textDocument/references.
//
// Methods, functions and constructors are matched against the parsed AST, so
// that a search for `Foo.bar` only returns `Foo.bar` (and what overrides or
// implements it), not every `bar` token. For a class or interface every
// identifier with its name counts besides: type annotations, extends /
// implements clauses and imports. For a variable it is a textual scan of its
// own file; its scope is not looked at (rename owns that).
//
// Searched are the open documents and the workspace files that have the name
// in their text (analysis::ReferenceCandidates).
class ReferencesHandler {
public:
    ReferencesHandler(DocumentManager* docMgr,
                      std::shared_ptr<analysis::WorkspaceSymbolIndex> workspaceIndex = nullptr);

    std::vector<Location> handleReferences(
        const std::string& uri,
        const Position& position,
        bool includeDeclaration,
        const CancellationToken& cancellation = CancellationToken::none()
    );

private:
    DocumentManager* documentManager_;
    std::shared_ptr<analysis::WorkspaceSymbolIndex> workspaceIndex_;
};

} // namespace mtype::lsp
