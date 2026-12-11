#pragma once

#include "../src/DocumentManager.hpp"
#include "../src/analysis/WorkspaceSymbolIndex.hpp"
#include "../src/utils/UriUtils.hpp"
#include "LspTestHarness.hpp"
#include "TempDir.hpp"

#include <algorithm>
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace mtype::lsp::test {

// MYT-433 / MYT-435 — a workspace on disk, indexed like the server's
// (closed files included), with one file open in a DocumentManager.
struct NavigationFixture {
    TempDir dir;
    std::shared_ptr<analysis::WorkspaceSymbolIndex> index = std::make_shared<analysis::WorkspaceSymbolIndex>();
    DocumentManager docMgr;
    std::map<std::string, std::string> files;

    void write(const std::string& relativePath, const std::string& text) {
        files[relativePath] = text;
        dir.createFile(relativePath, text);
    }

    std::string uriOf(const std::string& relativePath) const {
        return UriUtils::filePathToUri((std::filesystem::path(dir.path()) / relativePath).string());
    }

    // Indexes the workspace, then opens and parses `relativePath`; its URI.
    std::string open(const std::string& relativePath) {
        index->buildFromWorkspace(dir.path());
        const std::string uri = uriOf(relativePath);
        docMgr.openDocument(uri, files.at(relativePath), 1);
        docMgr.parseDocument(uri);
        return uri;
    }
};

// "Circle.mt:2" for a location: its file name and 0-based line.
inline std::string fileAndLine(const std::string& uri, int line) {
    return std::filesystem::path(UriUtils::uriToFilePath(uri)).filename().string() + ":" + std::to_string(line);
}

inline std::string joinedList(const std::vector<std::string>& items) {
    std::string out = "[";
    for (std::size_t i = 0; i < items.size(); ++i) out += (i ? ", " : "") + items[i];
    return out + "]";
}

inline void requireSameSet(std::vector<std::string> actual, std::vector<std::string> expected, const std::string& what) {
    std::sort(actual.begin(), actual.end());
    std::sort(expected.begin(), expected.end());
    require(actual == expected, what + ": expected " + joinedList(expected) + ", got " + joinedList(actual));
}

} // namespace mtype::lsp::test
