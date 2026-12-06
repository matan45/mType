#include "VirtualMachine.hpp"
#include <cstddef>
#include "context/SharedStackFramePool.hpp"
#include "executors/ControlFlowExecutor.hpp"
#include "utils/ExceptionHandler.hpp"
#include "utils/InteropExceptionDecorator.hpp"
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
        return invokeLambda(lambda, args.data(), args.size());
    }

    value::Value VirtualMachine::invokeLambda(std::shared_ptr<BytecodeLambda> lambda,
                                               const value::Value* args,
                                               size_t argCount)
    {
        // Save current state up front so the typed catch can decorate the
        // exception against the LIVE callStack before we restore.
        size_t savedIP = instructionPointer;
        std::vector<CallFrame> savedCallStack = callStack;
        size_t savedCurrentFinallyOffset = currentFinallyOffset;
        // MYT-636: the lambda runs in the program that created it; the
        // caller's program is put back on every exit.
        const bytecode::BytecodeProgram* savedExecutionProgram =
            executionCtx ? executionCtx->program : program;
        auto restoreExecutionProgram = [&]() {
            if (executionCtx)
            {
                executionCtx->program = savedExecutionProgram;
            }
        };

        try
        {
            if (!program)
            {
                throw errors::RuntimeException(
                    "No program loaded - cannot invoke lambda in bytecode mode without compiled bytecode");
            }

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

            currentFinallyOffset = SIZE_MAX;
            size_t frameBase = stackManager->size();

            for (size_t i = 0; i < argCount; ++i)
            {
                push(args[i]);
            }

            const auto target = utils::resolveLambdaProgram(
                *lambda, loadedPrograms, savedExecutionProgram,
                callStack.empty() ? 0 : callStack.back().programIndex);

            CallFrame frame;
            frame.returnAddress = program->getInstructionCount();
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
                    newSharedFrame->setLocal(lambda->parameterNames[i], i, args[i]);
                }
            }

            if (lambda->capturedFrame)
            {
                for (size_t i = 0; i < lambda->capturedSlots.size(); ++i)
                {
                    push(lambda->capturedValue(i));  // MYT-612: a by-value capture's snapshot
                }
            }

            auto* lambdaMetadata = target.program->getFunctionMeta(lambda->functionName);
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
                driveAsyncInvocation(outerPromise, savedIP, savedCallStack,
                                     savedCurrentFinallyOffset, frameBase);
                return value::Value(
                    std::static_pointer_cast<value::PromiseValue>(outerPromise));
            }

            value::Value result = std::monostate{};
            if (controlFlowExecutor)
            {
                // executionCtx->program so cross-library calls fetch the correct bytecode.
                auto& lambdaCurrentProgram = executionCtx->program;
                size_t targetDepth = savedCallStack.size();
                // VK-1378: debug hook in the interop loop so breakpoints inside
                // engine-invoked lambda callbacks pause too.
                bool debugActive = isDebugActive();
                while (callStack.size() > targetDepth)
                {
                    if (instructionPointer >= lambdaCurrentProgram->getInstructionCount())
                        break;
                    const auto& instr = lambdaCurrentProgram->getInstruction(instructionPointer);
                    if (debugActive)
                    {
                        debugPauseIfNeeded();
                    }
                    try
                    {
                        executeInstruction(instr);
                    }
                    catch (errors::UserException& e)
                    {
                        auto handlerResult = exceptionHandler->handleUserException(
                            e, instructionPointer, currentFinallyOffset);
                        if (!handlerResult.handled)
                        {
                            throw;
                        }
                        // MYT-111: handler found the catch in a caller frame
                        // above our reflective boundary. Roll back its mutations
                        // so the outer VM loop's own handler runs fresh.
                        if (callStack.size() < targetDepth)
                        {
                            callStack = savedCallStack;
                            while (stackManager->size() > frameBase)
                            {
                                stackManager->pop();
                            }
                            instructionPointer = savedIP;
                            currentFinallyOffset = savedCurrentFinallyOffset;
                            restoreExecutionProgram();
                            throw;
                        }
                        instructionPointer = handlerResult.newInstructionPointer;
                        if (handlerResult.jumpedToFinally)
                        {
                            enterFinallyWithPending(e, handlerResult.newInstructionPointer);
                        }
                        continue;
                    }
                    instructionPointer++;
                }
                requireFramesUnwound(targetDepth);  // MYT-636
                if (stackManager->size() > frameBase)
                    result = stackManager->pop();
                while (stackManager->size() > frameBase)
                    stackManager->pop();
            }
            else
            {
                result = interpretLoop();
            }

            instructionPointer = savedIP;
            callStack = savedCallStack;
            currentFinallyOffset = savedCurrentFinallyOffset;
            restoreExecutionProgram();

            return result;
        }
        catch (errors::ScriptException& e)
        {
            // MYT-46: decorate using LIVE callStack BEFORE state restore.
            utils::decorateFromCallStack(e, callStack, program);
            instructionPointer = savedIP;
            callStack = savedCallStack;
            currentFinallyOffset = savedCurrentFinallyOffset;
            restoreExecutionProgram();
            throw;
        }
        catch (...)
        {
            instructionPointer = savedIP;
            callStack = savedCallStack;
            currentFinallyOffset = savedCurrentFinallyOffset;
            restoreExecutionProgram();
            throw;
        }
    }
}
