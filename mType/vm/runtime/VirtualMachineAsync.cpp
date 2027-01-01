#include "VirtualMachine.hpp"
#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <span>
#include <utility>
#include <vector>
#include "context/AsyncContinuation.hpp"
#include "executors/ControlFlowExecutor.hpp"
#include "utils/AsyncRejection.hpp"
#include "utils/ErrorLocationHelper.hpp"
#include "utils/ExceptionHandler.hpp"
#include "utils/FrameTrace.hpp"
#include "utils/NullAccessMessages.hpp"
#include "utils/NullCheckUtils.hpp"
#include "utils/RunningCalls.hpp"
#include "utils/ScriptCalls.hpp"
#include "../../debugger/DebugHookHelper.hpp"
#include "../profiler/ProfilerHookHelper.hpp"
#include "../../value/ValueShim.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../errors/UserException.hpp"
#include "../../value/PromiseValue.hpp"
#include "../../runtime/EventLoop.hpp"

// The AWAIT instruction. A pending promise puts the call that awaits it aside
// (AsyncContinuation), and its caller goes on with the promise of the call.
namespace vm::runtime
{
    ::runtime::EventLoop* VirtualMachine::ensureEventLoop()
    {
        if (!eventLoop)
        {
            eventLoop = std::make_unique<::runtime::EventLoop>();
            eventLoop->setRejectionHandler(rejectionHandler);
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
            : vm(owner), instructionPointer(owner.instructionPointer),
              program(owner.program), executing(owner.executionCtx ? owner.executionCtx->program : nullptr),
              activation(owner.activation), resumed(std::exchange(owner.resumed, nullptr)),
              inJitFallback(std::exchange(owner.inJitFallbackInterpreter, false))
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
            vm.program = program;
            if (vm.executionCtx) vm.executionCtx->program = executing;
            vm.activation = activation;
            vm.resumed = resumed;
            vm.inJitFallbackInterpreter = inJitFallback;
        }

    private:
        VirtualMachine& vm;
        std::vector<value::Value> stack;
        std::vector<CallFrame> callStack;
        size_t instructionPointer;
        const bytecode::BytecodeProgram* program;
        const bytecode::BytecodeProgram* executing;
        const jit::JitActivation* activation;
        AsyncContinuation* resumed;
        bool inJitFallback;
    };

