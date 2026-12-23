#include "VirtualMachine.hpp"
#include <cstddef>
#include <iterator>
#include <memory>
#include <utility>
#include <vector>
#include "utils/ExceptionHandler.hpp"
#include "utils/NullAccessMessages.hpp"
#include "utils/NullCheckUtils.hpp"
#include "../../value/ValueShim.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../errors/UserException.hpp"
#include "../../value/PromiseValue.hpp"
#include "../../value/AsyncPromiseValue.hpp"
#include "../../runtime/EventLoop.hpp"

namespace vm::runtime
{
    namespace
    {
        // MYT-647: an async body's RETURN leaves its own Promise on the stack
        // (CREATE_PROMISE wraps the returned value), and outerPromise stands
        // for that same call, so outerPromise takes that promise's outcome.
        // One level only: a body declared Promise<Promise<X>> still gives a
        // Promise<X>. Resolving outerPromise with the body's promise itself
        // made `await m.invoke(...)` give a Promise instead of the value.
        void adoptBodyPromise(const std::shared_ptr<value::AsyncPromiseValue>& outer,
                              const value::Value& body)
        {
            if (value::isPromiseInt(body))
            {
                outer->resolve(value::Value(value::asPromiseIntValue(body)));
                return;
            }
            if (!value::isPromise(body) || !value::asPromise(body))
            {
                outer->resolve(body);  // not a promise (MYT-636: ran off the end)
                return;
            }
            const auto& inner = value::asPromise(body);
            if (inner->isFulfilled())
            {
                outer->resolve(inner->getValue());
                return;
            }
            if (inner->isRejected())
            {
                outer->rejectWithException(inner->getExceptionValue(),
                                           inner->getExceptionTypeName(), inner->getError());
                return;
            }
            // Pending: CREATE_PROMISE only builds settled promises, so this is
            // not reached today. Follow the promise when it settles.
            auto pending = std::dynamic_pointer_cast<value::AsyncPromiseValue>(inner);
            if (!pending)
            {
                outer->resolve(body);
                return;
            }
            std::weak_ptr<value::AsyncPromiseValue> weakPending = pending;
            pending->then([outer](value::Value v) { outer->resolve(v); });
            pending->catch_([outer, weakPending](std::string error)
            {
                if (auto settled = weakPending.lock())
                {
                    outer->rejectWithException(settled->getExceptionValue(),
                                               settled->getExceptionTypeName(), error);
                }
                else
                {
                    outer->reject(error);
                }
            });
        }
    }

    ::runtime::EventLoop* VirtualMachine::ensureEventLoop()
    {
        if (!eventLoop)
        {
            eventLoop = std::make_unique<::runtime::EventLoop>();
        }
        return eventLoop.get();
    }

    // What an async invocation has to put back when it goes on after a wait:
    // its own frames and the operand stack above its base. The frames below
    // belong to whoever started it, who has gone on since, so the invocation
    // continues on top of whatever is there then.
    struct VirtualMachine::SuspendedInvocation
    {
        std::shared_ptr<value::AsyncPromiseValue> outerPromise;
        size_t instructionPointer;
        size_t finallyOffset;
        size_t frameBase;
        std::vector<CallFrame> frames;
        std::vector<value::Value> stack;
    };

    VirtualMachine::SuspendedInvocation VirtualMachine::takeInvocation(
        std::shared_ptr<value::AsyncPromiseValue> outerPromise, const NestedEntry& entry)
    {
        SuspendedInvocation taken{std::move(outerPromise), instructionPointer, currentFinallyOffset, entry.stackSize,
                                  {}, {}};
        const auto firstFrame = callStack.begin() + static_cast<std::ptrdiff_t>(entry.depth);
        taken.frames.assign(std::make_move_iterator(firstFrame), std::make_move_iterator(callStack.end()));
        callStack.erase(firstFrame, callStack.end());
        auto& stack = stackManager->getStack();
        const auto firstValue = stack.begin() + static_cast<std::ptrdiff_t>(entry.stackSize);
        taken.stack.assign(std::make_move_iterator(firstValue), std::make_move_iterator(stack.end()));
        stack.erase(firstValue, stack.end());
        return taken;
    }

    void VirtualMachine::resumeInvocation(SuspendedInvocation invocation, const value::Value* resolved)
    {
        // The caller of resolve() / reject() goes on after this: the driver
        // puts back what it finds here, whether the body suspends again,
        // completes or throws.
        const NestedEntry caller = captureNestedEntry();
        const size_t base = caller.stackSize;

        for (auto& frame : invocation.frames)
        {
            frame.frameBase = base + (frame.frameBase - invocation.frameBase);
            frame.localBase = base + (frame.localBase - invocation.frameBase);
            callStack.push_back(std::move(frame));
        }
        syncProgramToTopFrame();  // MYT-636
        instructionPointer = invocation.instructionPointer;
        currentFinallyOffset = invocation.finallyOffset;
        for (auto& v : invocation.stack)
        {
            stackManager->push(std::move(v));
        }
        if (resolved)
        {
            stackManager->push(*resolved);
        }
        driveAsyncInvocation(std::move(invocation.outerPromise), caller);
    }

