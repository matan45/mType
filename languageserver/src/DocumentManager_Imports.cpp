#include "DocumentManager.hpp"
#include "analysis/ImportResolver.hpp"
#include "utils/UriUtils.hpp"

// MYT-442 — import queries for Organize Imports. Split from
// DocumentManager.cpp, which owns the parse.

namespace mtype::lsp {

std::optional<std::unordered_set<std::string>> DocumentManager::importVisibleNames(
    const std::string& uri, const std::string& importPath) {
    if (!importResolver_ || !getDocument(uri)) {
        return std::nullopt;
    }
    return importResolver_->visibleNamesThrough(UriUtils::uriToFilePath(uri), importPath);
}

} // namespace mtype::lsp
