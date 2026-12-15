#include "VirtualMachine.hpp"
#include "utils/TypeArgResolution.hpp"
#include <cstddef>
#include <cstdint>
#include <exception>
#include <optional>
#include <utility>
#include <string>
#include <unordered_map>
#include <vector>
#include "utils/InteropCallShell.hpp"
#include "utils/NativeStoreAttacher.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../errors/ClassNotFoundException.hpp"
#include "../../errors/ConstructorNotFoundException.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/ObjectInstancePool.hpp"
#include "../../value/ValueShim.hpp"  // MYT-208: makeStackObjectValue

namespace vm::runtime
{
    namespace
    {
        std::vector<std::string> parseTypeArguments(const std::string& typeArgsStr)
        {
            std::vector<std::string> typeArgs;
            std::string current;
            int depth = 0;

            for (char c : typeArgsStr)
            {
                if (c == '<')
                {
                    depth++;
                    current += c;
                }
                else if (c == '>')
                {
                    depth--;
                    current += c;
                }
                else if (c == ',' && depth == 0)
                {
                    size_t start = current.find_first_not_of(" \t");
                    size_t end = current.find_last_not_of(" \t");
                    if (start != std::string::npos && end != std::string::npos)
                    {
                        typeArgs.push_back(current.substr(start, end - start + 1));
                    }
                    current.clear();
                }
                else
                {
                    current += c;
                }
            }

            size_t start = current.find_first_not_of(" \t");
            size_t end = current.find_last_not_of(" \t");
            if (start != std::string::npos && end != std::string::npos)
            {
                typeArgs.push_back(current.substr(start, end - start + 1));
            }

            return typeArgs;
        }

        std::string parseGenericTypeName(
            const std::string& fullClassName,
            const std::shared_ptr<environment::Environment>& environment,
            std::unordered_map<std::string, std::string>& genericTypeBindings)
        {
            size_t genericStart = fullClassName.find('<');
            if (genericStart == std::string::npos)
            {
                return fullClassName;
            }

            std::string baseClassName = fullClassName.substr(0, genericStart);
            size_t genericEnd = fullClassName.rfind('>');
            if (genericEnd == std::string::npos || genericEnd <= genericStart)
            {
                return baseClassName;
            }

            auto classDef = environment ? environment->findClass(baseClassName) : nullptr;
            if (!classDef)
            {
                return baseClassName;
            }

            std::string typeArgsStr = fullClassName.substr(
                genericStart + 1, genericEnd - genericStart - 1);
            std::vector<std::string> typeArgs = parseTypeArguments(typeArgsStr);
            const auto& genericParams = classDef->getGenericParameters();
            for (size_t i = 0; i < genericParams.size() && i < typeArgs.size(); ++i)
            {
                genericTypeBindings[genericParams[i].name] = typeArgs[i];
            }

            return baseClassName;
        }
    }

    value::Value VirtualMachine::createObject(const std::string& className, std::span<const value::Value> args)
    {
        // MYT-643: what to put back when the constructor ends (see
        // NestedEntry). This used to copy the whole call stack, also for
        // the trivial constructors below that push no frame: the JIT's
        // NEW_OBJECT reaches here for every allocation it does not inline.
        return utils::runInteropCall(*this, [&](const NestedEntry& entry, std::optional<std::exception_ptr>& escaped)
        {
            if (!program)
            {
                throw errors::RuntimeException(
                    "No program loaded - cannot create object in bytecode mode without compiled bytecode");
            }

            std::unordered_map<std::string, std::string> genericTypeBindings;
            std::string baseClassName = parseGenericTypeName(
                className, environment, genericTypeBindings);
            utils::resolveCreationTypeArgs(genericTypeBindings, callStack);  // MYT-612

            auto classDef = environment->findClass(baseClassName);
            if (!classDef)
            {
                throw errors::ClassNotFoundException(className);
            }

            auto instance = genericTypeBindings.empty()
                ? value::ObjectInstancePool::getInstance().acquire(classDef)
                : value::ObjectInstancePool::getInstance().acquire(classDef, genericTypeBindings);

            // MYT-570: every JIT NEW_OBJECT / NEW_STACK of a HashMap or HashSet
            // (non-trivial constructors, so never the JIT construction cache)
            // and ScriptAPI::createObject land here. Attach the native store the
            // interpreter's NEW_OBJECT attaches, before the constructor runs.
            utils::NativeStoreAttacher::attachIfEligible(
                instance.get(), baseClassName, genericTypeBindings, args, environment->getClassRegistry());

            auto constructor = classDef->findConstructorByTypes(args);
            if (!constructor)
            {
                // Default ctor: no params + no explicit constructor declared.
                bool hasAnyConstructor = !classDef->getConstructors().empty();
                if (args.empty() && !hasAnyConstructor)
                {
                    return value::Value(instance);
                }
                // MYT-46: typed throw → MT-E1009 NameConstructorNotFound.
                throw errors::ConstructorNotFoundException(className, args.size());
            }

            // Phase 3 (allocation perf): trivial ctor — `this.F_k = param_k`
            // only, no super-initialiser, all fields own-class. Copy args
            // directly into instance fields and skip the CallFrame + bytecode
            // interpret loop entirely. Compiler flags this at class-compile
            // time in ClassCompiler::markTrivialConstructors.
            //
            // Phase 4: use pre-resolved field indices + setFieldByIndex to
            // bypass string-hashed fieldValues::insert on every write.
            if (constructor->isTrivialConstructor())
            {
                const auto& indexed = constructor->getTrivialFieldIndexAssignments();
                instance->ensureFieldVector();
                for (const auto& [fieldIdx, paramIdx] : indexed)
                {
                    if (paramIdx < args.size())
                    {
                        instance->setFieldByIndex(fieldIdx, args[paramIdx]);
                    }
                }
                return value::Value(instance);
            }

            // MYT-642: from here the constructor body runs in a nested loop
            // (the paths above return without one and stay check-free).
            requireNativeStackForInterop();

            // Phase 2b (allocation perf) / MYT-549: the body is resolved once
            // per program set and cached on the ConstructorDefinition — hot
            // for jit_new_object → createObject. It is looked up in every
            // loaded program (a library class's non-trivial constructor used
            // to say "has no bytecode").
            const auto target = resolveConstructorTarget(*constructor, baseClassName);
            value::Value receiver(std::move(instance));  // moved: no refcount round trip
            runResolvedConstructor(entry, target, receiver, args, escaped);
            return receiver;
        });
    }