    std::vector<VirtualMachine::WaitingExecution> VirtualMachine::waitingExecutions() const
    {
        std::vector<WaitingExecution> waiting;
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

        if (promise->isPending() && canPutTopCallAside())
        {
            putTopCallAside(promise);
            return;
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

    bool VirtualMachine::canPutTopCallAside() const
    {
        if (callStack.empty()) return false;
        const CallFrame& top = callStack.back();
        const auto* function = programForFrame(top)->getFunctionMeta(top.functionName);
        return function ? function->isAsync : callStack.size() == 1 && top.programIndex == 0 &&
            top.functionName == scriptMainHandle;
    }

    void VirtualMachine::requireOwnStackObjects(std::span<value::Value> values) const
    {
        const auto owns = [](const CallFrame& frame, const runtimeTypes::klass::ObjectInstance* object) {
            const auto begin = frame.stackObjects.begin();
            const auto end = begin + static_cast<std::ptrdiff_t>(frame.stackObjectsCount);
            return std::find(begin, end, object) != end;
        };
        const CallFrame& top = callStack.back();
        bool borrows = top.thisInstanceRaw != nullptr;
        for (auto value = values.begin(); value != values.end() && !borrows; ++value)
        {
            if (!value::isStackObject(*value)) continue;
            const auto* object = value::asObjectInstanceRaw(*value);
            if (owns(top, object)) continue;
            // A variable whose block has ended still names its object, which
            // went back to the pool then.
            *value = value::Value(std::monostate{});
            borrows = std::any_of(callStack.begin(), callStack.end() - 1,
                                  [&](const CallFrame& caller) { return owns(caller, object); });
        }
        if (borrows)
        {
            throw errors::RuntimeException("Internal error: '" + frameName(top) +
                                           "' waits with an object that belongs to the frame of its caller");
        }
    }

    void VirtualMachine::putTopCallAside(const std::shared_ptr<value::PromiseValue>& awaited)
    {
        CallFrame& top = callStack.back();
        requireOwnStackObjects(std::span(stackManager->getStack()).subspan(top.frameBase));
        const bool isScript = !programForFrame(top)->getFunctionMeta(top.functionName);
        auto call = top.isResumed ? resumed->shared_from_this() : nullptr;
        if (!call)
        {
            call = newWaitingCall();
            if (isScript) script = call;
        }
        if (vm::profiler::ProfilerHookHelper::isProfilingEnabled())
        {
            vm::profiler::ProfilerHookHelper::onFunctionExit(frameName(top));
        }

        if (isDebugActive()) debugger::DebugHookHelper::callWaits(call.get(), utils::ScriptCalls(*this));

        // From here on as RETURN does, with the pending promise as the value.
        const size_t returnAddress = top.returnAddress;
        call->takeTopCall(callStack, stackManager->getStack(), instructionPointer, awaited);
        instructionPointer = returnAddress;
        syncProgramToTopFrame();
        stackManager->push(value::Value(call->result()));
        awaited->addReaction(call);
    }

    bool VirtualMachine::runLoopUntilSettled(const std::shared_ptr<value::PromiseValue>& promise)
    {
        requireNativeStackForInterop();
        auto* loop = ensureEventLoop();
        const ParkedExecution parked(*this);
        if (loop->runUntil([&promise] { return !promise->isPending(); }) == ::runtime::LoopStatus::Stopped)
        {
            throw errors::RuntimeException("The event loop was stopped while this code waited");
        }
        return !promise->isPending();
    }

    value::Value VirtualMachine::waitInPlace(const std::shared_ptr<value::PromiseValue>& promise,
                                             const bytecode::BytecodeProgram* prog, size_t awaitIP)
    {
        promise->markHandled();
        if (promise->isPending() && !runLoopUntilSettled(promise))
        {
            throw errors::RuntimeException(
                "await would never end: nothing is left to run that could settle the promise");
        }
        if (promise->isRejected())
        {
            throwAwaitRejection(*promise->getRejection(), prog, awaitIP);
        }
        return promise->getValue();
    }

    std::shared_ptr<AsyncContinuation> VirtualMachine::newWaitingCall()
    {
        auto call = std::make_shared<AsyncContinuation>(weak_from_this(), std::make_shared<value::PromiseValue>());
        call->result()->setRejectionObserver(ensureEventLoop()->rejectionObserver());
        call->setCallSite(utils::callSiteOfTopCall(*this));
        waitingCalls.add(call);
        return call;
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
        const auto refuse = [this](const char* why) {
            utils::ErrorLocationHelper::throwUserException(environment, "IllegalStateException", why);
        };
        if (promise->isPending() && !blockOnEnabled)
        {
            refuse("blockOn() may not wait here: the host does not allow it. Await the promise in an async function");
        }
        promise->markHandled();
        if (promise->isPending() && !runLoopUntilSettled(promise))
        {
            refuse("blockOn would never end: nothing is left to run that could settle the promise");
        }
        if (promise->isRejected())
        {
            throwRejection(*promise->getRejection(),
                           utils::FrameTrace(*this).place().value_or(errors::SourceLocation{}));
        }
        return promise->getValue();
    }

    value::Value VirtualMachine::suspendCompiledCall(std::span<value::Value> locals, std::span<value::Value> operands,
                                                     const bytecode::BytecodeProgram& prog, size_t awaitIP)
    {
        const auto promise = requirePromise(operands.back(), &prog, awaitIP);
        if (!promise->isPending())
        {
            promise->markHandled();
            throwAwaitRejection(*promise->getRejection(), &prog, awaitIP);
        }

        std::vector<value::Value> values;
        values.reserve(locals.size() + operands.size());
        for (auto& local : locals) values.push_back(std::move(local));
        for (auto& operand : operands.first(operands.size() - 1)) values.push_back(std::move(operand));
        requireOwnStackObjects(values);
        // Compiled code keeps only the variables there that a lambda reads by
        // reference; the interpreter reads every one it finds there first.
        if (const auto& shared = callStack.back().sharedFrame)
        {
            for (size_t slot = 0; slot < locals.size(); ++slot) shared->mirrorLocal(slot, values[slot]);
        }
        const auto call = newWaitingCall();
        call->takeCompiledCall(callStack.back(), std::move(values), awaitIP, promise);
        ++compiledSuspensions;
        promise->addReaction(call);
        return value::Value(call->result());
    }

    bool VirtualMachine::rejectAsyncFrame(const errors::ScriptException& e, size_t floor)
    {
        if (!exceptionHandler->unwindToAsyncCall(floor)) return false;

        const auto* thrown = dynamic_cast<const errors::UserException*>(&e);
        auto rejected = thrown ? utils::rejectedPromiseFor(*thrown) : utils::rejectedPromiseFor(e, environment);
        controlFlowExecutor->handleReturn();
        watchRejection(rejected);
        stackManager->push(std::move(rejected));
        instructionPointer++;
        return true;
    }

    void VirtualMachine::setRejectionHandler(std::function<void(const value::PromiseRejection&)> handler)
    {
        rejectionHandler = std::move(handler);
        if (eventLoop) eventLoop->setRejectionHandler(rejectionHandler);
    }

    void VirtualMachine::watchPromise(const value::Value& promise)
    {
        // A fulfilled one has nothing to tell: no event loop for it.
        if (const auto& watched = value::asPromise(promise); watched && !watched->isFulfilled())
        {
            watched->setRejectionObserver(ensureEventLoop()->rejectionObserver());
        }
    }

    void VirtualMachine::throwUnhandled(const value::PromiseRejection& rejection) const
    {
        const std::string remark = "  nothing awaited the promise this rejected";
        try
        {
            // An error of the run time is reported as it was thrown.
            if (rejection.engineError) std::rethrow_exception(rejection.engineError);
            throwAwaitRejection(rejection, nullptr, 0);
        }
        catch (errors::UserException& thrown)
        {
            utils::FrameTrace::reportUncaught(thrown, remark);
            throw;
        }
        catch (errors::ScriptException& error)
        {
            auto trace = error.getStackTrace();
            trace.push_back(remark);
            error.setStackTrace(std::move(trace));
            throw;
        }
    }

    void VirtualMachine::throwAwaitRejection(const value::PromiseRejection& rejection,
                                             const bytecode::BytecodeProgram* prog,
                                             size_t awaitIP) const
    {
        const auto* loc = prog ? prog->getSourceLocation(awaitIP) : nullptr;
        throwRejection(rejection, loc ? errors::SourceLocation(loc->filename, loc->line, loc->column)
                                      : errors::SourceLocation{});
    }

    void VirtualMachine::throwRejection(const value::PromiseRejection& rejection,
                                        const errors::SourceLocation& location) const
    {
        const std::string typeName =
            rejection.exceptionTypeName.empty() ? "RuntimeException" : rejection.exceptionTypeName;

        if (!value::isObject(rejection.exceptionValue))
        {
            if (auto instance = utils::ErrorLocationHelper::makeUserExceptionInstance(
                    environment, typeName, rejection.message))
            {
                throw errors::UserException(instance->value, instance->className, location);
            }
        }
        // An exception object. When no exception class is loaded at all, the
        // message on its own: a report has nothing else to show.
        const auto& thrown = rejection.exceptionValue;
        errors::UserException raised(value::isObject(thrown) ? thrown : value::Value(rejection.message), typeName,
                                     rejection.thrownAt.value_or(location));
        if (rejection.thrownAt && location.isKnown()) raised.setAwaitedAt(location);
        raised.setEngineError(rejection.engineError);
        throw raised;
    }
}
