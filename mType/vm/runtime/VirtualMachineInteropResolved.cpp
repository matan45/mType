#include "VirtualMachine.hpp"
#include <cstddef>
#include <exception>
#include <memory>
#include <optional>
#include <utility>
#include "executors/ControlFlowExecutor.hpp"
#include "utils/InteropCallShell.hpp"
#include "utils/NativeObjectMethods.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../errors/NullPointerException.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../value/AsyncPromiseValue.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/ObjectInstancePool.hpp"
#include "../../value/PromiseValue.hpp"
#include "../../value/ValueObject.hpp"
#include "../../value/ValueShim.hpp"

// MYT-549: the frame runner every interop entry point shares (invokeMethod,
// invokeStaticMethod, createObject, invokeResolved, constructResolved).
namespace vm::runtime
{
    namespace
    {
        std::string targetName(const utils::ResolvedCallTarget& target)
        {
            return target.definingClassName + "::" + (target.methodName.empty() ? "<init>" : target.methodName);
        }

        void requireCurrent(const VirtualMachine& vm, const utils::ResolvedCallTarget& target)
        {
            if (!vm.isCurrent(target))
            {
                throw errors::RuntimeException("Stale call target '" + targetName(target) +
                    "': the VM's programs changed since it was resolved (resolve it again)");
            }
        }

        // MYT-659: a resolved frame's return address. A reflective call from
        // script code (a caller frame below, the frame run by the nested
        // loop, which stops on the call depth and puts the instruction
        // pointer back) returns to the caller's instruction, as executeFunction
        // does, so a stack trace shows the line of the call (Method.invoke has
        // no frame of its own any more). Anything else keeps the address past
        // the end of the main program: a host call made before the program
        // runs is driven by interpretLoop, which stops only at the end of the
        // code, and an async body may be resumed by the event loop after the
        // call returned, so its return must not land in the caller's code.
        size_t resolvedReturnAddress(size_t callerIp, size_t callerDepth, bool nestedLoop, bool isAsync,
                                     size_t pastEnd)
        {
            return nestedLoop && callerDepth > 0 && !isAsync ? callerIp : pastEnd;
        }

        // MYT-570: a store-backed HashMap / HashSet answers its intercepted
        // methods from the native store, as every CALL_METHOD path does.
        bool tryNativeStoreCall(const value::Value& receiver, const std::string& methodName,
                                std::span<const value::Value> args, environment::Environment* env, value::Value& out)
        {
            auto* instance = value::asObjectInstanceRaw(receiver);
            auto* storage = instance ? instance->getSpecializedCollection() : nullptr;
            return storage != nullptr && storage->invoke(methodName, args, env, out);
        }
    }

    size_t VirtualMachine::enterResolvedFrame(const utils::ResolvedCallTarget& target,
                                              const value::Value* receiver,
                                              std::span<const value::Value> args,
                                              size_t returnAddress)
    {
        currentFinallyOffset = SIZE_MAX;
        const size_t frameBase = stackManager->size();
        size_t pushed = args.size();
        if (receiver)
        {
            push(*receiver);
            ++pushed;
        }
        for (const auto& arg : args)
        {
            push(arg);
        }
        // The callee's other locals, as every other call path pushes them.
        for (size_t i = pushed; i < target.function->localCount; ++i)
        {
            push(std::monostate{});
        }

        CallFrame frame;
        // The nested loop ends when this frame returns, whatever the address
        // (it stops on the call depth, and restoreNestedEntry puts the
        // instruction pointer back), so the address only shows in stack
        // traces: see the callers.
        frame.returnAddress = returnAddress;
        frame.frameBase = frameBase;
        frame.localBase = frameBase;
        frame.functionName = target.frameName;
        if (receiver && value::isStackObject(*receiver))
        {
            frame.thisInstanceRaw = value::asObjectInstanceRaw(*receiver);  // MYT-208: borrowed
        }
        else if (receiver)
        {
            frame.thisInstance = value::asObject(*receiver);
        }
        frame.definingClassName = target.definingClassName;
        // The callee's program: a return into this frame, and the exception
        // handler, put execution back in it (a library's body used to run on
        // the caller's program).
        frame.programIndex = target.programIndex;
        pushCallFrame(std::move(frame));
        stats.functionCalls++;
        if (executionCtx)
        {
            executionCtx->program = target.program;
        }
        instructionPointer = target.function->startOffset;
        return frameBase;
    }

    value::Value VirtualMachine::runInteropFrame(const NestedEntry& entry, size_t frameBase, bool isAsync,
                                                 bool stopOnAwait, std::optional<std::exception_ptr>& escaped)
    {
        // MYT-113: an async body runs through nested awaits on continuations;
        // the caller gets a Promise of the whole body at once.
        if (isAsync)
        {
            auto outerPromise = std::make_shared<value::AsyncPromiseValue>();
            driveAsyncInvocation(outerPromise, entry.ip, callStackPrefix(entry.depth), entry.finallyOffset, frameBase);
            return value::Value(std::static_pointer_cast<value::PromiseValue>(outerPromise));
        }

        value::Value result = std::monostate{};
        if (controlFlowExecutor)
        {
            if (!runNestedLoop(entry.depth, stopOnAwait, /*countInstructions=*/false, escaped))
            {
                std::rethrow_exception(std::move(*escaped));  // to the interop call's handlers
            }
            requireFramesUnwound(entry.depth);  // MYT-636
            const bool suspended = stopOnAwait && suspendedByAwait;
            if (!suspended && stackManager->size() > frameBase)
            {
                result = stackManager->pop();
            }
            while (!suspended && stackManager->size() > frameBase)
            {
                stackManager->pop();
            }
        }
        else
        {
            result = interpretLoop();
        }

        // A synchronous method that awaited anyway (kept for backwards
        // compatibility): the event loop resumes it, so nothing is restored.
        if (stopOnAwait && suspendedByAwait)
        {
            suspendedByAwait = false;
            return result;
        }
        restoreNestedEntry(entry);
        return result;
    }

