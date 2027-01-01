#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "PromiseReaction.hpp"
#include "ValueType.hpp"

namespace value
{
    enum class PromiseState : std::uint8_t
    {
        PENDING,
        FULFILLED,
        REJECTED
    };

    /**
     * @brief Runtime representation of a Promise<T>
     *
     * Belongs to the thread of the VM, as every script value does: a
     * background thread settles one through the event loop
     * (EventLoop::post, EventLoop::expectCompletion).
     *
     * Settling runs nothing that waits for the promise. Each reaction puts
     * its work on the event loop, which runs it after the current code.
     */
    class PromiseValue final
    {
    public:
        PromiseValue() = default;                    // pending
        explicit PromiseValue(const Value& result);  // fulfilled
        ~PromiseValue();
        PromiseValue(const PromiseValue&) = delete;
        PromiseValue& operator=(const PromiseValue&) = delete;

        PromiseState getState() const noexcept { return state; }
        bool isPending() const noexcept { return state == PromiseState::PENDING; }
        bool isFulfilled() const noexcept { return state == PromiseState::FULFILLED; }
        bool isRejected() const noexcept { return state == PromiseState::REJECTED; }

        // Each throws std::runtime_error when the promise is settled already.
        void resolve(const Value& result);
        void reject(PromiseRejection reason);
        void reject(const std::string& error);
        // As another promise did.
        void settle(const PromiseOutcome& outcome);

        // The value; throws std::runtime_error unless it is fulfilled.
        const Value& getValue() const;
        // Of a pending promise: neither a value nor a rejection.
        PromiseOutcome getOutcome() const { return {value, rejection}; }
        // Null unless it is rejected.
        const std::shared_ptr<PromiseRejection>& getRejection() const noexcept { return rejection; }

        std::string getError() const { return rejection ? rejection->message : std::string{}; }

        // Somebody waits for it now, so a rejection is handled. The reaction
        // of a promise that is settled already is told at once.
        void addReaction(std::shared_ptr<PromiseReaction> reaction);
        // Of a pending promise: what waits for it, for a stack trace.
        const std::vector<std::shared_ptr<PromiseReaction>>& pendingReactions() const noexcept { return reactions; }
        void markHandled() noexcept;
        // Whom to tell when it is rejected (or was already) and nobody waits.
        void setRejectionObserver(std::shared_ptr<RejectionObserver> newObserver);

        // Breaks a cycle the garbage collector found.
        void clearForGC();

    private:
        void requirePending(const char* wanted) const;
        void finish(PromiseState outcome);
        void reportUnhandled();

        Value value = std::monostate{};
        std::shared_ptr<PromiseRejection> rejection;
        std::vector<std::shared_ptr<PromiseReaction>> reactions;
        std::shared_ptr<RejectionObserver> observer;
        PromiseState state = PromiseState::PENDING;
        bool handled = false;
    };
}
