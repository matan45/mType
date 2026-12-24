#include "VirtualMachine.hpp"
#include <cstddef>
#include <iterator>
#include <memory>
#include <string>
#include <utility>
#include "context/SuspendedBody.hpp"
#include "utils/AsyncRejection.hpp"
#include "utils/ExceptionHandler.hpp"
#include "utils/FrameTrace.hpp"
#include "../../errors/ScriptException.hpp"
#include "../../errors/UserException.hpp"
#include "../../value/AsyncPromiseValue.hpp"
#include "../../value/PromiseValue.hpp"
#include "../../value/ValueShim.hpp"

// MYT-113: async bodies started from native code (invokeMethod,
// invokeStaticMethod, invokeLambda, a reflective call).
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

    // Drives an async method/lambda body across nested awaits.
    //
    // The caller has pushed the body's call frame, set instructionPointer to
    // the body's start and pushed any args/captures, above `entry`. The VM is
    // back at `entry` when this returns: the body completed, threw or
    // suspended. The callers' frames stay on the call stack meanwhile.
    //
    // On normal completion, `outerPromise` takes the outcome of the body's
    // own Promise (MYT-647: adopted one level, see adoptBodyPromise).
    // On unhandled UserException, `outerPromise` is rejected with it.
    // On AWAIT (AwaitMode::SuspendInvocation), the body is put aside and a continuation on
    // the awaited promise resumes it, which re-enters this driver.
    void VirtualMachine::driveAsyncInvocation(std::shared_ptr<value::AsyncPromiseValue> outerPromise,
                                              const NestedEntry& entry)
    {
        const AwaitMode callerMode = awaitMode;
        awaitMode = AwaitMode::SuspendInvocation;
        const auto restoreOuter = [&]() {
            restoreNestedEntry(entry);
            awaitMode = callerMode;
        };

        try
        {
            runAsyncBody(entry.depth);
            if (suspendedByAwait)
            {
                suspendedByAwait = false;
                auto awaited = std::move(interopAwaitedPromise);
                interopAwaitedPromise = nullptr;
                auto body = putBodyAside(entry);
                restoreOuter();
                resumeWhenSettled(outerPromise, awaited, std::move(body));
                return;  // outerPromise settles when the continuation runs.
            }

            // Body completed (MYT-636: or ran off the end of the program).
            requireFramesUnwound(entry.depth);
            value::Value finalResult = std::monostate{};
            if (stackManager->size() > entry.stackSize)
            {
                finalResult = stackManager->pop();
            }
            restoreOuter();
            adoptBodyPromise(outerPromise, finalResult);  // MYT-647
        }
        catch (errors::UserException& e)
        {
            restoreOuter();
            outerPromise->rejectWithException(
                e.getExceptionValue(), e.getExceptionTypeName(), e.what());
        }
        catch (const std::exception& e)
        {
            restoreOuter();
            utils::rejectWithError(*outerPromise, environment, e);
        }
    }

    void VirtualMachine::runAsyncBody(size_t targetDepth)
    {
        auto& currentProgram = executionCtx->program;
        while (callStack.size() > targetDepth && instructionPointer < currentProgram->getInstructionCount())
        {
            try
            {
                // The promise the body awaited was rejected: raised at the
                // AWAIT, so that a `catch` around it finds it. The AWAIT
                // already advanced the instruction pointer.
                if (interopPendingRejection.has_value())
                {
                    const auto rejection = std::move(interopPendingRejection.value());
                    interopPendingRejection.reset();
                    --instructionPointer;
                    throwAwaitRejection(rejection, currentProgram, instructionPointer);
                }
                executeInstruction(currentProgram->getInstruction(instructionPointer));
            }
            catch (errors::UserException& e)
            {
                utils::FrameTrace(*this).describe(e);
                // The search stops at the body's own frames, as every interop
                // loop's does (MYT-643): the callers are not part of it.
                const auto handlerResult = exceptionHandler->handleUserException(
                    e, instructionPointer, currentFinallyOffset, targetDepth);
                // An async function the body called: its own promise is
                // rejected, the body goes on.
                if (!handlerResult.handled && callStack.size() > targetDepth + 1 && rejectAsyncFrame(e))
                {
                    continue;
                }
                if (!handlerResult.handled || callStack.size() <= targetDepth)
                {
                    throw;  // rejects the outer promise
                }
                instructionPointer = handlerResult.newInstructionPointer;
                if (handlerResult.jumpedToFinally)
                {
                    enterFinallyWithPending(e, handlerResult.newInstructionPointer);
                }
                continue;
            }
            catch (errors::ScriptException& e)
            {
                utils::FrameTrace(*this).describe(e);
                throw;  // rejects the outer promise
            }

            if (suspendedByAwait)
            {
                return;  // the AWAIT advanced the instruction pointer
            }
            instructionPointer++;
        }
    }

    std::shared_ptr<SuspendedBody> VirtualMachine::putBodyAside(const NestedEntry& entry)
    {
        auto body = std::make_shared<SuspendedBody>();
        body->stackBase = entry.stackSize;
        body->instructionPointer = instructionPointer;
        body->finallyOffset = currentFinallyOffset;
        if (pendingException && pendingFinallyDepth != SIZE_MAX && pendingFinallyDepth > entry.depth)
        {
            body->pendingException = std::move(pendingException);
            body->pendingFinallyOffset = pendingFinallyOffset;
            body->pendingFinallyDepth = pendingFinallyDepth - entry.depth;
            clearPendingException();
        }

        // Moved, not copied: the frames own their stack objects.
        const auto firstFrame = callStack.begin() + static_cast<std::ptrdiff_t>(entry.depth);
        body->frames = savedCallStacks.keep({std::make_move_iterator(firstFrame),
                                             std::make_move_iterator(callStack.end())});
        callStack.erase(firstFrame, callStack.end());

        auto& operands = stackManager->getStack();
        const auto firstOperand = operands.begin() + static_cast<std::ptrdiff_t>(entry.stackSize);
        body->operands.assign(firstOperand, operands.end());
        return body;
    }

    void VirtualMachine::resumeWhenSettled(const std::shared_ptr<value::AsyncPromiseValue>& outerPromise,
                                           const std::shared_ptr<value::AsyncPromiseValue>& awaited,
                                           std::shared_ptr<SuspendedBody> body)
    {
        std::weak_ptr<VirtualMachine> weakSelf = weak_from_this();
        awaited->then([weakSelf, outerPromise, body](value::Value resolved)
        {
            if (auto self = weakSelf.lock())
            {
                self->resumeBody(outerPromise, *body, &resolved);
            }
        });
        // Weak: the promise holds this callback, so a strong one would keep a
        // promise nobody settles, and the body with it, alive for good.
        std::weak_ptr<value::AsyncPromiseValue> weakAwaited = awaited;
        awaited->catch_([weakSelf, outerPromise, body, weakAwaited](std::string error)
        {
            const auto self = weakSelf.lock();
            const auto rejected = weakAwaited.lock();
            if (self && rejected)
            {
                self->interopPendingRejection = PendingAwaitRejection{
                    rejected->getExceptionValue(), rejected->getExceptionTypeName(), error};
                self->resumeBody(outerPromise, *body, nullptr);
            }
        });
    }

    void VirtualMachine::resumeBody(const std::shared_ptr<value::AsyncPromiseValue>& outerPromise,
                                    SuspendedBody& body, const value::Value* resolved)
    {
        if (body.frames->empty())
        {
            interopPendingRejection.reset();
            outerPromise->reject("The async call was abandoned: its program was unloaded while it waited");
            return;
        }

        // The body goes on above whatever runs now, which need not be as deep
        // as the code that started it: its frames move with its operands.
        const NestedEntry entry = captureNestedEntry();
        for (auto& frame : *body.frames)
        {
            frame.frameBase = frame.frameBase - body.stackBase + entry.stackSize;
            frame.localBase = frame.localBase - body.stackBase + entry.stackSize;
            callStack.push_back(std::move(frame));
        }
        body.frames->clear();  // on the call stack again; nothing is put aside
        for (auto& operand : body.operands)
        {
            stackManager->push(std::move(operand));
        }
        body.operands.clear();
        if (resolved)
        {
            stackManager->push(*resolved);
        }

        syncProgramToTopFrame();  // MYT-636: the body may be in a library's program
        instructionPointer = body.instructionPointer;
        currentFinallyOffset = body.finallyOffset;
        if (body.pendingException)
        {
            pendingException = std::move(body.pendingException);
            pendingFinallyOffset = body.pendingFinallyOffset;
            pendingFinallyDepth = entry.depth + body.pendingFinallyDepth;
        }
        driveAsyncInvocation(outerPromise, entry);
    }
}
