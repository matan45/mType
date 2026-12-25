#include "VirtualMachine.hpp"
#include <cstddef>
#include <exception>
#include <optional>
#include <utility>
#include "context/SharedStackFramePool.hpp"
#include "executors/ControlFlowExecutor.hpp"
#include "utils/ExceptionHandler.hpp"
#include "utils/FrameTrace.hpp"
#include "utils/LambdaProgram.hpp"
#include "../../errors/NullPointerException.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../errors/ScriptException.hpp"
#include "../../errors/UserException.hpp"
#include "../../value/AsyncPromiseValue.hpp"
#include "../../value/PromiseValue.hpp"

namespace vm::runtime
{
    value::Value VirtualMachine::invokeLambda(std::shared_ptr<BytecodeLambda> lambda,
                                               const std::vector<value::Value>& args)
    {
        std::vector<value::Value> owned = args;
        return invokeLambda(lambda, std::span<value::Value>(owned));
    }

    value::Value VirtualMachine::invokeLambda(std::shared_ptr<BytecodeLambda> lambda,
                                               std::span<value::Value> args)
    {
        const size_t argCount = args.size();
        // MYT-643: what to put back when the call ends (see NestedEntry).
        // MYT-636: that includes the caller's program; the lambda runs in
        // the program that created it.
        const NestedEntry entry = captureNestedEntry();

        // MYT-642: an exception leaves through `escaped`, rethrown after the
        // catch blocks (never inside one: see utils/NativeStack.hpp). An
        // optional, so a call that throws nothing constructs nothing.
        std::optional<std::exception_ptr> escaped;
        try
        {
            if (!program)
            {
                throw errors::RuntimeException(
                    "No program loaded - cannot invoke lambda in bytecode mode without compiled bytecode");
            }
            requireNativeStackForInterop();  // MYT-642

            if (!lambda)
            {
                throw errors::NullPointerException("Cannot invoke null lambda");
            }

            size_t paramCount = lambda->parameterCount;
            if (argCount != paramCount)
            {
                throw errors::RuntimeException("Lambda expects " + std::to_string(paramCount) +
                    " arguments but got " + std::to_string(argCount));
            }

            size_t frameBase = stackManager->size();

            for (size_t i = 0; i < argCount; ++i)
            {
                stackManager->push(std::move(args[i]));
            }

            const auto target = utils::resolveLambdaProgram(
                *lambda, loadedPrograms, entry.executionProgram,
                callStack.empty() ? 0 : callStack.back().programIndex, environment);

            auto* lambdaMetadata = target.program->getFunctionMeta(lambda->functionName);
            CallFrame frame;
            frame.startedNatively = lambdaMetadata && lambdaMetadata->isAsync;
            frame.returnAddress = interopReturnAddress(entry, frame.startedNatively);
            frame.frameBase = frameBase;
            frame.localBase = frameBase;
            // MYT-197: copy the lambda's 4-byte handle; fall back to an
            // interned display name only for lambdas that skipped handleLambda.
            if (lambda->functionName != bytecode::INVALID_FN_HANDLE) {
                frame.functionName = lambda->functionName;
            } else {
                std::string fallback = lambda->creatingClassName.empty()
                    ? "<lambda>"
                    : lambda->creatingClassName + "::<lambda>";
                frame.functionName = target.program->internFrameName(fallback);
            }
            frame.thisInstance = lambda->capturedThis;
            frame.definingClassName = lambda->creatingClassName;
            frame.originatingLambda = lambda;
            frame.programIndex = target.index;

            pushCallFrame(std::move(frame));
            stats.functionCalls++;
            if (executionCtx)
            {
                executionCtx->program = target.program;
            }

            auto newSharedFrame = makePooledFrame();
            newSharedFrame->parentFrame = lambda->capturedFrame;
            if (!callStack.empty())
            {
                callStack.back().sharedFrame = newSharedFrame;
            }

            for (size_t i = 0; i < argCount; ++i)
            {
                if (i < lambda->parameterNames.size() && !lambda->parameterNames[i].empty())
                {
                    newSharedFrame->setLocal(lambda->parameterNames[i], i, (*stackManager)[frameBase + i]);
                }
            }

            if (lambda->capturedFrame)
            {
                for (size_t i = 0; i < lambda->capturedSlots.size(); ++i)
                {
                    push(lambda->capturedValue(i));  // MYT-612: a by-value capture's snapshot
                }
            }

            if (lambdaMetadata)
            {
                size_t pushedSlots = argCount + lambda->capturedSlots.size();
                if (lambdaMetadata->localCount > pushedSlots)
                {
                    size_t additionalLocals = lambdaMetadata->localCount - pushedSlots;
                    for (size_t i = 0; i < additionalLocals; ++i)
                    {
                        push(std::monostate{});
                    }
                }
            }

            instructionPointer = lambda->instructionPointer;

            // MYT-113: Async lambda → drive via the continuation path so
            // nested awaits work and the caller gets a Promise representing
            // full body completion (used by TcpServer.onConnection callbacks).
            if (lambdaMetadata && lambdaMetadata->isAsync)
            {
                auto outerPromise = std::make_shared<value::AsyncPromiseValue>();
                driveAsyncInvocation(outerPromise, entry);
                return value::Value(
                    std::static_pointer_cast<value::PromiseValue>(outerPromise));
            }

            value::Value result = std::monostate{};
            if (controlFlowExecutor)
            {
                if (!runNestedLoop(entry.depth, /*countInstructions=*/false, escaped))
                {
                    std::rethrow_exception(std::move(*escaped));  // to the handlers below
                }
                requireFramesUnwound(entry.depth);  // MYT-636
                if (stackManager->size() > frameBase)
                    result = stackManager->pop();
                while (stackManager->size() > frameBase)
                    stackManager->pop();
            }
            else
            {
                result = interpretLoop();
            }

            restoreNestedEntry(entry);
            return result;
        }
        catch (errors::UserException& e)
        {
            // MYT-643: the handler stopped at the boundary, so the frames
            // below it (the caller's) are still on the stack: decorating
            // would replace the trace the throw recorded with theirs.
            if (entry.depth == 0) utils::FrameTrace::reportUncaught(e);
            escaped.emplace(std::current_exception());
        }
        catch (errors::ScriptException& e)
        {
            // MYT-46: decorate using LIVE callStack BEFORE state restore.
            utils::FrameTrace(*this).describe(e);
            escaped.emplace(std::current_exception());
        }
        catch (...)
        {
            escaped.emplace(std::current_exception());
        }
        restoreNestedEntry(entry);
        std::rethrow_exception(std::move(*escaped));
    }
}
