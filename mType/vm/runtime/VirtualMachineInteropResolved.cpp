#include "VirtualMachine.hpp"
#include <algorithm>
#include <cstddef>
#include <exception>
#include <memory>
#include <optional>
#include <span>
#include <type_traits>
#include <utility>
#include "executors/ControlFlowExecutor.hpp"
#include "utils/EqualsOverload.hpp"
#include "utils/InteropCallShell.hpp"
#include "utils/NativeObjectMethods.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../errors/NullPointerException.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../value/PromiseValue.hpp"
#include "../../value/NativeStoreCall.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/ObjectInstancePool.hpp"
#include "../../value/SmallArgsBuffer.hpp"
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

        // MYT-570: a store-backed HashMap / HashSet answers its intercepted
        // methods from the native store, as every CALL_METHOD path does.
        bool tryNativeStoreCall(const value::Value& receiver, const std::string& methodName,
                                std::span<const value::Value> args, environment::Environment* env, value::Value& out)
        {
            auto* instance = value::asObjectInstanceRaw(receiver);
            return instance && value::NativeStoreCall::tryInvoke(*instance, methodName, args, env, out);
        }

        // The locals of a new frame: the receiver, the arguments (moved when
        // their type is not const) and the callee's other ones.
        template <typename Argument>
        void pushLocals(StackManager& stack, const value::Value* receiver, std::span<Argument> args, size_t localCount)
        {
            const size_t frameBase = stack.size();
            if (receiver) stack.push(*receiver);
            for (auto& arg : args)
            {
                if constexpr (std::is_const_v<Argument>) stack.push(arg);
                else stack.push(std::move(arg));
            }
            while (stack.size() < frameBase + localCount) stack.push(std::monostate{});
        }
    }

    template <typename Argument>
    size_t VirtualMachine::enterResolvedFrame(const utils::ResolvedCallTarget& target,
                                              const value::Value* receiver,
                                              std::span<Argument> args)
    {
        const size_t frameBase = stackManager->size();
        pushLocals(*stackManager, receiver, args, target.function->localCount);

        CallFrame frame;
        // The nested loop ends when this frame returns, whatever the address
        // (it stops on the call depth, and restoreNestedEntry puts the
        // instruction pointer back): it is the caller's instruction, for a
        // stack trace (MYT-659).
        frame.returnAddress = instructionPointer;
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

    value::Value VirtualMachine::runInteropFrame(const NestedEntry& entry, size_t frameBase,
                                                 std::optional<std::exception_ptr>& escaped)
    {
        if (!runNestedLoop(entry.depth, /*countInstructions=*/false, escaped))
        {
            std::rethrow_exception(std::move(*escaped));  // to the interop call's handlers
        }
        requireFramesUnwound(entry.depth);  // MYT-636
        value::Value result = std::monostate{};
        if (stackManager->size() > frameBase)
        {
            result = stackManager->pop();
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
        auto* instance = receiver ? value::asObjectInstanceRaw(*receiver) : nullptr;
        const bool runsObjectEquals = target.equalsOverload && instance &&
            utils::EqualsOverload::rejects(target.methodName, {target.equalsOverload, target.definingClassName, {}},
                                           *instance, args, environment);
        if (target.kind == utils::ResolvedCallTarget::Kind::NativeObjectMethod || runsObjectEquals)
        {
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
        ensureExecutors();
        const size_t frameBase = enterResolvedFrame(target, receiver, args);
        return runInteropFrame(entry, frameBase, escaped);
    }

    void VirtualMachine::runResolvedConstructor(const NestedEntry& entry,
                                                const utils::ResolvedCallTarget& target,
                                                const value::Value& instance,
                                                std::span<value::Value> args,
                                                std::optional<std::exception_ptr>& escaped)
    {
        if (!target.function || !target.program)
        {
            throw errors::RuntimeException("Invalid call target '" + targetName(target) + "'");
        }
        ensureExecutors();
        const size_t frameBase = enterResolvedFrame(target, &instance, args);
        runInteropFrame(entry, frameBase, escaped);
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
            value::SmallArgsBuffer owned(args.size());
            std::copy(args.begin(), args.end(), owned.begin());
            runResolvedConstructor(entry, target, receiver, owned.span(), escaped);
            return receiver;
        });
    }

    // For the static initializers (VirtualMachineStaticInit.cpp).
    template size_t VirtualMachine::enterResolvedFrame<const value::Value>(
        const utils::ResolvedCallTarget&, const value::Value*, std::span<const value::Value>);
}
