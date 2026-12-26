#include "MessageQueue.hpp"

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <unordered_map>
#include <utility>

namespace mtype::lsp {

using json = nlohmann::json;

namespace {

// Far above any LSP message; parsing is iterative, but copying and
// destroying a json value is not.
constexpr int MAX_JSON_DEPTH = 256;

constexpr std::size_t READER_STACK_BYTES = std::size_t{1024} * 1024;

json parseMessage(const std::string& content) {
    const auto limitDepth = [](int depth, json::parse_event_t, json&) {
        if (depth > MAX_JSON_DEPTH) throw RpcError(ErrorCode::ParseError, "message nested too deeply");
        return true;
    };
    try {
        return json::parse(content, limitDepth);
    } catch (const json::parse_error& e) {
        throw RpcError(ErrorCode::ParseError, e.what());
    }
}

bool isNotification(const json& body, const char* method) {
    return body.is_object() && !body.contains("id") && body.contains("method") && body.at("method") == method;
}

bool isRequest(const json& body) {
    return body.is_object() && body.contains("id") && body.contains("method");
}

// These take no time, and what comes after them depends on them.
bool isAlwaysRun(const json& request) {
    return request.at("method") == "initialize" || request.at("method") == "shutdown";
}

} // namespace

struct MessageQueue::State {
    // By the id as JSON: 1 and "1" are two ids.
    using Requests = std::unordered_map<std::string, std::shared_ptr<CancellationToken>>;

    State(std::shared_ptr<MessageReader> input, std::chrono::milliseconds time)
        : reader(std::move(input)), patience(time) {}

    void readAll();
    bool readOne();
    void add(ClientMessage message, bool isLast);
    void cancel(const json& body);
    void end() noexcept;
    void release();
    bool hasNext() const { return ended || !waiting.empty(); }

    const std::shared_ptr<MessageReader> reader;  // used by the thread only
    bool exited = false;                          // the same: whether it read `exit`
    const std::chrono::milliseconds patience;
    std::mutex mutex;                             // for all that follows
    std::condition_variable changed;
    std::deque<ClientMessage> waiting;
    Requests requests;                            // waiting or being handled, and can be cancelled
    std::string handled;                          // the id of the request that next() returned last
    bool ended = false;                           // nothing more is read
    bool isDone = false;                          // the server asks for no more messages
};

void MessageQueue::State::readAll() {
    try {
        while (readOne()) {}
    } catch (...) {
        // Out of memory: the server goes on to the end of what it has.
    }
    end();
}

// False after the last message.
bool MessageQueue::State::readOne() {
    MessageFrame frame{MessageFrame::Status::EndOfStream, ""};
    ClientMessage message;
    try {
        frame = reader->read();
        if (frame.status == MessageFrame::Status::Malformed) throw RpcError(ErrorCode::ParseError, frame.content);
        if (frame.status == MessageFrame::Status::Message) message.body = parseMessage(frame.content);
    } catch (...) {
        message.failure = std::current_exception();
    }
    if (isNotification(message.body, "$/cancelRequest")) {
        cancel(message.body);
        return true;
    }
    // A read that failed left the frame at EndOfStream: it would fail again.
    const bool isExit = isNotification(message.body, "exit");
    const bool isLast = isExit || frame.status == MessageFrame::Status::EndOfStream;
    if (message.failure || !message.body.is_null() || !isLast) add(std::move(message), isLast);
    exited = isExit;
    return !isLast;
}

void MessageQueue::State::add(ClientMessage message, bool isLast) {
    const std::lock_guard<std::mutex> lock(mutex);
    if (isRequest(message.body)) {
        message.cancellation = std::make_shared<CancellationToken>();
        if (!isAlwaysRun(message.body)) requests[message.body.at("id").dump()] = message.cancellation;
    }
    waiting.push_back(std::move(message));
    ended = isLast;
    changed.notify_all();
}

void MessageQueue::State::cancel(const json& body) {
    const auto params = body.find("params");
    if (params == body.end() || !params->is_object() || !params->contains("id")) return;
    const std::lock_guard<std::mutex> lock(mutex);
    // One that was answered meanwhile is not there any more.
    const auto request = requests.find(params->at("id").dump());
    if (request != requests.end()) request->second->cancel();
}

void MessageQueue::State::end() noexcept {
    std::unique_lock<std::mutex> lock(mutex);
    ended = true;
    changed.notify_all();
    if (!exited) changed.wait_for(lock, patience, [this] { return isDone; });
    for (const auto& [id, request] : requests) request->cancel();
}

// The thread need not wait for the server any more. Call with the lock held, as
// hasNext().
void MessageQueue::State::release() {
    isDone = true;
    changed.notify_all();
}

MessageQueue::MessageQueue(std::shared_ptr<MessageReader> reader, std::chrono::milliseconds patience)
    : state_(std::make_shared<State>(std::move(reader), patience))
    , thread_(READER_STACK_BYTES, [state = state_] { state->readAll(); })
{
}

MessageQueue::~MessageQueue() {
    bool ended = false;
    {
        const std::lock_guard<std::mutex> lock(state_->mutex);
        ended = state_->ended;
        state_->release();
    }
    if (ended) {
        thread_.join();
    } else {
        thread_.detach();
    }
}

std::optional<ClientMessage> MessageQueue::next() {
    std::unique_lock<std::mutex> lock(state_->mutex);
    state_->requests.erase(state_->handled);
    state_->handled.clear();
    state_->changed.wait(lock, [this] { return state_->hasNext(); });
    if (state_->waiting.empty()) {
        state_->release();
        return std::nullopt;
    }
    ClientMessage message = std::move(state_->waiting.front());
    state_->waiting.pop_front();
    if (message.cancellation) state_->handled = message.body.at("id").dump();
    return message;
}

bool MessageQueue::waitUntil(std::chrono::steady_clock::time_point limit) {
    std::unique_lock<std::mutex> lock(state_->mutex);
    return state_->changed.wait_until(lock, limit, [this] { return state_->hasNext(); });
}

} // namespace mtype::lsp
