#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>
#include "ExecutionContext.hpp"
#include "../../../value/PromiseReaction.hpp"
#include "../../../value/ValueType.hpp"

namespace value { class PromiseValue; }
namespace gc { struct GCEdge; }

namespace vm::runtime
{
    class VirtualMachine;

    // Where a call was made, for a trace. Its program is named by its id: it
    // may be gone by then.
    struct CallSite
    {
        uint32_t program = 0;
        bytecode::FunctionNameHandle caller = bytecode::INVALID_FN_HANDLE;
        size_t instruction = 0;
    };

    /**
     * A call that waits at an `await`: of an async function, or the script's
     * own code. Its caller has gone on with result(), the promise of the call.
     *
     * The awaited promise owns it, as its reaction, and it owns result():
     * nothing else keeps it, so a call that waits for a promise nobody can
     * settle any more goes away with that promise. (The VM owns the script's.)
     * A call that waits again uses the same continuation.
     */
    class AsyncContinuation final : public value::PromiseReaction,
                                    public std::enable_shared_from_this<AsyncContinuation>
    {
    public:
        AsyncContinuation(std::weak_ptr<VirtualMachine> owner, std::shared_ptr<value::PromiseValue> result);
        ~AsyncContinuation() override;
        AsyncContinuation(const AsyncContinuation&) = delete;
        AsyncContinuation& operator=(const AsyncContinuation&) = delete;

        // Takes the top call and its operands off the stacks. The rest of the
        // stacks is as it was before the call pushed its first argument.
        void takeTopCall(std::vector<CallFrame>& calls, std::vector<value::Value>& stack, size_t awaitInstruction,
                         const std::shared_ptr<value::PromiseValue>& promise);
        // The same for a call that ran compiled and kept its values itself:
        // its locals, then its operands. `top` stays on the call stack, empty,
        // for the caller of the compiled code to pop.
        void takeCompiledCall(CallFrame& top, std::vector<value::Value> values, size_t awaitInstruction,
                              const std::shared_ptr<value::PromiseValue>& promise);
        // Puts them on top of what the stacks hold now, which need not be as
        // much as when the call was made. Returning from it ends the loop
        // that runs it.
        void putBack(std::vector<CallFrame>& calls, std::vector<value::Value>& stack);

        void onSettled(const value::PromiseOutcome& settled) override;

        // It can never go on: its program is gone. Its promise stays pending.
        void abandon() noexcept;
        // The collector found that nothing can settle what it waits for.
        void clearForGC();
        // Counts the calls of a VM in the order in which they began to wait.
        size_t number() const noexcept { return order; }
        void setNumber(size_t newNumber) noexcept { order = newNumber; }

        // What it keeps alive, for the cycle collector.
        void visitEdges(const std::function<void(const gc::GCEdge&)>& visit) const;

        value::PromiseValue* settles() const noexcept override { return promiseOfCall.get(); }

        bool isWaiting() const noexcept { return waiting; }
        const std::shared_ptr<value::PromiseValue>& result() const noexcept { return promiseOfCall; }
        // The AWAIT, in the program of frame(). Both are of a waiting call.
        size_t awaitAt() const noexcept { return awaitIP; }
        // Empty for the script's own code.
        const CallSite& callSite() const noexcept { return madeAt; }
        void setCallSite(const CallSite& site) noexcept { madeAt = site; }
        // Not kept alive by the call.
        std::shared_ptr<value::PromiseValue> awaited() const { return awaitedPromise.lock(); }
        CallFrame& frame() noexcept { return call; }
        const CallFrame& frame() const noexcept { return call; }
        const std::vector<value::Value>& values() const noexcept { return operands; }

        // A resumed call returns here: no program has code at it.
        static constexpr size_t END_OF_CALL = static_cast<size_t>(-2);

    private:
        std::weak_ptr<VirtualMachine> vm;
        std::shared_ptr<value::PromiseValue> promiseOfCall;
        std::weak_ptr<value::PromiseValue> awaitedPromise;
        CallFrame call{};
        std::vector<value::Value> operands;
        value::PromiseOutcome outcome;  // of the promise it waited for
        // MYT-483: what the host keeps with the call while it waits.
        std::shared_ptr<void> hostContext;
        CallSite madeAt;
        size_t awaitIP = 0;
        size_t order = 0;
        bool waiting = false;

        void noteLost();
    };
}
