#include "VirtualMachine.hpp"
#include <cstddef>
#include <exception>
#include <memory>
#include <utility>
#include <vector>
#include "context/AsyncContinuation.hpp"
#include "utils/ScriptCalls.hpp"
#include "../../debugger/DebugHookHelper.hpp"
#include "../../runtime/EventLoop.hpp"
#include "../../value/PromiseValue.hpp"
#include "../../value/ValueShim.hpp"

// The calls that waited at an `await`, once the event loop runs them on.
namespace vm::runtime
{
    namespace
    {
        // The body returned a promise that is pending itself.
        class FollowPromise final : public value::PromiseReaction
        {
        public:
            explicit FollowPromise(std::shared_ptr<value::PromiseValue> follower) : follower(std::move(follower)) {}
            void onSettled(const value::PromiseOutcome& outcome) override { follower->settle(outcome); }
            value::PromiseValue* settles() const noexcept override { return follower.get(); }

        private:
            std::shared_ptr<value::PromiseValue> follower;
        };

        // `call` is the promise of an async call, and `returned` what its body
        // left: its own promise (CREATE_PROMISE wraps the returned value), so
        // `call` takes that one's outcome. One level only: a body declared
        // Promise<Promise<X>> still gives a Promise<X> (MYT-647).
        void adoptOutcome(const std::shared_ptr<value::PromiseValue>& call, const value::Value& returned)
        {
            const auto own = value::isPromise(returned) ? value::asPromise(returned) : nullptr;
            if (own) own->addReaction(std::make_shared<FollowPromise>(call));
            else if (value::isPromiseInt(returned)) call->resolve(value::Value(value::asPromiseIntValue(returned)));
            else call->resolve(returned);
        }
    }

    void VirtualMachine::resume(AsyncContinuation& call, const value::PromiseOutcome& settled)
    {
        if (!call.isWaiting()) return;  // abandoned
        const NestedEntry entry = captureNestedEntry();
        AsyncContinuation* const outer = std::exchange(resumed, &call);
        const bool isScript = script.get() == &call;
        instructionPointer = call.awaitAt();
        call.putBack(callStack, stackManager->getStack());
        syncProgramToTopFrame();
        if (isDebugActive()) debugger::DebugHookHelper::callGoesOn(&call, utils::ScriptCalls(*this));

        if (!settled.isRejected())
        {
            stackManager->push(settled.value);
            ++instructionPointer;
        }

        value::Value returned;
        std::exception_ptr failure;
        try
        {
            returned = interpretLoop(entry.depth, settled.rejection);
        }
        catch (...)
        {
            failure = std::current_exception();  // only the script's own code throws
        }
        resumed = outer;
        restoreNestedEntry(entry);
        if (call.isWaiting()) return;
        if (isScript)
        {
            script = nullptr;
            scriptFailure = failure;
            // As an error before it waited does: nothing else goes on.
            if (failure) ensureEventLoop()->stop();
        }
        else if (failure)
        {
            std::rethrow_exception(failure);
        }
        adoptOutcome(call.result(), returned);
    }

    void VirtualMachine::finishScript()
    {
        if (!scriptFailure) return;
        const auto failure = std::exchange(scriptFailure, nullptr);
        reset();
        std::rethrow_exception(failure);
    }
}
