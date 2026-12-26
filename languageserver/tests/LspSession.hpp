#pragma once

#include "../src/MTypeLanguageServer.hpp"
#include "LspTestHarness.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

namespace mtype::lsp::test {

// MYT-668 — a scripted client session against the real server: messages go
// through run()'s framing and dispatch, over string streams instead of stdio.
//
// Queue messages with request / notify / frame / raw, then pump(): the server
// reads them up to the end of the input. A session can go on after a pump, so
// a test can use a reply (e.g. a CallHierarchyItem) in its next request.
class LspSession {
public:
    // The end of the input is only that of a pump, so the server waits long for
    // its requests: a slow machine has its time.
    explicit LspSession(std::chrono::milliseconds patience = std::chrono::minutes(5)) : server_(in_, out_, patience) {}

    void request(const json& id, const std::string& method, const json& params = json::object()) {
        frame(json{{"jsonrpc", "2.0"}, {"id", id}, {"method", method}, {"params", params}}.dump());
    }

    void notify(const std::string& method, const json& params = json::object()) {
        frame(json{{"jsonrpc", "2.0"}, {"method", method}, {"params", params}}.dump());
    }

    // A correct header around any body, valid JSON or not.
    void frame(const std::string& body) {
        raw("Content-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body);
    }

    void raw(const std::string& bytes) { in_ << bytes; }

    void pump() {
        exitCode_ = server_.run();
        in_.clear();  // the run ended at the end of the input; later messages follow it
        readOutput();
    }

    // Requests initialize (id "init") and checks that it succeeded.
    void initialize(const json& params = json{{"capabilities", json::object()}}) {
        request("init", "initialize", params);
        notify("initialized");
        pump();
        require(response("init").contains("result"), "initialize failed: " + response("init").dump());
    }

    void open(const std::string& uri, const std::string& text, int version = 1) {
        notify("textDocument/didOpen", {{"textDocument",
            {{"uri", uri}, {"languageId", "mtype"}, {"version", version}, {"text", text}}}});
    }

    void change(const std::string& uri, const std::string& text, int version) {
        notify("textDocument/didChange", {
            {"textDocument", {{"uri", uri}, {"version", version}}},
            {"contentChanges", json::array({json{{"text", text}}})}});
    }

    // The one response to `id`; fails when there are none or several.
    json response(const json& id) const {
        std::vector<json> found;
        for (const json& message : received_) {
            if (!message.contains("method") && message.at("id") == id) found.push_back(message);
        }
        require(found.size() == 1, "expected one response to " + id.dump() + ", got "
            + std::to_string(found.size()) + " in " + json(received_).dump());
        return found.front();
    }

    json result(const json& id) const {
        const json reply = response(id);
        require(reply.contains("result"), "expected a result, got " + reply.dump());
        return reply.at("result");
    }

    void requireError(const json& id, int code) const {
        const json reply = response(id);
        require(reply.contains("error") && !reply.contains("result") && reply.at("error").at("code") == code,
            "expected error " + std::to_string(code) + ", got " + reply.dump());
    }

    // The params of every notification of `method`, in order.
    std::vector<json> notifications(const std::string& method) const {
        std::vector<json> found;
        for (const json& message : received_) {
            if (message.value("method", "") == method) found.push_back(message.at("params"));
        }
        return found;
    }

    const std::vector<json>& received() const { return received_; }
    int exitCode() const { return exitCode_; }
    MTypeLanguageServer& server() { return server_; }

private:
    // Every byte the server wrote must belong to a well-formed frame.
    void readOutput() {
        const std::string all = out_.str();
        const std::string header = "Content-Length: ";
        while (consumed_ < all.size()) {
            const std::size_t end = all.find("\r\n\r\n", consumed_);
            require(end != std::string::npos && all.compare(consumed_, header.size(), header) == 0,
                "stray output: " + all.substr(consumed_, 80));
            const std::size_t start = consumed_ + header.size();
            const std::size_t length = std::stoul(all.substr(start, end - start));
            require(end + 4 + length <= all.size(), "a frame is shorter than its Content-Length");
            const json message = json::parse(all.substr(end + 4, length));
            require(message.at("jsonrpc") == "2.0", "not a JSON-RPC 2.0 message: " + message.dump());
            received_.push_back(message);
            consumed_ = end + 4 + length;
        }
    }

    std::stringstream in_;
    std::stringstream out_;
    MTypeLanguageServer server_;
    std::vector<json> received_;
    std::size_t consumed_ = 0;
    int exitCode_ = -1;
};

} // namespace mtype::lsp::test
