#include "ProtocolTestSuite.hpp"
#include "../src/analysis/WorkspaceSymbolIndex.hpp"
#include "../src/handlers/CallHierarchyHandler.hpp"
#include "../src/handlers/ReferencesHandler.hpp"
#include "../src/handlers/RenameHandler.hpp"
#include "../src/protocol/MessageQueue.hpp"
#include "LspSession.hpp"
#include "NavigationFixture.hpp"

#include <atomic>
#include <chrono>
#include <future>
#include <istream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <streambuf>
#include <string>
#include <thread>
#include <utility>
#include <vector>

// MYT-756 — the input is read on a thread of its own while a request runs.

namespace mtype::lsp::test {

namespace {

const std::string kUri = "file:///queue.mt";

// Runs until the client cancels it. The limit ends a test that would hang.
json untilCancelled(LspSession& session) {
    const auto limit = std::chrono::steady_clock::now() + std::chrono::seconds(20);
    while (std::chrono::steady_clock::now() < limit) {
        session.server().cancellation().throwIfCancelled();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return "never cancelled";
}

// A session with a request `test/wait` that only ends when it is cancelled.
struct WaitingSession {
    LspSession session;

    explicit WaitingSession(std::chrono::milliseconds patience = std::chrono::minutes(5)) : session(patience) {
        session.initialize();
        session.server().onRequest("test/wait", [this](const json&) { return untilCancelled(session); });
    }

    void wait(const json& id) { session.request(id, "test/wait"); }
    void cancel(const json& id) { session.notify("$/cancelRequest", {{"id", id}}); }
};

std::string framed(const json& message) {
    const std::string body = message.dump();
    return "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body;
}

json notification(const std::string& method) {
    return {{"jsonrpc", "2.0"}, {"method", method}};
}

// An input whose writer stays connected: after `text` a read blocks (here for
// a time that a test can take), or fails.
class OpenInput : public std::streambuf {
public:
    enum class Then { Block, Throw };

    OpenInput(std::string text, Then then) : text_(std::move(text)), then_(then) {
        setg(text_.data(), text_.data(), text_.data() + text_.size());
    }

    bool wasAskedForMore() const { return askedForMore_; }

protected:
    int_type underflow() override {
        askedForMore_ = true;
        if (then_ == Then::Throw) throw std::runtime_error("the pipe broke");
        std::this_thread::sleep_for(std::chrono::seconds(5));
        return traits_type::eof();
    }

private:
    std::string text_;
    Then then_;
    std::atomic<bool> askedForMore_{false};
};

void registerSessionTests(LspTestHarness& harness) {
    harness.addTest("MYT-756 a running request can be cancelled", []() {
        WaitingSession ws;
        ws.wait(1);
        ws.cancel(1);
        ws.session.request(2, "workspace/symbol", {{"query", ""}});
        ws.session.pump();
        ws.session.requireError(1, ErrorCode::RequestCancelled);
        require(ws.session.result(2).is_array(), "the next request is answered as ever");
        require(ws.session.notifications("window/logMessage").empty(), "a cancelled request is no failure to log");
    });

    harness.addTest("MYT-756 a request cancelled while it waits is not run", []() {
        WaitingSession ws;
        bool ran = false;
        ws.session.server().onRequest("test/run", [&ran](const json&) { return ran = true; });
        ws.wait("first");
        ws.session.request(1, "test/run");
        ws.session.request("1", "test/run");  // another id
        ws.cancel(1);
        ws.cancel("first");  // last: both are in the queue when `first` ends
        ws.session.pump();
        ws.session.requireError("first", ErrorCode::RequestCancelled);
        ws.session.requireError(1, ErrorCode::RequestCancelled);
        require(ws.session.result("1") == true && ran, "the request \"1\" was not cancelled");
    });

    harness.addTest("MYT-756 cancelling what is answered, unknown or nonsense does nothing", []() {
        LspSession session;
        session.initialize();
        session.request(1, "workspace/symbol", {{"query", ""}});
        session.pump();
        session.notify("$/cancelRequest", {{"id", 1}});
        session.notify("$/cancelRequest", {{"id", 99}});
        session.notify("$/cancelRequest", {{"id", json::array({1})}});
        session.notify("$/cancelRequest");
        session.notify("$/cancelRequest", json::array());
        session.request(1, "workspace/symbol", {{"query", ""}});  // the id is free again
        session.request("cancel", "$/cancelRequest", {{"id", 1}});
        session.pump();
        int answers = 0;
        for (const json& message : session.received()) {
            if (message.contains("id") && message.at("id") == 1 && message.contains("result")) ++answers;
        }
        require(answers == 2, "expected two answers to the id 1, got " + std::to_string(answers));
        session.requireError("cancel", ErrorCode::MethodNotFound);
    });

    harness.addTest("MYT-756 changes and requests keep their order while a request runs", []() {
        WaitingSession ws;
        const auto symbols = [&ws](const std::string& id) {
            ws.session.request(id, "textDocument/documentSymbol", {{"textDocument", {{"uri", kUri}}}});
        };
        ws.session.open(kUri, "class First {}\n");
        ws.wait("wait");
        symbols("before");
        ws.session.change(kUri, "class Second {}\n", 2);
        symbols("after");
        ws.cancel("wait");
        ws.session.pump();
        require(ws.session.result("before").at(0).at("name") == "First", "the text before the change");
        require(ws.session.result("after").at(0).at("name") == "Second", "the text after the change");
    });

    harness.addTest("MYT-756 what came before the end of the input is answered", []() {
        LspSession session;
        session.initialize();
        for (int id = 1; id <= 50; ++id) session.request(id, "workspace/symbol", {{"query", ""}});
        session.raw("Content-Length: 100\r\n\r\n{\"jsonrpc\"");  // the client died in the middle of a message
        session.pump();
        for (int id = 1; id <= 50; ++id) require(session.result(id).is_array(), "request " + std::to_string(id));
        require(session.exitCode() == 1, "no shutdown, so the exit code is 1");
    });
}

void registerEndTests(LspTestHarness& harness) {
    harness.addTest("MYT-756 exit cancels what still runs or waits", []() {
        WaitingSession ws;
        ws.wait(1);
        ws.session.request(2, "workspace/symbol", {{"query", ""}});
        ws.session.notify("exit");
        ws.session.pump();
        ws.session.requireError(1, ErrorCode::RequestCancelled);
        ws.session.requireError(2, ErrorCode::RequestCancelled);
        require(ws.session.exitCode() == 1, "no shutdown, so the exit code is 1");
    });

    harness.addTest("MYT-756 exit leaves shutdown and the answers after it alone", []() {
        WaitingSession ws;
        ws.wait(1);
        ws.session.request(2, "shutdown");
        ws.session.request(3, "workspace/symbol", {{"query", ""}});
        ws.session.notify("exit");
        ws.session.pump();
        ws.session.requireError(1, ErrorCode::RequestCancelled);
        require(ws.session.result(2).is_null(), "shutdown is answered");
        ws.session.requireError(3, ErrorCode::InvalidRequest);
        require(ws.session.exitCode() == 0, "a clean end");
    });

    harness.addTest("MYT-756 the end of the input leaves a request some time, not all of it", []() {
        WaitingSession ws(std::chrono::milliseconds(50));
        ws.wait(1);
        ws.session.request(2, "workspace/symbol", {{"query", ""}});
        ws.session.pump();
        ws.session.requireError(1, ErrorCode::RequestCancelled);
        ws.session.requireError(2, ErrorCode::RequestCancelled);
    });
}

void registerInputTests(LspTestHarness& harness) {
    harness.addTest("MYT-756 exit ends the server though its input stays open", []() {
        for (const bool shutdown : {true, false}) {
            std::string text = framed({{"jsonrpc", "2.0"}, {"id", 1}, {"method", "initialize"}, {"params", json::object()}});
            if (shutdown) text += framed({{"jsonrpc", "2.0"}, {"id", 2}, {"method", "shutdown"}});
            OpenInput input(text + framed(notification("exit")), OpenInput::Then::Block);
            std::istream in(&input);
            std::ostringstream out;
            MTypeLanguageServer server(in, out);
            require(server.run() == (shutdown ? 0 : 1), "the exit code follows shutdown");
            require(!input.wasAskedForMore(), "nobody may wait for input after exit");
        }
    });

    harness.addTest("MYT-756 an input that fails ends the server like one that ends", []() {
        OpenInput input(framed({{"jsonrpc", "2.0"}, {"id", 1}, {"method", "initialize"}, {"params", json::object()}}),
                        OpenInput::Then::Throw);
        std::istream in(&input);
        in.exceptions(std::ios::badbit);  // else the stream only ends
        std::ostringstream out;
        MTypeLanguageServer server(in, out);
        require(server.run() == 1, "no shutdown, so the exit code is 1");
        require(out.str().find("\"id\":1") != std::string::npos, "the request before it is answered");
    });

    harness.addTest("MYT-756 a queue given up before the end leaves its thread alone", []() {
        const auto input = std::make_shared<OpenInput>(framed(notification("a")), OpenInput::Then::Block);
        const auto in = std::make_shared<std::istream>(input.get());
        // As stdin, both outlive the thread.
        const std::shared_ptr<MessageReader> reader(new MessageReader(*in), [input, in](MessageReader* r) { delete r; });
        const auto start = std::chrono::steady_clock::now();
        {
            MessageQueue queue(reader, std::chrono::seconds(1));
            const auto message = queue.next();
            require(message && message->body.at("method") == "a" && !message->cancellation, "the first message");
        }
        require(std::chrono::steady_clock::now() - start < std::chrono::seconds(4), "it must not wait for the read");
    });
}

void registerHandlerTests(LspTestHarness& harness) {
    harness.addTest("MYT-756 the searches of the workspace stop when they are cancelled", []() {
        NavigationFixture f;
        f.write("util.mt", "function helper(): int { return 1; }\n");
        f.write("main.mt", "import { helper } from \"./util.mt\";\nfunction f(): int { return helper(); }\n");
        const std::string util = f.open("util.mt");
        CancellationToken cancelled;
        cancelled.cancel();
        const auto requireStopped = [&f, &util](const std::string& what, const auto& search) {
            try {
                search();
            } catch (const RpcError& e) {
                require(e.code() == ErrorCode::RequestCancelled, what + ": " + e.what());
                require(f.docMgr.getAllOpenUris() == std::vector<std::string>{util}, what + ": a file stayed loaded");
                return;
            }
            require(false, what + " went on");
        };
        ReferencesHandler references(&f.docMgr, f.index);
        requireStopped("references", [&] { references.handleReferences(util, {0, 10}, true, cancelled); });
        RenameHandler rename(&f.docMgr, f.index);
        requireStopped("rename", [&] { rename.rename(util, {0, 10}, "other", cancelled); });
        CallHierarchyHandler calls(&f.docMgr, f.index);
        const auto item = calls.handlePrepare(util, {0, 10}).at(0);
        requireStopped("incoming calls", [&] { calls.handleIncoming(item, cancelled); });
        require(references.handleReferences(util, {0, 10}, true).size() == 3, "and work again without that");

        std::promise<void> scan;
        analysis::WorkspaceSymbolIndex index;
        index.setReadyFuture(scan.get_future().share());
        requireStopped("the wait for the list of files", [&] { index.workspaceFiles(cancelled); });
        requireStopped("the wait until all are read", [&] { index.waitUntilReady(cancelled); });
    });
}

} // namespace

void ProtocolTestSuite::registerCancellationTests(LspTestHarness& harness) {
    registerSessionTests(harness);
    registerEndTests(harness);
    registerInputTests(harness);
    registerHandlerTests(harness);
}

} // namespace mtype::lsp::test
