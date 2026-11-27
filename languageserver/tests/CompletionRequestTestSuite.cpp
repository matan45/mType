#include "CompletionRequestTestSuite.hpp"
#include "../src/handlers/CompletionRequest.hpp"
#include "../src/handlers/CompletionHandler.hpp"
#include "../src/DocumentManager.hpp"
#include <sstream>
#include <stdexcept>

namespace mtype::lsp::test {

namespace {

const char* kFailureMarker = "[mtype-lsp] textDocument/completion failed";

json validParams() {
    return json{
        {"textDocument", {{"uri", "file:///test/a.mt"}}},
        {"position", {{"line", 3}, {"character", 7}}}
    };
}

CompletionItem itemLabelled(const std::string& label) {
    CompletionItem item;
    item.label = label;
    item.kind = static_cast<int>(CompletionItemKind::Variable);
    return item;
}

void requireEmptyArray(const json& result, const std::string& what) {
    require(result.is_array(), what + ": expected a JSON array, got " + result.dump());
    require(result.empty(), what + ": expected [], got " + result.dump());
}

void requireEmptyWithoutProvider(const json& params, const std::string& what) {
    std::ostringstream log;
    bool called = false;
    json result = completionResponse(params,
        [&called](const std::string&, const Position&) {
            called = true;
            return std::vector<CompletionItem>{};
        },
        log);
    requireEmptyArray(result, what);
    require(!called, what + ": the provider must not be called");
    require(log.str().find(kFailureMarker) != std::string::npos,
        what + ": expected the failure to be logged, log was '" + log.str() + "'");
}

} // namespace

void CompletionRequestTestSuite::registerTests(LspTestHarness& harness) {

    // === WELL-FORMED REQUEST ===

    harness.addTest("well-formed params pass uri and position to the provider", []() {
        std::ostringstream log;
        std::string seenUri;
        Position seenPosition{-1, -1};
        json result = completionResponse(validParams(),
            [&](const std::string& uri, const Position& position) {
                seenUri = uri;
                seenPosition = position;
                return std::vector<CompletionItem>{itemLabelled("alpha"), itemLabelled("beta")};
            },
            log);

        require(seenUri == "file:///test/a.mt", "uri not passed through, got '" + seenUri + "'");
        require(seenPosition.line == 3 && seenPosition.character == 7, "position not passed through");
        require(result.is_array() && result.size() == 2, "expected 2 items, got " + result.dump());
        require(result[0].at("label") == "alpha" && result[1].at("label") == "beta",
            "items must keep the provider's order, got " + result.dump());
        require(log.str().empty(), "a successful request must not log, log was '" + log.str() + "'");
    });

    harness.addTest("provider returning nothing yields []", []() {
        std::ostringstream log;
        json result = completionResponse(validParams(),
            [](const std::string&, const Position&) { return std::vector<CompletionItem>{}; },
            log);
        requireEmptyArray(result, "no items");
        require(log.str().empty(), "an empty answer is not a failure");
    });

    // === MALFORMED PARAMS ===

    harness.addTest("missing textDocument returns []", []() {
        json params = validParams();
        params.erase("textDocument");
        requireEmptyWithoutProvider(params, "missing textDocument");
    });

    harness.addTest("missing textDocument.uri returns []", []() {
        json params = validParams();
        params["textDocument"].erase("uri");
        requireEmptyWithoutProvider(params, "missing uri");
    });

    harness.addTest("missing position returns []", []() {
        json params = validParams();
        params.erase("position");
        requireEmptyWithoutProvider(params, "missing position");
    });

    harness.addTest("non-object params return []", []() {
        requireEmptyWithoutProvider(json(nullptr), "null params");
        requireEmptyWithoutProvider(json::array({1, 2}), "array params");
        requireEmptyWithoutProvider(json("text"), "string params");
    });

    harness.addTest("non-string uri returns []", []() {
        json params = validParams();
        params["textDocument"]["uri"] = 42;
        requireEmptyWithoutProvider(params, "numeric uri");
    });

    harness.addTest("non-integer position fields return []", []() {
        json params = validParams();
        params["position"]["line"] = "three";
        requireEmptyWithoutProvider(params, "string line");

        params = validParams();
        params["position"] = json::array({3, 7});
        requireEmptyWithoutProvider(params, "array position");
    });

    harness.addTest("negative position returns [] without calling the provider", []() {
        json params = validParams();
        params["position"]["character"] = -1;
        requireEmptyWithoutProvider(params, "negative character");

        params = validParams();
        params["position"]["line"] = -5;
        requireEmptyWithoutProvider(params, "negative line");
    });

    // === PROVIDER FAILURES ===

    harness.addTest("provider std::exception returns [] and logs it", []() {
        std::ostringstream log;
        json result = completionResponse(validParams(),
            [](const std::string&, const Position&) -> std::vector<CompletionItem> {
                throw std::runtime_error("boom in handler");
            },
            log);
        requireEmptyArray(result, "throwing provider");
        require(log.str().find(kFailureMarker) != std::string::npos,
            "expected the failure marker in the log, got '" + log.str() + "'");
        require(log.str().find("boom in handler") != std::string::npos,
            "expected the exception message in the log, got '" + log.str() + "'");
    });

    harness.addTest("provider non-standard throw returns []", []() {
        std::ostringstream log;
        json result = completionResponse(validParams(),
            [](const std::string&, const Position&) -> std::vector<CompletionItem> {
                throw 7;
            },
            log);
        requireEmptyArray(result, "non-standard throw");
        require(log.str().find(kFailureMarker) != std::string::npos,
            "expected the failure marker in the log, got '" + log.str() + "'");
    });

    harness.addTest("empty provider function returns []", []() {
        std::ostringstream log;
        json result = completionResponse(validParams(), CompletionProvider{}, log);
        requireEmptyArray(result, "empty std::function");
    });

    // === REAL HANDLER ===

    harness.addTest("real CompletionHandler on an unknown document returns an array", []() {
        DocumentManager docMgr;
        CompletionHandler handler(&docMgr);
        std::ostringstream log;
        json params = {
            {"textDocument", {{"uri", "file:///test/not-open.mt"}}},
            {"position", {{"line", 0}, {"character", 0}}}
        };
        json result = completionResponse(params,
            [&handler](const std::string& uri, const Position& position) {
                return handler.handleCompletion(uri, position);
            },
            log);
        require(result.is_array(), "expected a JSON array, got " + result.dump());
    });
}

} // namespace mtype::lsp::test
