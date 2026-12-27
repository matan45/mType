#pragma once

#include "../../DocumentManager.hpp"
#include "../../analysis/TypeGraphFacts.hpp"
#include "../../analysis/WorkspaceTypeGraph.hpp"

#include <string>
#include <vector>

// MYT-433 / MYT-435 — lookups Go to Implementation and Type Hierarchy share
// on top of the workspace type graph.
namespace mtype::lsp::internal
{
    // The URI of the file `doc` sees `typeName` declared in (the document
    // itself, or the file an import brought it from), spelled as the graph
    // keys that file. "" when the document doesn't know the name (the graph
    // then matches every declaration of it). Imported symbols record the
    // file's weakly_canonical path, while the graph keys each file by the
    // path the workspace scan found it under: a root reached through a link
    // or a short name (macOS /var -> /private/var, Windows RUNNER~1) spells
    // the same file two ways, so the graph's declaration of the same file
    // wins.
    std::string declaredTypeUri(const Document& doc, const analysis::WorkspaceTypeGraph& graph,
                                const std::string& typeName);

    // The type an import alias stands for: `Shape` for `Sh` when the document
    // has `import { Shape as Sh } ...`. Any other name comes back unchanged.
    // The graph knows types by their declared names only. For a single name:
    // ImportAliases answers for all those of a document.
    std::string unaliasedTypeName(const Document& doc, const std::string& name);

    // Same-named declarations ordered best first for a reference from the
    // file `fromUri`: one in a file named after the type (`Name.mt`, the
    // stdlib's convention) before one declared among other code (a test
    // fixture's own `class Object {}`), then the nearest (ImportProximity),
    // then by URI.
    void orderForReference(std::vector<analysis::TypeDecl>& decls, const std::string& fromUri);

    // `name`'s declaration in `preferredUri` when there is one there,
    // otherwise every declaration of the name.
    std::vector<analysis::TypeDecl> declarationsOf(const analysis::WorkspaceTypeGraph& graph,
                                                   const std::string& name,
                                                   const std::string& preferredUri);

    // The `extends` / `implements` edge of `child` that points at `parent`,
    // or null (the graph found the link by name, but the clause is gone).
    const analysis::SupertypeEdge* edgeTo(const analysis::TypeDecl& child, const analysis::TypeDecl& parent);

    // The LSP location of a graph declaration's / member's name.
    Location nameLocation(const std::string& fileUri, const Range& nameRange);
}
