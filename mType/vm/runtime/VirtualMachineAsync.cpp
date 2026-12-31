#include "VirtualMachine.hpp"
#include <cstddef>
#include <memory>
#include <optional>
#include <utility>
#include <vector>
#include "executors/ControlFlowExecutor.hpp"
#include "utils/AsyncRejection.hpp"
#include "utils/ErrorLocationHelper.hpp"
#include "utils/FrameTrace.hpp"
#include "utils/NullAccessMessages.hpp"
#include "utils/NullCheckUtils.hpp"
#include "../../value/ValueShim.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../errors/UserException.hpp"
#include "../../value/PromiseValue.hpp"
#include "../../value/AsyncPromiseValue.hpp"
#include "../../runtime/EventLoop.hpp"

// The AWAIT instruction, and how execution waits for a promise that is still
// pending (see AwaitMode).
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

    // What the VM was executing when a wait began in place, set aside while
    // the event loop runs other tasks on the same VM. The vectors are swapped
    // out, not copied, so the native frames below keep what they point into.
    class VirtualMachine::ParkedExecution
    {
    public:
        explicit ParkedExecution(VirtualMachine& owner)
            : vm(owner), instructionPointer(owner.instructionPointer), taskId(owner.currentTaskId),
              program(owner.program), executing(owner.executionCtx ? owner.executionCtx->program : nullptr),
              activation(owner.activation),
              mode(owner.awaitMode, AwaitMode::SuspendTask)
        {
            stack.swap(vm.stackManager->getStack());
            callStack.swap(vm.callStack);
            vm.activation = nullptr;
            vm.parkedStacks.push_back({&stack, &callStack, instructionPointer});
        }
        ParkedExecution(const ParkedExecution&) = delete;
        ParkedExecution& operator=(const ParkedExecution&) = delete;
        ~ParkedExecution()
        {
            vm.parkedStacks.pop_back();
            vm.stackManager->getStack().swap(stack);
            vm.callStack.swap(callStack);
            vm.instructionPointer = instructionPointer;
            vm.currentTaskId = taskId;
            vm.program = program;
            if (vm.executionCtx) vm.executionCtx->program = executing;
            vm.activation = activation;
        }

    private:
        VirtualMachine& vm;
        std::vector<value::Value> stack;
        std::vector<CallFrame> callStack;
        size_t instructionPointer;
        size_t taskId;
        const bytecode::BytecodeProgram* program;
        const bytecode::BytecodeProgram* executing;
        const jit::JitActivation* activation;
        AwaitModeScope mode;
    };

    std::vector<VirtualMachine::WaitingExecution> VirtualMachine::waitingExecutions() const
    {
        std::vector<WaitingExecution> waiting;
        if (savedState)
        {
            waiting.push_back({&savedState->callStack, savedState->instructionPointer - 1});
        }
        for (const auto& parked : parkedStacks)
        {
            waiting.push_back({parked.frames, parked.awaitAt});
        }
        return waiting;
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

        const auto* executing = executionCtx ? executionCtx->program : program;
        const auto promise = requirePromise(promiseVal, executing, instructionPointer);
        if (promise->isFulfilled())
        {
            stackManager->push(promise->getValue());
            return;
        }

        if (promise->isPending())
        {
            noteSuspension();
            if (suspendUntilSettled(promise))
            {
                return;
            }
        }
        stackManager->push(waitInPlace(promise, executing, instructionPointer));
    }

    std::shared_ptr<value::PromiseValue> VirtualMachine::requirePromise(
        const value::Value& awaited, const bytecode::BytecodeProgram* prog, size_t awaitIP) const
    {
        auto promise = value::isPromise(awaited) ? value::asPromise(awaited) : nullptr;
        if (promise)
        {
            return promise;
        }
        if (value::isPromise(awaited) || utils::isNullValue(awaited))
        {
            utils::ErrorLocationHelper::throwUserExceptionAt(
                prog, awaitIP, environment, "NullPointerException", utils::NullAccessMessages::await());
        }
        utils::ErrorLocationHelper::throwErrorAt<errors::RuntimeException>(
            prog, awaitIP, "await can only be used on Promise values");
    }

    bool VirtualMachine::suspendUntilSettled(const std::shared_ptr<value::PromiseValue>& promise)
    {
        auto asyncPromise = std::dynamic_pointer_cast<value::AsyncPromiseValue>(promise);
        if (!asyncPromise)
        {
            return false;  // it calls nobody back; the loop can only be watched
        }
        if (awaitMode == AwaitMode::SuspendInvocation)
        {
            // MYT-113: the driver goes on from a continuation chained on the
            // awaited promise.
            interopAwaitedPromise = asyncPromise;
            instructionPointer++;  // advance past AWAIT for clean resumption
            suspendedByAwait = true;
            return true;
        }
        if (awaitMode == AwaitMode::SuspendTask && eventLoop && eventLoop->isRunning(currentTaskId))
        {
            suspendTaskUntilSettled(asyncPromise);
            return true;
        }
        return false;
    }

    void VirtualMachine::suspendTaskUntilSettled(const std::shared_ptr<value::AsyncPromiseValue>& promise)
    {
        std::weak_ptr<VirtualMachine> weakVM = weak_from_this();
        auto taskId = this->currentTaskId;

        promise->then([weakVM, taskId](value::Value resolvedValue)
        {
            if (auto vm = weakVM.lock())
            {
                if (vm->savedState.has_value())
                {
                    vm->savedState->stack.push_back(resolvedValue);
                }
                if (vm->eventLoop)
                    vm->eventLoop->resumeTask(taskId, resolvedValue);
            }
        });

        // Weak: the promise holds this callback, so a strong one would keep a
        // promise nobody settles, and itself, alive for good.
        std::weak_ptr<value::AsyncPromiseValue> weakPromise = promise;
        promise->catch_([weakVM, taskId, weakPromise](std::string)
        {
            const auto promise = weakPromise.lock();
            const auto vm = weakVM.lock();
            if (vm && promise)
            {
                vm->pendingAwaitRejection = PendingAwaitRejection::of(*promise);
                if (vm->eventLoop)
                    vm->eventLoop->resumeTask(taskId, value::Value(std::monostate{}));
            }
        });

        instructionPointer++;
        savedState = takeState();
        eventLoop->suspendCurrentTask(promise);
        suspendedByAwait = true;
    }

    value::Value VirtualMachine::waitInPlace(const std::shared_ptr<value::PromiseValue>& promise,
                                             const bytecode::BytecodeProgram* prog, size_t awaitIP)
    {
        if (promise->isPending())
        {
            requireNativeStackForInterop();
            ++waitsInPlace;
            auto* loop = ensureEventLoop();
            ParkedExecution parked(*this);
            if (!loop->runUntil([&promise] { return !promise->isPending(); }))
            {
                throw errors::RuntimeException(
                    "await would never end: nothing is left to run that could settle the promise");
            }
        }
        if (promise->isRejected())
        {
            throwAwaitRejection(PendingAwaitRejection::of(*promise), prog, awaitIP);
        }
        return promise->getValue();
    }

    value::Value VirtualMachine::awaitFromJit(const value::Value& awaited, const bytecode::BytecodeProgram* prog,
                                              size_t awaitIP)
    {
        const auto promise = requirePromise(awaited, prog, awaitIP);
        if (promise->isPending() && prog)
        {
            prog->noteSuspension(awaitIP);
        }
        return waitInPlace(promise, prog, awaitIP);
    }

    value::Value VirtualMachine::blockOn(const value::Value& awaited)
    {
        if (value::isPromiseInt(awaited))
        {
            return value::Value(value::asPromiseIntValue(awaited));
        }
        const auto promise = value::isPromise(awaited) ? value::asPromise(awaited) : nullptr;
        if (!promise)
        {
            if (value::isPromise(awaited) || utils::isNullValue(awaited))
            {
                utils::ErrorLocationHelper::throwUserException(environment, "NullPointerException",
                                                               "Cannot wait for null with blockOn()");
            }
            throw errors::RuntimeException("blockOn: argument 1 must be a Promise");
        }
        if (promise->isPending())
        {
            if (!blockOnEnabled)
            {
                utils::ErrorLocationHelper::throwUserException(
                    environment, "IllegalStateException",
                    "blockOn() may not wait here: the host does not allow it. Await the promise in an async function");
            }
            requireNativeStackForInterop();
            ++waitsInPlace;
            auto* loop = ensureEventLoop();
            const ParkedExecution parked(*this);
            if (!loop->runUntil([&promise] { return !promise->isPending(); }))
            {
                utils::ErrorLocationHelper::throwUserException(
                    environment, "IllegalStateException",
                    "blockOn would never end: nothing is left to run that could settle the promise");
            }
        }
        if (promise->isRejected())
        {
            throwRejection(PendingAwaitRejection::of(*promise),
                           utils::FrameTrace(*this).place().value_or(errors::SourceLocation{}));
        }
        return promise->getValue();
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

    VirtualMachine::PendingAwaitRejection VirtualMachine::PendingAwaitRejection::of(const value::PromiseValue& promise)
    {
        return {promise.getExceptionValue(), promise.getExceptionTypeName(), promise.getError(), promise.getThrownAt()};
    }

    void VirtualMachine::throwAwaitRejection(const PendingAwaitRejection& rejection,
                                             const bytecode::BytecodeProgram* prog,
                                             size_t awaitIP) const
    {
        const auto* loc = prog ? prog->getSourceLocation(awaitIP) : nullptr;
        throwRejection(rejection, loc ? errors::SourceLocation(loc->filename, loc->line, loc->column)
                                      : errors::SourceLocation{});
    }

    void VirtualMachine::throwRejection(const PendingAwaitRejection& rejection,
                                        const errors::SourceLocation& location) const
    {
        const std::string typeName =
            rejection.exceptionTypeName.empty() ? "RuntimeException" : rejection.exceptionTypeName;

        if (!value::isObject(rejection.exceptionValue))
        {
            if (auto instance = utils::ErrorLocationHelper::makeUserExceptionInstance(
                    environment, typeName, rejection.errorMessage))
            {
                throw errors::UserException(instance->value, instance->className, location);
            }
        }
        // An exception object, or no exception class loaded at all.
        errors::UserException raised(rejection.exceptionValue, typeName, rejection.thrownAt.value_or(location));
        if (rejection.thrownAt) raised.setAwaitedAt(location);
        throw raised;
    }

    VirtualMachine::VMState VirtualMachine::takeState()
    {
        VMState state;
        state.instructionPointer = instructionPointer;
        state.stack.swap(stackManager->getStack());
        state.callStack.swap(callStack);
        return state;
    }

    void VirtualMachine::restoreState(VMState state)
    {
        instructionPointer = state.instructionPointer;
        stackManager->getStack().swap(state.stack);
        callStack.swap(state.callStack);
    }
}
