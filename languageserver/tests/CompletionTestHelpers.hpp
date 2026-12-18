#pragma once

// Completion test helpers shared by CompletionHandlerTestSuite (where they
// started), CompletionParseTestSuite and ScopeResolverTestSuite (MYT-427).

#include "../src/handlers/CompletionHandler.hpp"
#include "../src/DocumentManager.hpp"
#include "../src/utils/LSPTypes.hpp"
#include "../src/utils/UriUtils.hpp"
#include "LspTestHarness.hpp"
#include "RepoRoot.hpp"
#include "TestFixtures.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace mtype::lsp::test {

inline bool hasItemWithLabel(const std::vector<CompletionItem>& items, const std::string& label) {
    return std::any_of(items.begin(), items.end(),
        [&](const CompletionItem& item) { return item.label == label; });
}

inline bool hasItemWithKind(const std::vector<CompletionItem>& items, const std::string& label, int kind) {
    return std::any_of(items.begin(), items.end(),
        [&](const CompletionItem& item) { return item.label == label && item.kind == kind; });
}

inline const CompletionItem* findItemWithLabel(const std::vector<CompletionItem>& items, const std::string& label) {
    auto it = std::find_if(items.begin(), items.end(),
        [&](const CompletionItem& item) { return item.label == label; });
    return it == items.end() ? nullptr : &(*it);
}

inline const CompletionItem* findAutoImportItem(
    const std::vector<CompletionItem>& items,
    const std::string& label) {
    auto it = std::find_if(items.begin(), items.end(),
        [&](const CompletionItem& item) {
            return item.label == label
                && item.detail.has_value()
                && item.detail->find("Auto-import") == 0;
        });
    return it == items.end() ? nullptr : &(*it);
}

inline bool detailContains(const CompletionItem* item, const std::string& text) {
    return item && item->detail && item->detail->find(text) != std::string::npos;
}

inline std::size_t countLabel(const std::vector<CompletionItem>& items, const std::string& label) {
    return static_cast<std::size_t>(std::count_if(items.begin(), items.end(),
        [&](const CompletionItem& item) { return item.label == label; }));
}

inline std::vector<CompletionItem> completeAt(const std::string& uri, const std::string& source, Position at) {
    auto docMgr = makeDocManager(uri, source);
    CompletionHandler handler(docMgr.get());
    return handler.handleCompletion(uri, at);
}

// MYT-427 — a fixture with exactly one `|` caret marker (so fixtures must not
// use `||`): the text without it, and the marker's 0-based LSP position.
struct MarkedSource {
    std::string text;
    Position caret;
};

inline MarkedSource withCaret(const std::string& marked) {
    const auto at = marked.find('|');
    require(at != std::string::npos && marked.find('|', at + 1) == std::string::npos,
        "fixture needs exactly one '|' caret marker");
    MarkedSource result{marked.substr(0, at) + marked.substr(at + 1), {0, 0}};
    for (std::size_t i = 0; i < at; ++i) {
        if (marked[i] == '\n') {
            ++result.caret.line;
            result.caret.character = 0;
        } else {
            ++result.caret.character;
        }
    }
    return result;
}

// Opens `marked` (caret removed) as a fresh document — which may never parse —
// and completes at the caret.
inline std::vector<CompletionItem> completeMarked(const std::string& uri, const std::string& marked) {
    const auto source = withCaret(marked);
    return completeAt(uri, source.text, source.caret);
}

// The editor flow mid-edit: the document parsed as `goodSource` (version 1),
// then changed to the half-typed `brokenMarked` (version 2) whose parse
// fails, so the environment and AST are the last good ones. Completes at the
// caret of `brokenMarked`.
inline std::vector<CompletionItem> completeAfterEdit(const std::string& uri,
                                                     const std::string& goodSource,
                                                     const std::string& brokenMarked) {
    const auto broken = withCaret(brokenMarked);
    auto docMgr = makeDocManager(uri, goodSource);
    require(docMgr->updateDocument(uri, broken.text, 2) == UpdateResult::Applied,
        "the broken edit should apply");
    CompletionHandler handler(docMgr.get());
    return handler.handleCompletion(uri, broken.caret);
}

// MYT-580 / MYT-555: a document that sits (unsaved) in the repository's
// fixture tree, so its imports ("../../lib/...") resolve against the real
// standard library in mType/tests/testFiles/lib.
inline std::string stdlibProbeUri() {
    const auto root = findRepoRoot();
    require(root.has_value(), "cannot find mType/tests/testFiles/lib above the working directory");
    const auto probe = *root / "mType" / "tests" / "testFiles" / "collections" / "pass"
        / "__myt580_completion_probe__.mt";
    return UriUtils::filePathToUri(probe.string());
}

inline std::vector<CompletionItem> completeAgainstStdlib(const std::string& source, Position at) {
    return completeAt(stdlibProbeUri(), source, at);
}

// The same with a '|' caret marker (see withCaret).
inline std::vector<CompletionItem> completeAgainstStdlibMarked(const std::string& marked) {
    return completeMarked(stdlibProbeUri(), marked);
}

// completeAfterEdit against the real standard library.
inline std::vector<CompletionItem> completeAgainstStdlibAfterEdit(const std::string& goodSource,
                                                                  const std::string& brokenMarked) {
    return completeAfterEdit(stdlibProbeUri(), goodSource, brokenMarked);
}

} // namespace mtype::lsp::test
