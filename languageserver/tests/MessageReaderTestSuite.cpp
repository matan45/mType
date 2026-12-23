#include "MessageReaderTestSuite.hpp"
#include "../src/protocol/MessageReader.hpp"

#include <sstream>

namespace mtype::lsp::test {

namespace {

using Status = MessageFrame::Status;

void requireMessage(MessageReader& reader, const std::string& body) {
    const MessageFrame frame = reader.read();
    require(frame.status == Status::Message && frame.content == body,
        "expected the message '" + body + "', got '" + frame.content + "'");
}

void requireStatus(MessageReader& reader, Status status, const std::string& what) {
    const MessageFrame frame = reader.read();
    require(frame.status == status, what + ", got '" + frame.content + "'");
}

// `header` and `body` are read as one bad frame; the message after it is found.
void requireSkipped(const std::string& header, const std::string& body) {
    std::stringstream in(header + "\r\n\r\n" + body + "Content-Length: 2\r\n\r\n{}");
    MessageReader reader(in);
    requireStatus(reader, Status::Malformed, "'" + header + "' is malformed");
    requireMessage(reader, "{}");
    requireStatus(reader, Status::EndOfStream, "nothing follows");
}

} // namespace

void MessageReaderTestSuite::registerTests(LspTestHarness& harness) {

    harness.addTest("reads messages in order, then the end of the stream", []() {
        std::stringstream in("Content-Length: 2\r\n\r\n{}Content-Length: 4\r\n\r\nnull");
        MessageReader reader(in);
        requireMessage(reader, "{}");
        requireMessage(reader, "null");
        requireStatus(reader, Status::EndOfStream, "the input ended");
        requireStatus(reader, Status::EndOfStream, "and stays ended");
    });

    harness.addTest("header names are case-insensitive and spaces optional", []() {
        std::stringstream in("content-length:2\r\n\r\n{}CONTENT-LENGTH:   2 \r\n\r\n[]");
        MessageReader reader(in);
        requireMessage(reader, "{}");
        requireMessage(reader, "[]");
    });

    harness.addTest("other headers are ignored, before and after the length", []() {
        std::stringstream in("Content-Type: application/vscode-jsonrpc; charset=utf-8\r\n"
            "Content-Length: 2\r\nX-Other: 9\r\n\r\n{}");
        MessageReader reader(in);
        requireMessage(reader, "{}");
    });

    harness.addTest("a body may hold line breaks and header-like text", []() {
        const std::string body = "{\r\n\r\nContent-Length: 1\r\n\r\n}";
        std::stringstream in("Content-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body
            + "Content-Length: 2\r\n\r\n{}");
        MessageReader reader(in);
        requireMessage(reader, body);
        requireMessage(reader, "{}");
    });

    harness.addTest("a body larger than one read chunk", []() {
        const std::string body(200'000, 'x');
        std::stringstream in("Content-Length: 200000\r\n\r\n" + body);
        MessageReader reader(in);
        requireMessage(reader, body);
    });

    harness.addTest("a frame with a bad length is skipped", []() {
        requireSkipped("Content-Length: 0", "");
        requireSkipped("Content-Length: abc", "{\"a\":1}");
        requireSkipped("Content-Length: -4", "{\"a\":1}");
        requireSkipped("Content-Length: 12x", "{\"a\":1}");
        requireSkipped("Content-Length:", "{\"a\":1}");
        requireSkipped("Content-Length: 99999999999999999999999", "{\"a\":1}");
        requireSkipped("Content-Type: text", "{\r\n\r\n\"a\":1}");
    });

    harness.addTest("input that ends inside a frame is the end of the stream", []() {
        std::stringstream inBody("Content-Length: 500000000\r\n\r\n{}");
        MessageReader bodyReader(inBody);
        requireStatus(bodyReader, Status::EndOfStream, "a short body");
        std::stringstream inHeader("Content-Length: 5");
        MessageReader headerReader(inHeader);
        requireStatus(headerReader, Status::EndOfStream, "a short header");
    });
}

} // namespace mtype::lsp::test
