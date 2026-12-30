#pragma once

#include <stdexcept>
#include <string>

namespace mtype::lsp {

// JSON-RPC 2.0 and LSP error codes the server replies with.
namespace ErrorCode {
    constexpr int ParseError = -32700;
    constexpr int InvalidRequest = -32600;
    constexpr int MethodNotFound = -32601;
    constexpr int InvalidParams = -32602;
    constexpr int InternalError = -32603;
    constexpr int ServerNotInitialized = -32002;
    constexpr int RequestCancelled = -32800;
}

// Thrown while a request is handled: its reply is this error (MYT-667).
class RpcError : public std::runtime_error {
public:
    RpcError(int code, const std::string& message) : std::runtime_error(message), code_(code) {}

    int code() const noexcept { return code_; }

private:
    int code_;
};

// A well-formed request whose answer is "no", e.g. renaming a keyword. The
// client shows the message; it is not a failure, so it is not logged.
class RequestRefused : public RpcError {
public:
    explicit RequestRefused(const std::string& message) : RpcError(ErrorCode::InvalidParams, message) {}
};

} // namespace mtype::lsp
