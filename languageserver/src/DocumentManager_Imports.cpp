#include "DocumentManager.hpp"
#include "analysis/ImportResolver.hpp"
#include "utils/ImportPathResolver.hpp"
#include "utils/UriUtils.hpp"

// MYT-442 — import queries, for Organize Imports and the import graph, and which
// documents an edit makes stale. Split from DocumentManager.cpp, which owns the parse.

namespace mtype::lsp {

std::optional<std::unordered_set<std::string>> DocumentManager::importVisibleNames(
    const std::string& uri, const std::string& importPath) {
    if (!importResolver_ || !getDocument(uri)) {
        return std::nullopt;
    }
    return importResolver_->visibleNamesThrough(UriUtils::uriToFilePath(uri), importPath);
}

std::string DocumentManager::importedFile(const std::string& filePath, const std::string& importPath) const {
    return importResolver_ ? importResolver_->importedFile(filePath, importPath) : "";
}

void DocumentManager::setOpenBuffer(const std::string& uri, const std::string& content) {
    const std::string path = UriUtils::uriToFilePath(uri);
    if (!importResolver_->setOpenBuffer(path, content)) return;
    const std::string file = utils::normalizeImportPath(path);
    for (const auto& [other, doc] : documents_) {
        if (other == uri || doc->diskSnapshot || doc->importSummary.files.count(file) == 0) continue;
        doc->importsChanged = true;
    }
}

std::optional<std::string> DocumentManager::staleImporter() const {
    for (const auto& [uri, doc] : documents_) {
        if (doc->importsChanged) return uri;
    }
    return std::nullopt;
}

} // namespace mtype::lsp
