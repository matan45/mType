#include "ProtocolTestSuite.hpp"
#include "../src/MTypeLanguageServer.hpp"
#include "../src/utils/UriUtils.hpp"
#include "../../mType/util/StackSizedThread.hpp"
#include "TempDir.hpp"

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <istream>
#include <mutex>
#include <ostream>
#include <sstream>
#include <streambuf>
#include <string>
#include <thread>
#include <utility>
#include <vector>

// MYT-756 — what the server does while the client is quiet: it checks the open
// documents again that import an edited one.

namespace mtype::lsp::test {

namespace {

// The server reads what write() was given and waits for more until close().
class OpenPipe : public std::streambuf {
public:
    void write(const std::string& bytes) {
        const std::lock_guard<std::mutex> lock(mutex_);
        written_ += bytes;
        changed_.notify_all();
    }

    void close() {
        const std::lock_guard<std::mutex> lock(mutex_);
        isClosed_ = true;
        changed_.notify_all();
    }

protected:
    int_type underflow() override {
        std::unique_lock<std::mutex> lock(mutex_);
        changed_.wait(lock, [this] { return isClosed_ || !written_.empty(); });
        if (written_.empty()) return traits_type::eof();
        read_ = std::exchange(written_, "");
        setg(read_.data(), read_.data(), read_.data() + read_.size());
        return traits_type::to_int_type(read_.front());
    }

private:
    std::mutex mutex_;
    std::condition_variable changed_;
    std::string written_;
    std::string read_;
    bool isClosed_ = false;
};

// The messages of the server, which flushes after each one.
class SentMessages : public std::stringbuf {
public:
    std::vector<json> all() {
        const std::lock_guard<std::mutex> lock(mutex_);
        return messages_;
    }

    // Until `isThere` accepts them, or for 20 s at most.
    void waitFor(const std::string& what, const std::function<bool(const std::vector<json>&)>& isThere) {
        std::unique_lock<std::mutex> lock(mutex_);
        const bool came = changed_.wait_for(lock, std::chrono::seconds(20), [&] { return isThere(messages_); });
        require(came, what + " did not come, only " + json(messages_).dump());
    }

protected:
    int sync() override {
        const std::string frame = str();
        str("");
        const std::lock_guard<std::mutex> lock(mutex_);
        messages_.push_back(json::parse(frame.substr(frame.find("\r\n\r\n") + 4)));
        changed_.notify_all();
        return 0;
    }

private:
    std::mutex mutex_;
    std::condition_variable changed_;
    std::vector<json> messages_;
};

// The messages of each publishDiagnostics for `uri`, one text each.
std::vector<std::string> published(const std::vector<json>& messages, const std::string& uri) {
    std::vector<std::string> found;
    for (const json& message : messages) {
        if (message.value("method", "") != "textDocument/publishDiagnostics") continue;
        if (message.at("params").at("uri") != uri) continue;
        std::string text;
        for (const json& diagnostic : message.at("params").at("diagnostics")) {
            text += diagnostic.at("message").get<std::string>() + "\n";
        }
        found.push_back(text);
    }
    return found;
}

// A client that stays connected while the server runs on a thread of its own,
// with files on disk that it opens.
class LiveSession {
public:
    LiveSession() : in_(&input_), out_(&sent), server_(in_, out_), thread_(STACK_BYTES, [this] { server_.run(); }) {
        send({{"id", 0}, {"method", "initialize"}, {"params", {{"capabilities", json::object()}}}});
    }

    ~LiveSession() { end(); }

    // The end of the input; the server has ended when this returns.
    void end() {
        input_.close();
        thread_.join();
    }

    void send(json message) {
        message["jsonrpc"] = "2.0";
        const std::string body = message.dump();
        input_.write("Content-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body);
    }

    std::string uri(const std::string& file) const { return UriUtils::filePathToUri(dir_.path() + "/" + file); }

    void open(const std::string& file, const std::string& text) {
        dir_.createFile(file, text);
        send({{"method", "textDocument/didOpen"}, {"params", {{"textDocument",
            {{"uri", uri(file)}, {"languageId", "mtype"}, {"version", 1}, {"text", text}}}}}});
        sent.waitFor("the check of " + file, [&](const auto& all) { return published(all, uri(file)).size() == 1; });
    }

    void change(const std::string& file, const std::string& text, int version) {
        send({{"method", "textDocument/didChange"}, {"params", {
            {"textDocument", {{"uri", uri(file)}, {"version", version}}},
            {"contentChanges", json::array({json{{"text", text}}})}}}});
    }

    SentMessages sent;

private:
    static constexpr std::size_t STACK_BYTES = std::size_t{8} * 1024 * 1024;

    TempDir dir_;
    OpenPipe input_;
    std::istream in_;
    std::ostream out_;
    MTypeLanguageServer server_;
    util::StackSizedThread thread_;
};

const std::string kHasInt = "class K { public constructor() {} public int v = 1; }\n";
const std::string kHasString = "class K { public constructor() {} public string v = \"s\"; }\n";
const std::string kUsesInt = "import { K } from \"./a.mt\";\nK k = new K();\nprint(k.v - 1);\n";

} // namespace

void ProtocolTestSuite::registerImporterTests(LspTestHarness& harness) {
    harness.addTest("MYT-756 an edit checks the open documents again that import the file", []() {
        LiveSession client;
        client.open("a.mt", kHasInt);
        client.open("middle.mt", "import { K } from \"./a.mt\";\n");
        client.open("direct.mt", kUsesInt);
        client.open("indirect.mt", "import * from \"./middle.mt\";\nK k = new K();\nprint(k.v - 2);\n");
        client.open("other.mt", "print(1);\n");
        const auto checksOf = [&client](const std::string& file) { return published(client.sent.all(), client.uri(file)); };
        require(checksOf("direct.mt").back().empty(), "k.v - 1 is right: " + checksOf("direct.mt").back());

        for (int key = 0; key < 5; ++key) {
            client.change("a.mt", kHasInt + std::string(static_cast<std::size_t>(key), ' ') + "x", key + 2);
        }
        client.change("a.mt", kHasString, 7);
        client.sent.waitFor("the errors of the importers", [&](const auto& all) {
            return !published(all, client.uri("direct.mt")).back().empty()
                && !published(all, client.uri("indirect.mt")).back().empty();
        });
        client.sent.waitFor("the check of middle.mt", [&](const auto& all) {
            return published(all, client.uri("middle.mt")).size() == 2;
        });
        client.end();

        for (const std::string file : {"direct.mt", "indirect.mt"}) {
            const auto checks = checksOf(file);
            require(checks.size() == 2, file + " is checked again once, not on every key: " + json(checks).dump());
            require(checks.back().find("cannot apply '-'") != std::string::npos, file + ": " + checks.back());
        }
        require(checksOf("a.mt").size() == 7, "the edited document is checked on each edit");
        require(checksOf("other.mt").size() == 1, "other.mt does not import a.mt");
    });

    harness.addTest("MYT-756 after shutdown no document is checked again", []() {
        LiveSession client;
        client.open("a.mt", kHasInt);
        client.open("direct.mt", kUsesInt);
        client.change("a.mt", kHasString, 2);
        client.send({{"id", 1}, {"method", "shutdown"}});
        client.sent.waitFor("the answer to shutdown", [](const auto& all) { return all.back().value("id", 0) == 1; });
        std::this_thread::sleep_for(std::chrono::milliseconds(400));  // longer than the server waits
        client.end();
        require(client.sent.all().back().value("id", 0) == 1, "nothing may follow the answer to shutdown");
    });
}

} // namespace mtype::lsp::test
