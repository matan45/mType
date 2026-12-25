#pragma once

#include "RpcError.hpp"

#include <atomic>

namespace mtype::lsp {

// MYT-756 — whether the client still wants the answer to a request. The thread
// that reads the input sets it, the one that handles the request asks.
class CancellationToken {
public:
    void cancel() noexcept { cancelled_ = true; }
    bool isCancelled() const noexcept { return cancelled_; }

    // For the loops that can take long: ends the request, whose answer is
    // RequestCancelled then.
    void throwIfCancelled() const {
        if (isCancelled()) throw RpcError(ErrorCode::RequestCancelled, "the request was cancelled");
    }

    // For work that no request asked for.
    static const CancellationToken& none() {
        static const CancellationToken token;
        return token;
    }

private:
    std::atomic<bool> cancelled_{false};
};

} // namespace mtype::lsp
