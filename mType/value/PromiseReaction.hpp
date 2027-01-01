#pragma once
#include <exception>
#include <memory>
#include <optional>
#include <string>
#include "ValueType.hpp"
#include "../errors/SourceLocation.hpp"

namespace value
{
    class PromiseValue;

    // Why a promise was rejected. Shared with the event loop, which may have
    // to report it when the promise is long gone.
    struct PromiseRejection
    {
        Value exceptionValue = std::monostate{};       // nothing when a native gave only a text
        std::string exceptionTypeName;
        std::string message;
        std::optional<errors::SourceLocation> thrownAt;  // nothing when no code threw it
        // The error of the engine the exception stands for (UserException).
        std::exception_ptr engineError;
        bool handled = false;                          // somebody awaited the promise, or reacts to it
    };

    // What a promise settled with.
    struct PromiseOutcome
    {
        Value value = std::monostate{};
        std::shared_ptr<PromiseRejection> rejection;   // null when fulfilled

        bool isRejected() const noexcept { return rejection != nullptr; }
    };

    // What goes on once a promise settles.
    class PromiseReaction
    {
    public:
        virtual ~PromiseReaction() = default;

        // Called inside resolve() and reject(), in the order the reactions
        // were added. It only puts work on the event loop: no script code may
        // run in the middle of the code that settles a promise.
        virtual void onSettled(const PromiseOutcome& outcome) = 0;

        // The promise it settles then, for the cycle collector.
        virtual PromiseValue* settles() const noexcept { return nullptr; }
    };

    // Told about a promise that is rejected while nobody waits for it.
    class RejectionObserver
    {
    public:
        virtual ~RejectionObserver() = default;
        virtual void onUnhandled(std::shared_ptr<PromiseRejection> rejection) = 0;
    };
}
