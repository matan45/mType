#include "AsyncContinuation.hpp"
#include <iterator>
#include <utility>
#include "../VirtualMachine.hpp"
#include "../../../gc/WriteBarrier.hpp"
#include "../../../runtime/EventLoop.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/PromiseValue.hpp"

namespace vm::runtime
{
    AsyncContinuation::AsyncContinuation(std::weak_ptr<VirtualMachine> owner,
                                         std::shared_ptr<value::PromiseValue> result)
        : vm(std::move(owner)), promiseOfCall(std::move(result))
    {
    }

    // Calls that await one another form a chain as long as the recursion that
    // made it. It goes one after the other, not one inside the other, or the
    // native stack would overflow.
    AsyncContinuation::~AsyncContinuation()
    {
        noteLost();
        call.releaseStackObjects();
        struct Held { std::shared_ptr<value::PromiseValue> promise; std::vector<value::Value> operands; };
        thread_local std::vector<Held>* chain = nullptr;
        if (chain)
        {
            chain->push_back({std::move(promiseOfCall), std::move(operands)});
            return;
        }
        std::vector<Held> links;
        chain = &links;
        promiseOfCall.reset();
        operands.clear();
        while (!links.empty())
        {
            const Held next = std::move(links.back());
            links.pop_back();
        }
        chain = nullptr;
    }

    void AsyncContinuation::visitEdges(const std::function<void(const gc::GCEdge&)>& visit) const
    {
        const auto visitValue = [&visit](const value::Value& held) {
            if (value::isStackObject(held)) return;  // owned by the frame, not counted
            if (const auto edge = gc::edgeOf(held, false); edge.object) visit(edge);
        };
        const auto visitOwned = [&visit](void* object) {
            gc::GCEdge edge;
            edge.object = object;
            if (object) visit(edge);
        };
        visitOwned(promiseOfCall.get());
        visitOwned(call.thisInstance.get());
        for (const auto& operand : operands) visitValue(operand);
        for (size_t i = 0; i < call.stackObjectsCount; ++i)
        {
            call.stackObjects[i]->visitReferenceValues(visitValue);
        }
        // A lambda that captured the variables may outlive the call.
        if (call.sharedFrame && call.sharedFrame.use_count() == 1)
        {
            for (const auto& local : call.sharedFrame->locals) visitValue(local);
        }
    }

    void AsyncContinuation::takeTopCall(std::vector<CallFrame>& calls, std::vector<value::Value>& stack,
                                        size_t awaitInstruction, const std::shared_ptr<value::PromiseValue>& promise)
    {
        awaitedPromise = promise;
        CallFrame& top = calls.back();
        const auto first = stack.begin() + static_cast<std::ptrdiff_t>(top.frameBase);
        operands.assign(std::make_move_iterator(first), std::make_move_iterator(stack.end()));
        stack.erase(first, stack.end());
        call = std::move(top);
        // Its stack objects are this continuation's now: not released here.
        calls.pop_back();
        awaitIP = awaitInstruction;
        waiting = true;
    }

    void AsyncContinuation::takeCompiledCall(CallFrame& top, std::vector<value::Value> values,
                                             size_t awaitInstruction,
                                             const std::shared_ptr<value::PromiseValue>& promise)
    {
        awaitedPromise = promise;
        operands = std::move(values);
        CallFrame shell{};
        shell.returnAddress = top.returnAddress;
        shell.frameBase = top.frameBase;
        shell.localBase = top.localBase;
        shell.functionName = top.functionName;
        shell.programIndex = top.programIndex;
        call = std::exchange(top, std::move(shell));
        // The bases of a compiled call say nothing: its values were not on the
        // stack. They count from the first local.
        call.frameBase = 0;
        call.localBase = 0;
        awaitIP = awaitInstruction;
        waiting = true;
    }

    void AsyncContinuation::putBack(std::vector<CallFrame>& calls, std::vector<value::Value>& stack)
    {
        const size_t locals = call.localBase - call.frameBase;
        call.frameBase = stack.size();
        call.localBase = stack.size() + locals;
        call.returnAddress = END_OF_CALL;
        call.isResumed = true;
        stack.insert(stack.end(), std::make_move_iterator(operands.begin()), std::make_move_iterator(operands.end()));
        operands.clear();
        calls.push_back(std::move(call));
        call.stackObjectsCount = 0;  // the frame on the stack owns them
        waiting = false;
    }

    void AsyncContinuation::onSettled(const value::PromiseOutcome& settled)
    {
        outcome = settled;
        const auto running = vm.lock();
        if (!running) return;
        running->ensureEventLoop()->enqueueJob([self = shared_from_this()]
        {
            if (const auto machine = self->vm.lock()) machine->resume(*self, std::exchange(self->outcome, {}));
        });
    }

    void AsyncContinuation::noteLost()
    {
        if (!waiting) return;
        if (const auto machine = vm.lock()) machine->noteLostWait(*this);  // else the VM goes too
    }

    void AsyncContinuation::clearForGC()
    {
        noteLost();
        abandon();
    }

    void AsyncContinuation::abandon() noexcept
    {
        call.releaseStackObjects();
        call = CallFrame{};
        operands.clear();
        waiting = false;
    }
}
