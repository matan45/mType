#include "DocumentManager.hpp"
#include "analysis/ImportResolver.hpp"
#include "utils/UriUtils.hpp"

// MYT-442 — import queries, for Organize Imports and the import graph. Split from
// DocumentManager.cpp, which owns the parse.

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

} // namespace mtype::lsp
