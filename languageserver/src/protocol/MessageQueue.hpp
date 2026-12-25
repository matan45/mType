#pragma once

#include "CancellationToken.hpp"
#include "MessageReader.hpp"
#include "../../../mType/util/StackSizedThread.hpp"

#include <nlohmann/json.hpp>

#include <exception>
#include <memory>
#include <optional>
#include <string>

namespace mtype::lsp {

// A message of the client.
struct ClientMessage {
    nlohmann::json body;                                // null when `failure` is set
    std::exception_ptr failure;                         // why it could not be read or parsed
    std::shared_ptr<CancellationToken> cancellation;    // of a request, else null
};

// MYT-756 — reads the input on a thread of its own, so that a `$/cancelRequest`
// is seen while an earlier request still runs. Every other message waits here,
// in the order it came, for the one thread that handles them all and owns the
// state of the server.
//
// The reading ends with the input or with `exit`, after which a client sends
// nothing: the thread never waits for input that nobody asked for, and is gone
// when next() has handed out the last message. Should the queue be destroyed
// before that, by an exception, the thread is left to itself: nothing can end
// a read from stdin, and to wait for it would keep the process alive.
class MessageQueue {
public:
    explicit MessageQueue(std::shared_ptr<MessageReader> reader);
    ~MessageQueue();
    MessageQueue(const MessageQueue&) = delete;
    MessageQueue& operator=(const MessageQueue&) = delete;

    // Waits for the next message; nullopt at the end. The one before it counts
    // as answered.
    std::optional<ClientMessage> next();

private:
    struct State;

    std::shared_ptr<State> state_;  // shared with the thread, which may outlive the queue
    util::StackSizedThread thread_;
};

} // namespace mtype::lsp