    value::Value VirtualMachine::runResolvedMethod(const NestedEntry& entry,
                                                   const utils::ResolvedCallTarget& target,
                                                   const value::Value* receiver,
                                                   std::span<const value::Value> args,
                                                   std::optional<std::exception_ptr>& escaped)
    {
        if (target.kind == utils::ResolvedCallTarget::Kind::NativeObjectMethod)
        {
            auto* instance = receiver ? value::asObjectInstanceRaw(*receiver) : nullptr;
            value::Value result;
            if (!instance || !utils::NativeObjectMethods::tryInvoke(*receiver, *instance, target.methodName, args,
                                                                    environment, this, program, result))
            {
                throw errors::RuntimeException("Method '" + targetName(target) + "' has no bytecode. "
                                               "Bytecode compilation is required for VM execution.");
            }
            return result;
        }
        if (!target.function || !target.program)
        {
            throw errors::RuntimeException("Invalid call target '" + targetName(target) + "'");
        }
        const size_t returnAddress = resolvedReturnAddress(entry.ip, entry.depth, controlFlowExecutor != nullptr,
                                                           target.isAsync, program->getInstructionCount());
        const size_t frameBase = enterResolvedFrame(target, receiver, args, returnAddress);
        return runInteropFrame(entry, frameBase, target.isAsync, /*stopOnAwait=*/true, escaped);
    }

    void VirtualMachine::runResolvedConstructor(const NestedEntry& entry,
                                                const utils::ResolvedCallTarget& target,
                                                const value::Value& instance,
                                                std::span<const value::Value> args,
                                                std::optional<std::exception_ptr>& escaped)
    {
        if (!target.function || !target.program)
        {
            throw errors::RuntimeException("Invalid call target '" + targetName(target) + "'");
        }
        const size_t returnAddress = resolvedReturnAddress(entry.ip, entry.depth, controlFlowExecutor != nullptr,
                                                           /*isAsync=*/false, program->getInstructionCount());
        const size_t frameBase = enterResolvedFrame(target, &instance, args, returnAddress);
        runInteropFrame(entry, frameBase, /*isAsync=*/false, /*stopOnAwait=*/false, escaped);
    }

    value::Value VirtualMachine::invokeResolved(const utils::ResolvedCallTarget& target,
                                                const value::Value& receiver,
                                                std::span<const value::Value> args)
    {
        return utils::runInteropCall(*this, [&](const NestedEntry& entry, std::optional<std::exception_ptr>& escaped)
        {
            if (!program)
            {
                throw errors::RuntimeException(
                    "No program loaded - cannot invoke method in bytecode mode without compiled bytecode");
            }
            requireNativeStackForInterop();  // MYT-642
            requireCurrent(*this, target);
            if (target.isStatic)
            {
                return runResolvedMethod(entry, target, nullptr, args, escaped);
            }
            value::Value self = receiver;
            if (value::isValueObject(receiver))
            {
                // A value-class receiver runs on a copy, as callMethodFromJit
                // does: `this.x = ...` in the body changes the copy only.
                auto valueObject = value::asValueObject(receiver);
                auto classDef = valueObject ? valueObject->getClassDefinition() : nullptr;
                if (!classDef)
                {
                    throw errors::RuntimeException("Value object has no class definition");
                }
                auto copy = value::ObjectInstancePool::getInstance().acquire(classDef);
                copy->loadFromValueObject(*valueObject);
                self = value::Value(copy);
            }
            if (!value::isAnyObject(self) || value::asObjectInstanceRaw(self) == nullptr)
            {
                throw errors::NullPointerException("Cannot call method '" + target.methodName + "' on null object");
            }
            if (target.isAsync && value::isStackObject(self))
            {
                // The async driver keeps the frame (and its borrowed `this`)
                // past the call; the frame owning a stack object may be gone.
                throw errors::RuntimeException("Cannot invoke async method '" + targetName(target) +
                                               "' on a stack-allocated receiver");
            }
            value::Value storeResult;
            if (tryNativeStoreCall(self, target.methodName, args, environment.get(), storeResult))
            {
                return storeResult;
            }
            return runResolvedMethod(entry, target, &self, args, escaped);
        });
    }

    value::Value VirtualMachine::constructResolved(const utils::ResolvedCallTarget& target,
                                                   std::shared_ptr<runtimeTypes::klass::ObjectInstance> instance,
                                                   std::span<const value::Value> args)
    {
        return utils::runInteropCall(*this, [&](const NestedEntry& entry, std::optional<std::exception_ptr>& escaped)
        {
            if (!program)
            {
                throw errors::RuntimeException(
                    "No program loaded - cannot create object in bytecode mode without compiled bytecode");
            }
            requireNativeStackForInterop();  // MYT-642
            requireCurrent(*this, target);
            if (!instance)
            {
                throw errors::NullPointerException("Cannot run constructor '" + targetName(target) + "' on null object");
            }
            const value::Value receiver(instance);
            runResolvedConstructor(entry, target, receiver, args, escaped);
            return receiver;
        });
    }
}
