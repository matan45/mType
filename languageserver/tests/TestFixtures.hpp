#pragma once

#include "LspTestHarness.hpp"
#include "../src/DocumentManager.hpp"
#include "../src/analysis/WorkspaceSymbolIndex.hpp"
#include "../src/utils/LSPTypes.hpp"
#include "../src/utils/LspDiagnosticConverter.hpp"

#include <memory>
#include <string>

namespace mtype::lsp::test {

// Creates a DocumentManager with a single document opened and parsed.
// Returns a unique_ptr because DocumentManager is non-copyable (owns unique_ptr<ImportResolver>).
inline std::unique_ptr<DocumentManager> makeDocManager(const std::string& uri, const std::string& source) {
    auto docMgr = std::make_unique<DocumentManager>();
    docMgr->openDocument(uri, source, 1);
    docMgr->parseDocument(uri);
    return docMgr;
}

// The errors of the document, one a line: 1-based line and column, message.
inline std::string errorsOf(const std::string& source, const std::string& uri = "file:///errors.mt") {
    auto docMgr = makeDocManager(uri, source);
    std::string text;
    for (const auto& d : docMgr->getDocument(uri)->diagnostics) {
        const auto lsp = toLspDiagnostic(d, uri);
        if (lsp.severity != 1) continue;
        text += std::to_string(lsp.range.start.line + 1) + ":" + std::to_string(lsp.range.start.character + 1) +
                ": " + lsp.message + "\n";
    }
    return text;
}

inline void requireErrors(const std::string& source, const std::string& expected,
                          const std::string& uri = "file:///errors.mt") {
    const std::string errors = errorsOf(source, uri);
    require(errors == expected, "expected:\n" + expected + "got:\n" + errors);
}

// Builds an LSP Diagnostic with a data blob containing the exceptionType.
inline Diagnostic makeDiagnostic(const Range& range,
                                  const std::string& message,
                                  const std::string& exceptionType = "") {
    Diagnostic diag;
    diag.range = range;
    diag.severity = 1;
    diag.message = message;
    if (!exceptionType.empty()) {
        diag.data = nlohmann::json{{"exceptionType", exceptionType}};
    }
    return diag;
}

// Builds an LSP Diagnostic with a suggestions data blob for typo fixes.
// All values are constructed via nlohmann::json objects (not string
// concatenation), so special characters in suggestions are properly escaped.
inline Diagnostic makeDiagnosticWithSuggestions(
    const Range& range,
    const std::string& message,
    const std::vector<std::string>& suggestions) {
    Diagnostic diag;
    diag.range = range;
    diag.severity = 1;
    diag.message = message;
    nlohmann::json sugArr = nlohmann::json::array();
    for (const auto& s : suggestions) {
        nlohmann::json entry;
        entry["label"] = "did you mean '" + s + "'?";
        sugArr.push_back(std::move(entry));
    }
    nlohmann::json data;
    data["suggestions"] = std::move(sugArr);
    diag.data = std::move(data);
    return diag;
}

// Builds an LSP Diagnostic carrying a single structured suggestion: a
// human label plus an explicit list of {range, newText} edits. Mirrors
// the shape that LspDiagnosticConverter writes into
// `data.suggestions[*]` when the producer (e.g. ExceptionConverter)
// attached precise edits to the core Suggestion. Used by the MYT-364
// regression tests to assert the action handler honours those edits
// instead of synthesising its own range via wordRangeAt.
inline Diagnostic makeDiagnosticWithStructuredEdits(
    const Range& range,
    const std::string& message,
    const std::string& label,
    const std::vector<TextEdit>& edits) {
    Diagnostic diag;
    diag.range = range;
    diag.severity = 1;
    diag.message = message;
    nlohmann::json entry;
    entry["label"] = label;
    nlohmann::json editsArr = nlohmann::json::array();
    for (const auto& e : edits) {
        nlohmann::json ej;
        ej["start"] = {
            {"line", e.range.start.line},
            {"character", e.range.start.character}
        };
        ej["end"] = {
            {"line", e.range.end.line},
            {"character", e.range.end.character}
        };
        ej["newText"] = e.newText;
        editsArr.push_back(std::move(ej));
    }
    entry["edits"] = std::move(editsArr);
    nlohmann::json sugArr = nlohmann::json::array();
    sugArr.push_back(std::move(entry));
    nlohmann::json data;
    data["suggestions"] = std::move(sugArr);
    diag.data = std::move(data);
    return diag;
}

} // namespace mtype::lsp::test
