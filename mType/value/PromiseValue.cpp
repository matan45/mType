#include "PromiseValue.hpp"
#include <stdexcept>
#include <utility>

namespace value
{
    PromiseValue::PromiseValue(const Value& result) : value(result), state(PromiseState::FULFILLED) {}

    PromiseValue::~PromiseValue() = default;

    void PromiseValue::requirePending(const char* wanted) const
    {
        if (isPending()) return;
        throw std::runtime_error(std::string("Cannot ") + wanted + " promise: Promise is already " +
                                 (isFulfilled() ? "fulfilled" : "rejected"));
    }

    void PromiseValue::resolve(const Value& result)
    {
        requirePending("resolve");
        value = result;
        finish(PromiseState::FULFILLED);
    }

    void PromiseValue::reject(const std::string& error)
    {
        PromiseRejection reason;
        reason.message = error;
        reject(std::move(reason));
    }

    void PromiseValue::reject(PromiseRejection reason)
    {
        requirePending("reject");
        if (reason.thrownAt && !reason.thrownAt->isKnown()) reason.thrownAt.reset();
        reason.handled = handled;
        rejection = std::make_shared<PromiseRejection>(std::move(reason));
        finish(PromiseState::REJECTED);
    }

    void PromiseValue::settle(const PromiseOutcome& outcome)
    {
        // A reason of its own: that the other promise was handled says nothing
        // about this one.
        if (outcome.isRejected()) reject(PromiseRejection(*outcome.rejection));
        else resolve(outcome.value);
    }

    void PromiseValue::finish(PromiseState outcome)
    {
        state = outcome;
        const auto waiting = std::exchange(reactions, {});
        const auto settled = getOutcome();
        for (const auto& reaction : waiting) reaction->onSettled(settled);
        reportUnhandled();
    }

    void PromiseValue::reportUnhandled()
    {
        if (isRejected() && !handled && observer) std::exchange(observer, nullptr)->onUnhandled(rejection);
    }

    const Value& PromiseValue::getValue() const
    {
        if (!isFulfilled()) throw std::runtime_error("Cannot get value from non-fulfilled promise");
        return value;
    }

    void PromiseValue::addReaction(std::shared_ptr<PromiseReaction> reaction)
    {
        markHandled();
        if (isPending()) reactions.push_back(std::move(reaction));
        else reaction->onSettled(getOutcome());
    }

    void PromiseValue::markHandled() noexcept
    {
        handled = true;
        if (rejection) rejection->handled = true;
    }

    void PromiseValue::setRejectionObserver(std::shared_ptr<RejectionObserver> newObserver)
    {
        observer = std::move(newObserver);
        reportUnhandled();
    }

    void PromiseValue::clearForGC()
    {
        value = std::monostate{};
        rejection = isRejected() ? std::make_shared<PromiseRejection>() : nullptr;
        reactions.clear();
    }
}
