#include "ProtocolTestSuite.hpp"
#include "LspSession.hpp"
#include "TempDir.hpp"
#include "../src/analysis/WorkspaceSymbolIndex.hpp"
#include "../src/utils/UriUtils.hpp"
#include "../../mType/diagnostics/SourceFileCache.hpp"
#include <vector>
#include <thread>
#include <string>
#include <chrono>
#include <algorithm>

#include <functional>
#include <stdexcept>

// MYT-667 — every request gets exactly one reply, and no message ends the loop.

namespace mtype::lsp::test {

namespace {

const std::string kUri = "file:///test/errors.mt";

json documentParams() {
    return json{{"textDocument", {{"uri", kUri}}}};
}

json positionParams(int line, int character) {
    json params = documentParams();
    params["position"] = {{"line", line}, {"character", character}};
    return params;
}

// The session still answers: hover on the open document's class name.
void requireAlive(LspSession& session) {
    session.request("alive", "textDocument/documentSymbol", documentParams());
    session.pump();
    require(session.result("alive").size() == 1, "the next request must be answered normally");
}

void startWithDocument(LspSession& session) {
    session.initialize();
    session.open(kUri, "class Item {}\n");
}

// The first log message of the session, which must be of `type` and name `text`.
void requireLogged(const LspSession& session, int type, const std::string& text) {
    const auto logs = session.notifications("window/logMessage");
    require(logs.size() == 1, "expected one log message, got " + json(logs).dump());
    require(logs[0].at("type") == type, "log type, got " + logs[0].dump());
    require(logs[0].at("message").get<std::string>().find(text) != std::string::npos,
        "expected '" + text + "' in " + logs[0].dump());
}

const std::vector<std::string> kDocumentRequests = {
    "textDocument/completion", "textDocument/hover", "textDocument/definition",
    "textDocument/codeAction", "textDocument/codeLens", "textDocument/formatting",
    "textDocument/references", "textDocument/prepareRename", "textDocument/rename",
    "textDocument/signatureHelp", "textDocument/semanticTokens/full", "textDocument/inlayHint",
    "textDocument/documentSymbol", "textDocument/prepareCallHierarchy",
    "textDocument/implementation", "textDocument/prepareTypeHierarchy"};

const std::vector<std::string> kPositionRequests = {
    "textDocument/completion", "textDocument/hover", "textDocument/definition",
    "textDocument/references", "textDocument/prepareRename", "textDocument/rename",
    "textDocument/signatureHelp", "textDocument/prepareCallHierarchy",
    "textDocument/implementation", "textDocument/prepareTypeHierarchy"};

const std::vector<std::string> kItemRequests = {
    "completionItem/resolve", "callHierarchy/incomingCalls", "callHierarchy/outgoingCalls",
    "typeHierarchy/supertypes", "typeHierarchy/subtypes"};

void requireInvalidParams(const std::string& method, const json& params) {
    LspSession session;
    startWithDocument(session);
    session.request(1, method, params);
    session.pump();
    session.requireError(1, -32602);
    requireLogged(session, 2, method);
    requireAlive(session);
}

void requireInternalError(const std::function<void()>& fail, const std::string& text) {
    LspSession session;
    startWithDocument(session);
    session.server().onRequest("test/fail", [fail](const json&) -> json {
        fail();
        return nullptr;
    });
    session.request(1, "test/fail");
    session.pump();
    session.requireError(1, -32603);
    requireLogged(session, 1, "test/fail failed: " + text);
    requireAlive(session);
}

} // namespace

void ProtocolTestSuite::registerErrorReplyTests(LspTestHarness& harness) {

    harness.addTest("params without a document answer -32602 for every request", []() {
        const json noObject = json::array();
        const json otherKey = {{"foo", "x"}};
        const json noUri = {{"textDocument", json::object()}};
        const json numericUri = {{"textDocument", {{"uri", 5}}}};
        for (const auto& method : kDocumentRequests) {
            for (const json& params : {json::object(), noObject, json(nullptr), otherKey, noUri, numericUri}) {
                requireInvalidParams(method, params);
            }
        }
    });

    harness.addTest("a missing, mistyped or negative position answers -32602", []() {
        json mistyped = documentParams();
        mistyped["position"] = {{"line", "three"}, {"character", 0}};
        for (const auto& method : kPositionRequests) {
            requireInvalidParams(method, documentParams());
            requireInvalidParams(method, mistyped);
            requireInvalidParams(method, positionParams(-1, 0));
            requireInvalidParams(method, positionParams(0, -1));
        }
        requireInvalidParams("textDocument/inlayHint", documentParams());
        requireInvalidParams("textDocument/codeAction", documentParams());
    });

    harness.addTest("a malformed echoed item answers -32602", []() {
        for (const auto& method : kItemRequests) {
            requireInvalidParams(method, json::object());
            requireInvalidParams(method, {{"item", {{"name", 1}}}});
        }
    });

    harness.addTest("malformed options and diagnostics answer -32602", []() {
        json formatting = documentParams();
        formatting["options"] = {{"tabSize", "four"}};
        requireInvalidParams("textDocument/formatting", formatting);
        json action = documentParams();
        action["range"] = {{"start", {{"line", 0}, {"character", 0}}}, {"end", {{"line", 0}, {"character", 1}}}};
        action["context"] = {{"diagnostics", json::array({json{{"message", "no range"}}})}};
        requireInvalidParams("textDocument/codeAction", action);
    });

    harness.addTest("workspace/symbol without a query lists every symbol", []() {
        LspSession session;
        startWithDocument(session);
        session.request(1, "workspace/symbol");
        session.pump();
        require(session.result(1).is_array(), "got " + session.response(1).dump());
    });

    harness.addTest("a handler that throws answers -32603 and is logged", []() {
        requireInternalError([]() { throw std::runtime_error("boom"); }, "boom");
        // A json exception out of a handler is the server's fault, not the params'.
        requireInternalError([]() { json("text").at("key"); }, "[json.exception");
        requireInternalError([]() { throw 7; }, "unknown exception");
    });

    harness.addTest("a refused rename is an answer, not a logged failure", []() {
        LspSession session;
        startWithDocument(session);
        session.request(1, "textDocument/prepareRename", positionParams(0, 1));  // on `class`
        session.pump();
        session.requireError(1, -32602);
        require(session.notifications("window/logMessage").empty(), "nothing to log");
    });

    // The parser's depth limit covered expressions only, and its error itself
    // overflowed the native stack: either text ended the server.
    harness.addTest("deeply nested source is a diagnostic, not a crash", []() {
        const auto repeated = [](const std::string& text, int count) {
            std::string result;
            for (int i = 0; i < count; ++i) result += text;
            return result;
        };
        const std::string parentheses = "int a = " + repeated("(", 5000) + "1" + repeated(")", 5000) + ";\n";
        const std::string statements = repeated("if (true) { ", 5000) + repeated("}", 5000) + "\n";
        const std::string operators = "int a = 1" + repeated(" + 1", 20000) + ";\n";
        const std::string calls = "Item a = b" + repeated(".me()", 20000) + ";\n";
        const std::string type = "function f(int" + repeated("[]", 20000) + " x): void {}\n";
        LspSession session;
        startWithDocument(session);
        session.open("file:///test/parentheses.mt", parentheses);
        session.open("file:///test/statements.mt", statements);
        session.open("file:///test/operators.mt", operators);
        session.open("file:///test/calls.mt", calls);
        session.open("file:///test/type.mt", type);
        session.pump();
        const std::vector<std::string> expected = {"Parser recursion depth exceeded", "Parser recursion depth exceeded",
            "chained or nested too deeply", "chained or nested too deeply", "at most 255 array dimensions"};
        const auto published = session.notifications("textDocument/publishDiagnostics");
        require(published.size() == expected.size() + 1, "publishes: " + std::to_string(published.size()));
        for (std::size_t i = 0; i < expected.size(); ++i) {
            require(published[i + 1].dump().find(expected[i]) != std::string::npos, "got " + published[i + 1].dump());
        }
        requireAlive(session);
    });

    harness.addTest("a notification that throws is logged and gets no reply", []() {
        LspSession session;
        startWithDocument(session);
        session.server().onNotification("test/fail", [](const json&) { throw std::runtime_error("boom"); });
        session.pump();
        const std::size_t before = session.received().size();
        session.notify("test/fail");
        session.pump();
        require(session.received().size() == before + 1, "only the log message may be sent");
        requireLogged(session, 1, "test/fail failed: boom");
        requireAlive(session);
    });

    harness.addTest("malformed document notifications are logged", []() {
        for (const std::string method : {"textDocument/didOpen", "textDocument/didChange", "textDocument/didClose"}) {
            LspSession session;
            startWithDocument(session);
            session.notify(method, {{"textDocument", json::object()}});
            session.pump();
            requireLogged(session, 2, method);
            requireAlive(session);
        }
    });

    harness.addTest("a result with invalid UTF-8 is still sent", []() {
        LspSession session;
        startWithDocument(session);
        session.server().onRequest("test/latin1", [](const json&) { return json("caf\xE9"); });
        session.request(1, "test/latin1");
        session.pump();
        require(session.result(1) == "caf\xEF\xBF\xBD", "got " + session.response(1).dump());
    });
}

void ProtocolTestSuite::registerLifecycleTests(LspTestHarness& harness) {

    harness.addTest("before initialize: requests answer -32002, notifications are dropped", []() {
        LspSession session;
        session.request(1, "textDocument/hover", positionParams(0, 0));
        session.request(2, "shutdown");
        session.open(kUri, "class Item {}\n");
        session.pump();
        session.requireError(1, -32002);
        session.requireError(2, -32002);
        require(session.received().size() == 2, "no diagnostics and no log before initialize");
        startWithDocument(session);
        requireAlive(session);
    });

    harness.addTest("a second initialize answers -32600", []() {
        LspSession session;
        startWithDocument(session);
        session.request(1, "initialize");
        session.pump();
        session.requireError(1, -32600);
        requireAlive(session);
    });

    harness.addTest("after shutdown requests answer -32600", []() {
        LspSession session;
        startWithDocument(session);
        session.request(1, "shutdown");
        session.request(2, "textDocument/documentSymbol", documentParams());
        session.open("file:///test/late.mt", "class Late {}\n");
        session.notify("exit");
        session.pump();
        session.requireError(2, -32600);
        require(session.notifications("textDocument/publishDiagnostics").size() == 1, "didOpen is dropped");
        require(session.exitCode() == 0, "a clean exit");
    });

    harness.addTest("without shutdown the exit code is 1", []() {
        LspSession exited;
        exited.initialize();
        exited.notify("exit");
        exited.pump();
        require(exited.exitCode() == 1, "exit without shutdown");
        LspSession cut;
        cut.initialize();
        require(cut.exitCode() == 1, "the input ended without shutdown");
    });

    // Work left behind crashed the process when it ran while main() returned.
    // The lexer publishes every source it reads to the SourceFileCache, which
    // shows whether anything still parses.
    harness.addTest("no queued reindex outlives the server", []() {
        const std::string uri = "file:///test/outlives.mt";
        auto& cache = diagnostics::SourceFileCache::instance();
        {
            LspSession session;
            session.initialize();
            session.open(uri, "class A {}\n");
            session.change(uri, "class B {}\n", 2);
            session.pump();
            require(cache.getLineCount(uri) == 1, "the open document is parsed");
        }
        cache.invalidate(uri);
        std::this_thread::sleep_for(std::chrono::milliseconds(400));  // the debounce window is 250 ms
        require(cache.getLineCount(uri) == 0, "a reindex ran after the server was gone");
    });

    harness.addTest("no workspace scan outlives the server", []() {
        TempDir dir;
        std::vector<std::string> uris;
        for (int i = 0; i < 400; ++i) {
            const std::string name = "f" + std::to_string(i) + ".mt";
            dir.createFile(name, "class C" + std::to_string(i) + " {}\n");
            uris.push_back(UriUtils::filePathToUri(dir.path() + "/" + name));
        }
        const auto parsed = [&uris]() {
            return std::count_if(uris.begin(), uris.end(), [](const std::string& uri) {
                return diagnostics::SourceFileCache::instance().getLineCount(uri) > 0;
            });
        };
        analysis::WorkspaceSymbolIndex().buildFromWorkspace(dir.path());
        require(parsed() == 400, "a scan parses every file, got " + std::to_string(parsed()));
        for (const std::string& uri : uris) diagnostics::SourceFileCache::instance().invalidate(uri);

        {
            LspSession session;
            session.initialize({{"rootUri", UriUtils::filePathToUri(dir.path())}, {"capabilities", json::object()}});
        }
        const auto atExit = parsed();
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        require(parsed() == atExit, "the scan went on after the server was gone");
    });

    harness.addTest("the last of several full-text changes wins", []() {
        LspSession session;
        startWithDocument(session);
        session.notify("textDocument/didChange", {
            {"textDocument", {{"uri", kUri}, {"version", 2}}},
            {"contentChanges", json::array({json{{"text", "class First {"}}, json{{"text", "class Last {}"}}})}});
        session.request(1, "textDocument/documentSymbol", documentParams());
        session.pump();
        const json symbols = session.result(1);
        require(symbols.size() == 1 && symbols[0].at("name") == "Last", "got " + symbols.dump());
        require(session.notifications("textDocument/publishDiagnostics").back().at("diagnostics").empty(),
            "the last text is valid");
    });
}

void ProtocolTestSuite::registerFramingTests(LspTestHarness& harness) {

    harness.addTest("a body that isn't JSON answers -32700 with a null id", []() {
        LspSession session;
        startWithDocument(session);
        session.frame("{oops");
        session.pump();
        session.requireError(nullptr, -32700);
        requireAlive(session);
    });

    harness.addTest("a message nested too deeply answers -32700", []() {
        LspSession session;
        startWithDocument(session);
        session.frame("{\"id\":1,\"method\":\"x\",\"params\":" + std::string(200'000, '[')
            + std::string(200'000, ']') + "}");
        session.pump();
        session.requireError(nullptr, -32700);
        requireAlive(session);
    });

    harness.addTest("messages that aren't requests answer -32600", []() {
        for (const std::string body : {"[1]", "[]", "7", "null", "{}", "{\"method\":3}",
                 "{\"id\":{},\"method\":\"shutdown\"}", "{\"id\":null,\"method\":\"shutdown\"}",
                 "{\"id\":1.5,\"method\":\"shutdown\"}"}) {
            LspSession session;
            startWithDocument(session);
            session.frame(body);
            session.pump();
            session.requireError(nullptr, -32600);
            requireAlive(session);
        }
        LspSession session;
        startWithDocument(session);
        session.frame("{\"id\":4,\"method\":3}");
        session.frame("{\"id\":5}");
        session.pump();
        session.requireError(4, -32600);
        session.requireError(5, -32600);
    });

    harness.addTest("ids come back with their type", []() {
        LspSession session;
        startWithDocument(session);
        for (const json& id : {json(0), json(-3), json("7"), json(7), json(9007199254740993), json("")}) {
            session.request(id, "textDocument/codeLens", documentParams());
        }
        session.pump();
        for (const json& id : {json(0), json(-3), json("7"), json(7), json(9007199254740993), json("")}) {
            require(session.result(id).is_array(), "id " + id.dump());
        }
    });

    harness.addTest("a client's response to a server request is ignored", []() {
        LspSession session;
        startWithDocument(session);
        session.pump();
        const std::size_t before = session.received().size();
        session.frame(R"({"jsonrpc":"2.0","id":1,"result":null})");
        session.frame(R"({"jsonrpc":"2.0","id":2,"error":{"code":-32601,"message":"no"}})");
        session.pump();
        require(session.received().size() == before, "no answer to an answer");
        requireAlive(session);
    });

    harness.addTest("a frame with a bad header answers -32700 and the next one is read", []() {
        for (const std::string header : {"Content-Length: 0", "Content-Length: abc", "X-Other: 1"}) {
            LspSession session;
            startWithDocument(session);
            session.raw(header + "\r\n\r\n");
            session.pump();
            session.requireError(nullptr, -32700);
            requireAlive(session);
        }
    });
}

void ProtocolTestSuite::registerCommandTests(LspTestHarness& harness) {

    // The clients run mtype.showReferences themselves: the VS Code extension
    // registers it, the Java editor asks for textDocument/references.
    harness.addTest("the server emits no command that needs workspace/executeCommand", []() {
        LspSession session;
        session.initialize();
        const std::string text = "interface Shape { function area(): int; }\n"
            "class Item {\n    private int size;\n}\nItem item = new Item();\n"
            "class Square implements Shape {\n}\n";
        session.open(kUri, text);
        session.request("lenses", "textDocument/codeLens", documentParams());
        for (int line = 0; line < 7; ++line) {
            json params = documentParams();
            params["range"] = {{"start", {{"line", line}, {"character", 0}}}, {"end", {{"line", line}, {"character", 1}}}};
            params["context"] = {{"diagnostics", json::array()}};
            session.request(line, "textDocument/codeAction", params);
        }
        session.request("completion", "textDocument/completion", positionParams(4, 5));
        session.request("run", "workspace/executeCommand", {{"command", "mtype.showReferences"}});
        session.pump();

        const json lenses = session.result("lenses");
        require(!lenses.empty(), "expected code lenses");
        for (const json& lens : lenses) {
            require(lens.at("command").at("command") == "mtype.showReferences", "got " + lens.dump());
        }
        std::size_t actions = 0;
        for (int line = 0; line < 7; ++line) {
            for (const json& action : session.result(line)) {
                ++actions;
                require(!action.contains("command"), "got " + action.dump());
            }
        }
        require(actions > 0, "expected code actions");
        const json items = session.result("completion");
        require(!items.empty(), "expected completion items");
        for (const json& item : items) require(!item.contains("command"), "got " + item.dump());
        session.requireError("run", -32601);
    });
}

} // namespace mtype::lsp::test
