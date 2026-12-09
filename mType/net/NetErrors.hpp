#pragma once
#include "../environment/Environment.hpp"
#include "../value/ValueType.hpp"
#include <memory>
#include <optional>
#include <string>

namespace value { class AsyncPromiseValue; }

namespace net
{
    // MYT-644: what a failed network operation becomes in the script.
    //
    // The error text of a network operation may start with "dns:",
    // "timeout:", "connection:" or "http:", which selects DnsException,
    // TimeoutException, ConnectionException or HttpException; any other text
    // gives NetworkException. A class the script has not loaded falls back
    // to NetworkException, then RuntimeException, then Exception. The
    // instance's `message` is the text after the prefix.
    struct NetError
    {
        value::Value instance;
        std::string className;
    };

    // Empty when `env` is null or none of those classes is loaded. Runs on
    // the VM thread (it takes an instance from the pool).
    std::optional<NetError> makeNetError(const std::shared_ptr<environment::Environment>& env,
                                         const std::string& raw);

    // Rejects `promise` with the instance makeNetError builds, so that a
    // script can catch it, or with the bare text when there is none. Either
    // way the promise's getError() is `raw`. Never throws: a failure to
    // settle the promise is logged.
    void rejectWithNetError(value::AsyncPromiseValue& promise,
                            const std::shared_ptr<environment::Environment>& env,
                            const std::string& raw) noexcept;

    // For a native running on the VM thread: throws the instance as a
    // catchable errors::UserException, or errors::RuntimeException(raw) when
    // no exception class is loaded.
    [[noreturn]] void throwNetError(const std::shared_ptr<environment::Environment>& env,
                                    const std::string& raw);
}
