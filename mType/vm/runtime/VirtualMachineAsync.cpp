#include "VirtualMachine.hpp"
#include <cstddef>
#include "executors/ControlFlowExecutor.hpp"
#include "utils/AsyncRejection.hpp"
#include "utils/ErrorLocationHelper.hpp"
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
    ::runtime::EventLoop* VirtualMachine::ensureEventLoop()
    {
        if (!eventLoop)
        {
            eventLoop = std::make_unique<::runtime::EventLoop>();
        }
        return eventLoop.get();
    }

    void VirtualMachine::executeAwait()
    {
        value::Value promiseVal = stackManager->pop();

        // Fast path: inline resolved-Promise<Int> form. The value is stored
        // directly in payload_ — no heap PromiseValue, no event-loop hop, no
        // dynamic_pointer_cast. By construction this form is only produced
        // for synchronously-resolved values, so we always take the fulfilled
        // branch.
        if (value::isPromiseInt(promiseVal))
        {
            stackManager->push(value::Value(value::asPromiseIntValue(promiseVal)));
            return;
        }

        if (!value::isPromise(promiseVal))
        {
            const auto* running = executionCtx ? executionCtx->program : program;
            if (utils::isNullValue(promiseVal))
            {
                utils::ErrorLocationHelper::throwUserExceptionAt(
                    running, instructionPointer, environment, "NullPointerException",
                    utils::NullAccessMessages::await());
            }
            utils::ErrorLocationHelper::throwErrorAt<errors::RuntimeException>(
                running, instructionPointer, "await can only be used on Promise values");
        }

        auto promise = value::asPromise(promiseVal);
        if (!promise)
        {
            throw errors::RuntimeException("Null promise in await expression");
        }

        if (promise->isFulfilled())
        {
            stackManager->push(promise->getValue());
            return;
        }

        if (promise->isRejected())
        {
            throwAwaitRejection(
                PendingAwaitRejection{promise->getExceptionValue(), promise->getExceptionTypeName(),
                                      promise->getError()},
                executionCtx ? executionCtx->program : program, instructionPointer);
        }

        noteSuspension();
        auto asyncPromise = std::dynamic_pointer_cast<value::AsyncPromiseValue>(promise);

        // MYT-113: Async-interop mode. invokeMethod/invokeStaticMethod/invokeLambda
        // for an async target run the body in this mode and drive resumption via
        // a continuation chained on the awaited promise (instead of going through
        // the event loop's task suspend/resume machinery, which can't be re-entered
        // safely from C++ interop). We hand the awaited promise back to the inner
        // loop and just flag suspension; the interop driver picks up from there.
        if (inInteropAsyncMode)
        {
            if (!asyncPromise)
            {
                throw errors::RuntimeException(
                    "Cannot await non-AsyncPromiseValue inside async interop invocation");
            }
            interopAwaitedPromise = asyncPromise;
            instructionPointer++;  // advance past AWAIT for clean resumption
            suspendedByAwait = true;
            return;
        }

        if (!eventLoop)
        {
            throw errors::RuntimeException(
                "Promise is not fulfilled and no event loop is available. "
                "Initialize an EventLoop for non-blocking async/await support.");
        }

        if (!asyncPromise)
        {
            throw errors::RuntimeException(
                "Cannot await unfulfilled Promise without AsyncPromiseValue callback support. "
                "Use AsyncPromiseValue for true async/await functionality.");
        }

        std::weak_ptr<VirtualMachine> weakVM = weak_from_this();
        auto taskId = this->currentTaskId;

        asyncPromise->then([weakVM, taskId](value::Value resolvedValue)
        {
            if (auto vm = weakVM.lock())
            {
                if (vm->savedState.has_value())
                {
                    vm->savedState->stack.push_back(resolvedValue);
                }
                else
                {
                    vm->stackManager->push(resolvedValue);
                }
                if (vm->eventLoop)
                    vm->eventLoop->resumeTask(taskId, resolvedValue);
            }
        });

        // Weak: the promise holds this callback, so a strong one would keep a
        // promise nobody settles, and itself, alive for good.
        std::weak_ptr<value::PromiseValue> weakPromise = promise;
        asyncPromise->catch_([weakVM, taskId, weakPromise](std::string error)
        {
            const auto promise = weakPromise.lock();
            const auto vm = weakVM.lock();
            if (vm && promise)
            {
                vm->pendingAwaitRejection = PendingAwaitRejection{
                    promise->getExceptionValue(),
                    promise->getExceptionTypeName(),
                    error
                };
                if (vm->eventLoop)
                    vm->eventLoop->resumeTask(taskId, value::Value(std::monostate{}));
            }
        });

        instructionPointer++;
        savedState = saveState();
        eventLoop->suspendCurrentTask(promise);
        suspendedByAwait = true;
    }

    void VirtualMachine::noteSuspension() const
    {
        size_t site = instructionPointer;
        for (auto frame = callStack.rbegin(); frame != callStack.rend(); ++frame)
        {
            // The list is empty while the main program is the only one.
            const auto* owner = frame->programIndex < loadedPrograms.size()
                ? loadedPrograms[frame->programIndex] : program;
            if (owner) owner->noteSuspension(site);
            site = frame->returnAddress;
        }
    }

    bool VirtualMachine::rejectAsyncFrame(const errors::UserException& e)
    {
        if (callStack.empty()) return false;
        const auto* running = executionCtx && executionCtx->program ? executionCtx->program : program;
        const auto* function = running->getFunctionMeta(callStack.back().functionName);
        if (!function || !function->isAsync) return false;

        controlFlowExecutor->handleReturn();
        stackManager->push(utils::rejectedPromiseFor(e));
        instructionPointer++;
        return true;
    }

    void VirtualMachine::throwAwaitRejection(const PendingAwaitRejection& rejection,
                                             const bytecode::BytecodeProgram* prog,
                                             size_t awaitIP) const
    {
        const std::string typeName =
            rejection.exceptionTypeName.empty() ? "RuntimeException" : rejection.exceptionTypeName;
        const auto* loc = prog ? prog->getSourceLocation(awaitIP) : nullptr;
        const errors::SourceLocation location =
            loc ? errors::SourceLocation(loc->filename, loc->line, loc->column) : errors::SourceLocation{};

        if (!value::isObject(rejection.exceptionValue))
        {
            if (auto instance = utils::ErrorLocationHelper::makeUserExceptionInstance(
                    environment, typeName, rejection.errorMessage))
            {
                throw errors::UserException(instance->value, instance->className, location);
            }
        }
        // An exception object, or no exception class loaded at all.
        throw errors::UserException(rejection.exceptionValue, typeName, location);
    }

    VirtualMachine::VMState VirtualMachine::saveState() const
    {
        VMState state;
        state.instructionPointer = instructionPointer;
        state.stack = stackManager->getStack(); // Get copy of entire stack
        state.callStack = callStack;
        return state;
    }

    void VirtualMachine::restoreState(const VMState& state)
    {
        instructionPointer = state.instructionPointer;
        stackManager->setStack(state.stack); // Restore entire stack
        callStack = state.callStack;
    }
}
