#pragma once

#include "../src/DocumentManager.hpp"
#include "../src/analysis/WorkspaceSymbolIndex.hpp"
#include "../src/utils/UriUtils.hpp"
#include "LspTestHarness.hpp"
#include "TempDir.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <system_error>
#include <vector>

namespace mtype::lsp::test {

// MYT-433 / MYT-435 — a workspace on disk, indexed like the server's
// (closed files included), with one file open in a DocumentManager.
struct NavigationFixture {
    TempDir dir;
    std::shared_ptr<analysis::WorkspaceSymbolIndex> index = std::make_shared<analysis::WorkspaceSymbolIndex>();
    DocumentManager docMgr;
    std::map<std::string, std::string> files;
    std::filesystem::path root = dir.path();  // the workspace as the client spells it
    std::string storeDir;                     // where write() puts files, under dir

    void write(const std::string& relativePath, const std::string& text) {
        files[relativePath] = text;
        dir.createFile(storeDir.empty() ? relativePath : storeDir + "/" + relativePath, text);
    }

    // Spells the workspace through a directory link (<dir>/link -> <dir>/real),
    // the way CI temp directories are spelled: macOS /var is /private/var, a
    // Windows runner's temp is under the 8.3 name RUNNER~1. Call before
    // write(). False when this machine can't create the link (Windows without
    // Developer Mode or admin rights).
    bool rootThroughLink() {
        const std::filesystem::path real = std::filesystem::path(dir.path()) / "real";
        const std::filesystem::path link = std::filesystem::path(dir.path()) / "link";
        std::error_code ec;
        std::filesystem::create_directories(real, ec);
        if (!ec) std::filesystem::create_directory_symlink(real, link, ec);
        if (ec) return false;
        storeDir = "real";
        root = link;
        return true;
    }

    std::string uriOf(const std::string& relativePath) const {
        return UriUtils::filePathToUri((root / relativePath).string());
    }

    // Indexes the workspace, then opens and parses `relativePath`; its URI.
    std::string open(const std::string& relativePath) {
        index->buildFromWorkspace(root.string());
        const std::string uri = uriOf(relativePath);
        docMgr.openDocument(uri, files.at(relativePath), 1);
        docMgr.parseDocument(uri);
        return uri;
    }
};

// A free name for what stands there; that of a type needs a capital letter.
inline std::string newNameAt(NavigationFixture& f, const std::string& uri, const Position& at) {
    const std::string word = f.docMgr.getWordAtPosition(uri, at.line, at.character);
    return !word.empty() && std::isupper(static_cast<unsigned char>(word.front())) ? "Renamed" : "renamed";
}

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