    value::Value VirtualMachine::createStackObject(const std::string& className,
                                                   std::span<const value::Value> args)
    {
        // MYT-208: trivial-ctor fast path is what JIT-emitted NEW_STACK
        // primarily targets (Point(int, int) etc.). Non-trivial ctors fall
        // back to heap to keep the v1 small — running an interpreter ctor
        // body with raw `this` requires the same frame-setup machinery as
        // ObjectInstanceHelper::handleNewStack, which the interpreter side
        // already does. JIT-compiled hot loops with non-trivial ctors are
        // rare (analysis usually rejects promotion when the ctor body has
        // any non-`this.F = p` statement).
        if (!program)
        {
            throw errors::RuntimeException(
                "No program loaded - cannot create stack object");
        }

        // MYT-208: per-frame stackObjects cap — see ObjectInstanceHelper::
        // handleNewStack for rationale. JIT-emitted NEW_STACK in a top-level
        // hot loop hits this fallback after 32 promoted allocations and reverts
        // to createObject (heap + SlotDeleter recycling) for the rest of the
        // loop, matching pre-MYT-208 throughput on workloads where the owning
        // frame can never release its stackObjects mid-loop.
        // Cap check runs BEFORE findClass so the fallback path does only one
        // hashmap lookup total.
        if (callStack.empty() ||
            callStack.back().stackObjectsCount >= CallFrame::kStackObjectsCap)
        {
            return createObject(className, args);
        }

        std::unordered_map<std::string, std::string> genericTypeBindings;
        std::string baseClassName = parseGenericTypeName(
            className, environment, genericTypeBindings);
        utils::resolveCreationTypeArgs(genericTypeBindings, callStack);  // MYT-612

        auto classDef = environment->findClass(baseClassName);
        if (!classDef)
        {
            throw errors::ClassNotFoundException(className);
        }

        auto constructor = classDef->findConstructorByTypes(args);
        if (constructor && constructor->isTrivialConstructor())
        {
            auto* raw = value::ObjectInstancePool::getInstance()
                            .acquireRaw(classDef, genericTypeBindings);
            const auto& indexed = constructor->getTrivialFieldIndexAssignments();
            raw->ensureFieldVector();
            for (const auto& [fieldIdx, paramIdx] : indexed)
            {
                if (paramIdx < args.size())
                {
                    raw->setFieldByIndex(fieldIdx, args[paramIdx]);
                }
            }
            // Lifetime owned by the calling frame's stackObjects array.
            // releaseRaw on frame teardown via CallFrame::releaseStackObjects.
            // tryPushStackObject only fails when the inline array is full,
            // which the cap check above already excluded — defensive guard
            // for the impossible case keeps lifetime accounting tight.
            if (!callStack.back().tryPushStackObject(raw))
            {
                value::ObjectInstancePool::getInstance().releaseRaw(raw);
                return createObject(className, args);
            }
            return value::makeStackObjectValue(raw);
        }

        // Default-ctor (no params, no explicit ctor): instance with no
        // initialisation — promote to STACK_OBJECT for the same workload class.
        if (!constructor && args.empty() && classDef->getConstructors().empty())
        {
            auto* raw = value::ObjectInstancePool::getInstance()
                            .acquireRaw(classDef, genericTypeBindings);
            if (!callStack.back().tryPushStackObject(raw))
            {
                value::ObjectInstancePool::getInstance().releaseRaw(raw);
                return createObject(className, args);
            }
            return value::makeStackObjectValue(raw);
        }

        // Non-trivial ctor — heap fallback. Correct, but doesn't realise the
        // STACK_OBJECT perf win for this allocation.
        return createObject(className, args);
    }
}
