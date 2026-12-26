#include "ProtocolTestSuite.hpp"
#include "LspSession.hpp"

namespace mtype::lsp::test {

namespace {

const std::string kUri = "file:///test/protocol.mt";

json documentParams() {
    return json{{"textDocument", {{"uri", kUri}}}};
}

json expectedCapabilities() {
    return json::parse(R"({
        "callHierarchyProvider": true,
        "codeActionProvider": {"codeActionKinds": ["quickfix", "refactor", "source.organizeImports"]},
        "codeLensProvider": {"resolveProvider": false},
        "completionProvider": {"resolveProvider": true, "triggerCharacters": [".", ":", "\"", "/", "@"]},
        "definitionProvider": true,
        "documentFormattingProvider": true,
        "documentRangeFormattingProvider": false,
        "documentSymbolProvider": true,
        "hoverProvider": true,
        "implementationProvider": true,
        "inlayHintProvider": true,
        "referencesProvider": true,
        "renameProvider": {"prepareProvider": true},
        "semanticTokensProvider": {
            "full": true,
            "legend": {
                "tokenModifiers": ["declaration", "definition", "readonly", "static", "deprecated",
                    "abstract", "async", "modification", "documentation", "defaultLibrary"],
                "tokenTypes": ["namespace", "class", "enum", "interface", "struct", "typeParameter",
                    "type", "parameter", "variable", "property", "function", "method", "keyword",
                    "modifier", "comment", "string", "number", "regexp", "operator", "decorator"]
            }
        },
        "signatureHelpProvider": {"retriggerCharacters": [","], "triggerCharacters": ["(", ","]},
        "textDocumentSync": 1,
        "typeHierarchyProvider": true,
        "workspaceSymbolProvider": true
    })");
}

} // namespace

void ProtocolTestSuite::registerTests(LspTestHarness& harness) {

    harness.addTest("initialize answers the exact capability set", []() {
        LspSession session;
        session.request(1, "initialize", {{"capabilities", json::object()}});
        session.pump();
        const json result = session.result(1);
        // executeCommandProvider must stay absent: the VS Code client would
        // register mtype.showReferences, which the extension already owns.
        require(result.at("capabilities") == expectedCapabilities(),
            "capabilities changed: " + json::diff(expectedCapabilities(), result.at("capabilities")).dump());
        require(result.at("serverInfo").at("name") == "mType Language Server", "server name");
    });

    harness.addTest("didOpen publishes diagnostics for the document", []() {
        LspSession session;
        session.initialize();
        session.open(kUri, "class Fine {}\n");
        session.open("file:///test/broken.mt", "class Broken {\n");
        session.pump();
        const auto published = session.notifications("textDocument/publishDiagnostics");
        require(published.size() == 2, "expected 2 publishes, got " + std::to_string(published.size()));
        require(published[0].at("uri") == kUri && published[0].at("diagnostics").empty(),
            "a valid document is clean, got " + published[0].dump());
        require(published[1].at("uri") == "file:///test/broken.mt" && !published[1].at("diagnostics").empty(),
            "a broken document has a diagnostic, got " + published[1].dump());
    });

    harness.addTest("a stale didChange is dropped", []() {
        LspSession session;
        session.initialize();
        session.open(kUri, "class Newer {}\n", 5);
        session.change(kUri, "class Older {}\n", 4);
        session.request(1, "textDocument/documentSymbol", documentParams());
        session.pump();
        require(session.notifications("textDocument/publishDiagnostics").size() == 1,
            "a stale change must not publish again");
        const json symbols = session.result(1);
        require(symbols.size() == 1 && symbols[0].at("name") == "Newer",
            "the newer text must stay, got " + symbols.dump());
    });

    harness.addTest("an unknown method answers -32601", []() {
        LspSession session;
        session.initialize();
        session.request(1, "textDocument/noSuchThing");
        session.pump();
        session.requireError(1, -32601);
    });

    harness.addTest("shutdown answers null, then exit ends the loop", []() {
        LspSession session;
        session.initialize();
        session.request(1, "shutdown");
        session.notify("exit");
        session.request(2, "textDocument/hover", documentParams());
        session.pump();
        require(session.result(1).is_null(), "shutdown must answer null");
        require(session.exitCode() == 0, "exit after shutdown is a clean exit");
        for (const json& message : session.received()) {
            require(message.value("id", json()) != json(2), "nothing is read after exit");
        }
    });

    harness.addTest("non-ASCII text survives the round trip", []() {
        LspSession session;
        session.initialize();
        const std::string uri = "file:///test/caf\xC3\xA9.mt";
        session.open(uri, "// \xD7\xA9\xD7\x9C\xD7\x95\xD7\x9D\nclass Greeting {}\n");
        session.request(1, "textDocument/documentSymbol", {{"textDocument", {{"uri", uri}}}});
        session.pump();
        require(session.notifications("textDocument/publishDiagnostics").at(0).at("uri") == uri, "uri bytes");
        require(session.result(1).size() == 1, "the document was opened");
    });

    harness.addTest("a session can use an earlier reply: call hierarchy", []() {
        LspSession session;
        session.initialize();
        session.open(kUri, "function leaf(): void {}\nfunction root(): void { leaf(); }\n");
        json at = documentParams();
        at["position"] = {{"line", 0}, {"character", 10}};
        session.request(1, "textDocument/prepareCallHierarchy", at);
        session.pump();
        const json items = session.result(1);
        require(items.size() == 1 && items[0].at("name") == "leaf", "prepare, got " + items.dump());
        session.request(2, "callHierarchy/incomingCalls", {{"item", items[0]}});
        session.pump();
        const json calls = session.result(2);
        require(calls.size() == 1 && calls[0].at("from").at("name") == "root", "incoming, got " + calls.dump());
    });

    registerErrorReplyTests(harness);
    registerLifecycleTests(harness);
    registerFramingTests(harness);
    registerCommandTests(harness);
    registerPathTests(harness);
    registerCancellationTests(harness);
    registerImporterTests(harness);
    registerColumnTests(harness);
}

} // namespace mtype::lsp::test
