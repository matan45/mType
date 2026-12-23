#include "TypeGraphQueries.hpp"

#include "../../analysis/ImportProximity.hpp"
#include "../../imports/ImportStatements.hpp"
#include "../../utils/PathText.hpp"
#include "../../utils/UriUtils.hpp"

#include <algorithm>
#include <filesystem>
#include <system_error>
#include <tuple>

namespace fs = std::filesystem;

namespace mtype::lsp::internal
{
    std::string declaredTypeUri(const Document& doc, const analysis::WorkspaceTypeGraph& graph,
                                const std::string& typeName)
    {
        auto it = doc.symbolLocations.find(typeName);
        if (it == doc.symbolLocations.end() || it->second.uri.empty()) return {};
        const std::string& where = it->second.uri;
        const bool isUri = where.rfind("file:", 0) == 0;
        const std::string uri = UriUtils::canonicalFileUri(isUri ? where : UriUtils::filePathToUri(where));

        const auto decls = graph.findTypes(typeName);
        for (const auto& decl : decls) {
            if (decl.fileUri == uri) return uri;
        }
        // The same file under the graph's spelling of it.
        const fs::path file = PathText::toPath(UriUtils::uriToFilePath(uri));
        for (const auto& decl : decls) {
            std::error_code ec;
            if (fs::equivalent(PathText::toPath(UriUtils::uriToFilePath(decl.fileUri)), file, ec)) return decl.fileUri;
        }
        return uri;
    }

    std::string unaliasedTypeName(const Document& doc, const std::string& name)
    {
        for (const auto& st : imports::scanImports(doc.tokens, doc.content)) {
            for (const auto& imported : st.names) {
                if (!imported.alias.empty() && imported.alias == name) return imported.name;
            }
        }
        return name;
    }

    void orderForReference(std::vector<analysis::TypeDecl>& decls, const std::string& fromUri)
    {
        const std::string fromPath = fromUri.empty() ? std::string{} : UriUtils::uriToFilePath(fromUri);
        auto key = [&fromPath](const analysis::TypeDecl& d) {
            const bool namedFile = PathText::toUtf8(PathText::toPath(UriUtils::uriToFilePath(d.fileUri)).stem()) == d.name;
            return std::make_tuple(!namedFile, analysis::importProximity(d.fileUri, fromPath), d.fileUri);
        };
        std::stable_sort(decls.begin(), decls.end(),
                         [&key](const analysis::TypeDecl& a, const analysis::TypeDecl& b) { return key(a) < key(b); });
    }

    std::vector<analysis::TypeDecl> declarationsOf(const analysis::WorkspaceTypeGraph& graph,
                                                   const std::string& name,
                                                   const std::string& preferredUri)
    {
        auto all = graph.findTypes(name);
        if (preferredUri.empty()) return all;
        for (const auto& decl : all) {
            if (decl.fileUri == preferredUri) return {decl};
        }
        return all;
    }

    const analysis::SupertypeEdge* edgeTo(const analysis::TypeDecl& child, const analysis::TypeDecl& parent)
    {
        const analysis::SupertypeEdge* byName = nullptr;
        for (const auto& edge : child.supertypes) {
            if (edge.name != parent.name) continue;
            if (edge.uriHint == parent.fileUri) return &edge;
            if (!byName) byName = &edge;
        }
        return byName;
    }

    Location nameLocation(const std::string& fileUri, const Range& nameRange)
    {
        Location loc;
        loc.uri = fileUri;
        loc.range = nameRange;
        return loc;
    }
}