    void VirtualMachine::continueWhenSettled(SuspendedInvocation invocation,
                                             const std::shared_ptr<value::AsyncPromiseValue>& awaited)
    {
        // One of the two callbacks runs, once.
        auto suspended = std::make_shared<SuspendedInvocation>(std::move(invocation));
        std::weak_ptr<VirtualMachine> weakSelf = weak_from_this();
        awaited->then([weakSelf, suspended](value::Value resolvedValue)
        {
            if (auto self = weakSelf.lock())
            {
                self->resumeInvocation(std::move(*suspended), &resolvedValue);
            }
        });
        std::weak_ptr<value::AsyncPromiseValue> weakAwaited = awaited;
        awaited->catch_([weakSelf, suspended, weakAwaited](std::string error)
        {
            auto self = weakSelf.lock();
            auto settled = weakAwaited.lock();
            if (self && settled)
            {
                self->interopPendingRejection = PendingAwaitRejection{
                    settled->getExceptionValue(), settled->getExceptionTypeName(), error};
                self->resumeInvocation(std::move(*suspended), nullptr);
            }
        });
    }

    void VirtualMachine::runAsyncBody(size_t targetDepth)
    {
        auto& currentProgram = executionCtx->program;

        while (callStack.size() > targetDepth)
        {
            if (instructionPointer >= currentProgram->getInstructionCount())
            {
                return;
            }
            try
            {
                if (interopPendingRejection.has_value())
                {
                    // The wait this body goes on from ended in a rejection.
                    auto rejection = std::move(*interopPendingRejection);
                    interopPendingRejection.reset();
                    // The AWAIT already advanced the instruction pointer.
                    throwAwaitRejection(rejection, currentProgram, --instructionPointer);
                }
                executeInstruction(currentProgram->getInstruction(instructionPointer));
            }
            catch (errors::UserException& e)
            {
                auto handlerResult = exceptionHandler->handleUserException(
                    e, instructionPointer, currentFinallyOffset, targetDepth);
                // An async function the body called: its own promise is
                // rejected, the body goes on.
                if (!handlerResult.handled && callStack.size() > targetDepth + 1 && rejectAsyncFrame(e))
                {
                    continue;
                }
                if (!handlerResult.handled)
                {
                    throw;  // rejects the invocation's promise
                }
                instructionPointer = handlerResult.newInstructionPointer;
                if (handlerResult.jumpedToFinally)
                {
                    enterFinallyWithPending(e, handlerResult.newInstructionPointer);
                }
                continue;
            }
            if (suspendedByAwait)
            {
                return;  // the AWAIT advanced the instruction pointer
            }
            instructionPointer++;
        }
    }

    // MYT-113: Drive an async method/lambda body across nested awaits.
    //
    // Caller has already pushed the inner call frame, set instructionPointer
    // to the body's entry, and pushed any args/captures. `entry` is the VM
    // state before that, restored before this method returns (whether the
    // body completes, throws, or suspends).
    //
    // On normal completion, `outerPromise` takes the outcome of the body's
    // own Promise (MYT-647: adopted one level, see adoptBodyPromise).
    // On unhandled UserException, `outerPromise` is rejected with it.
    // On AWAIT the body's frames are taken off the VM, and a continuation on
    // the awaited promise puts them back and re-enters this driver.
    void VirtualMachine::driveAsyncInvocation(std::shared_ptr<value::AsyncPromiseValue> outerPromise,
                                              const NestedEntry& entry)
    {
        const AwaitMode callerMode = awaitMode;
        awaitMode = AwaitMode::SuspendInvocation;
        auto restoreCaller = [&]() {
            restoreNestedEntry(entry);
            awaitMode = callerMode;
        };

        try
        {
            runAsyncBody(entry.depth);
            if (suspendedByAwait)
            {
                suspendedByAwait = false;
                const auto awaited = std::move(interopAwaitedPromise);
                auto invocation = takeInvocation(std::move(outerPromise), entry);
                restoreCaller();
                continueWhenSettled(std::move(invocation), awaited);
                return;  // outerPromise settles when the continuation runs.
            }

            // Body completed (MYT-636: or ran off the end of the program).
            requireFramesUnwound(entry.depth);
            value::Value finalResult = std::monostate{};
            if (stackManager->size() > entry.stackSize)
            {
                finalResult = stackManager->pop();
            }
            restoreCaller();
            adoptBodyPromise(outerPromise, finalResult);  // MYT-647
        }
        catch (errors::UserException& e)
        {
            restoreCaller();
            outerPromise->rejectWithException(
                e.getExceptionValue(), e.getExceptionTypeName(), e.what());
        }
        catch (const std::exception& e)
        {
            restoreCaller();
            outerPromise->reject(e.what());
        }
    }
}
