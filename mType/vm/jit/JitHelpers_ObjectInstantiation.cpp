#include "JitHelpers.hpp"
#include "JitCallArguments.hpp"
#include <optional>
#include "../runtime/utils/TypeArgResolution.hpp"
#include "../../value/ValueShim.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/ObjectInstancePool.hpp"
#include "../../value/ValueObject.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../runtime/utils/TypeArgResolution.hpp"
#include "../runtime/utils/BoxingUtils.hpp"
#include "../runtime/VirtualMachine.hpp"
#include "../runtime/RuntimeFlags.hpp"
#include "../bytecode/BytecodeProgram.hpp"
#include "../bytecode/OpCode.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../constants/StdlibContract.hpp"
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace vm::jit
{
    namespace
    {
        uint64_t makeObjectConstructionCacheKey(uint32_t classIndex, size_t argCount)
        {
            return (static_cast<uint64_t>(classIndex) << 32) |
                   static_cast<uint64_t>(static_cast<uint32_t>(argCount));
        }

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
            environment::Environment* environment,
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

        size_t countConstructorsWithArity(
            const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
            size_t argCount)
        {
            if (!classDef) return 0;
            size_t matches = 0;
            for (const auto& ctor : classDef->getConstructors())
            {
                if (ctor && ctor->getParameterCount() == argCount)
                    ++matches;
            }
            return matches;
        }

        void resolveObjectConstructionCacheEntry(
            vm::bytecode::BytecodeProgram::ObjectConstructionResolution& entry,
            JitContext* ctx,
            uint32_t classIndex,
            size_t argCount)
        {
            entry.argCount = argCount;
            entry.resolved = true;
            entry.classDef.reset();
            entry.genericTypeBindings.clear();
            entry.trivialFieldIndexAssignments.clear();

            if (!ctx || !ctx->program || !ctx->environment)
                return;

            const std::string& className =
                ctx->program->getConstantPool().getString(classIndex);
            std::unordered_map<std::string, std::string> genericTypeBindings;
            std::string baseClassName =
                parseGenericTypeName(className, ctx->environment, genericTypeBindings);

            // MYT-570: a HashMap / HashSet must be created through
            // VirtualMachine::createObjectFromJit, which attaches the native store.
            // Their constructors are not trivial today; this keeps a future
            // trivial one from silently skipping the store.
            if (baseClassName == ::constants::stdlib::hashMap::NAME ||
                baseClassName == ::constants::stdlib::hashSet::NAME)
                return;

            auto classDef = ctx->environment->findClass(baseClassName);
            if (!classDef)
                return;

            auto constructor = classDef->findConstructorByTypes(
                std::span<const value::Value>(ctx->callArgs, argCount));
            if (!constructor)
            {
                if (argCount == 0 && classDef->getConstructors().empty())
                {
                    entry.classDef = std::move(classDef);
                    entry.genericTypeBindings = std::move(genericTypeBindings);
                }
                return;
            }

            // Constructor overload selection depends on runtime argument
            // types. Only cache the direct path when this arity is
            // unambiguous; otherwise the existing createObjectFromJit path keeps
            // overload behavior exact.
            if (countConstructorsWithArity(classDef, argCount) != 1)
                return;

            if (!constructor->isTrivialConstructor())
                return;

            entry.classDef = std::move(classDef);
            entry.genericTypeBindings = std::move(genericTypeBindings);
            entry.trivialFieldIndexAssignments =
                constructor->getTrivialFieldIndexAssignments();
        }

        // The object of a trivial constructor, or of a class without one, or
        // null: the constructor has to run.
        std::shared_ptr<runtimeTypes::klass::ObjectInstance> createFromCachedConstruction(
            JitContext* ctx, uint32_t classIndex, size_t argCount)
        {
            if (!ctx->program || argCount > UINT32_MAX)
                return nullptr;

            const uint64_t key = makeObjectConstructionCacheKey(classIndex, argCount);
            auto& entry = ctx->program->objectConstructionCache[key];
            if (!entry.resolved)
            {
                resolveObjectConstructionCacheEntry(entry, ctx, classIndex, argCount);
            }

            if (!entry.classDef || entry.argCount != argCount)
                return nullptr;

            // MYT-612: the cache keeps the spelled type arguments; a type
            // parameter among them takes this creation's frame binding.
            auto acquire = [&]() {
                if (entry.genericTypeBindings.empty())
                    return value::ObjectInstancePool::getInstance().acquire(entry.classDef);
                std::optional<vm::runtime::utils::CreationTypeArgs> resolved;
                if (ctx->vm)
                    resolved = vm::runtime::utils::resolvedCreationTypeArgs(entry.genericTypeBindings,
                                                                            ctx->vm->getCallStack());
                return value::ObjectInstancePool::getInstance().acquire(
                    entry.classDef, resolved ? *resolved : entry.genericTypeBindings);
            };

            auto instance = acquire();
            instance->initializeFields();
            instance->registerWithGC();
            for (const auto& [fieldIdx, paramIdx] : entry.trivialFieldIndexAssignments)
            {
                if (paramIdx < argCount)
                {
                    instance->setFieldByIndex(fieldIdx, ctx->callArgs[paramIdx]);
                }
            }
            return instance;
        }
    }

    namespace
    {
        value::Value newObject(JitContext* ctx, uint32_t classIndex, std::span<value::Value> args)
        {
            if (auto instance = createFromCachedConstruction(ctx, classIndex, args.size()))
                return value::Value(std::move(instance));
            return ctx->vm->createObjectFromJit(ctx->program->getConstantPool().getString(classIndex), args);
        }

        value::Value newValueObject(JitContext* ctx, uint32_t classIndex, std::span<value::Value> args)
        {
            value::Value created;
            if (!vm::runtime::utils::tryCreatePrimitiveValueObjectCached(
                    ctx->program, classIndex, args, ctx->environment, created))
            {
                created = ctx->vm->createObjectFromJit(ctx->program->getConstantPool().getString(classIndex), args);
                jit_object_to_value(&created);
            }
            return created;
        }

        // Calls VirtualMachine::createStackObject which hits the trivial-ctor
        // fast path with acquireRaw + push to current frame's stackObjects +
        // STACK_OBJECT emit. Non-trivial ctors fall back to OBJECT (heap)
        // inside createStackObject.
        value::Value newOnStack(JitContext* ctx, uint32_t classIndex, std::span<value::Value> args)
        {
            return ctx->vm->createStackObject(ctx->program->getConstantPool().getString(classIndex), args);
        }

        value::Value newWithConstructor(JitContext* ctx, uint32_t classIndex, std::span<value::Value> args,
                                        uint32_t signatureIndex, bytecode::OpCode opcode)
        {
            const auto& constants = ctx->program->getConstantPool();
            const std::string& className = constants.getString(classIndex);
            const std::string& signature = constants.getString(signatureIndex);
            if (opcode == bytecode::OpCode::NEW_STACK) return ctx->vm->createStackObject(className, args, &signature);
            auto created = ctx->vm->createObjectFromJit(className, args, &signature);
            if (opcode == bytecode::OpCode::NEW_VALUE_OBJECT) jit_object_to_value(&created);
            return created;
        }

        // Runs `Create` on the arguments of the call; the object replaces them.
        // Every `new` of compiled code comes through here: with the function as
        // a template argument the helpers below are only a jump to it, and the
        // object is moved once, from the result into its slot.
        template <auto Create, typename... Options>
        void createInto(value::Value* dest, JitContext* ctx, uint32_t classIndex, size_t argCount, Options... options)
        {
            JitCallArguments arguments(ctx, argCount);
            if (ctx->pendingException) return;
            try
            {
                if (!ctx->vm) throw errors::RuntimeException("JIT: cannot create an object without a VM");
                arguments.replaceWith(
                    dest, Create(ctx, classIndex, std::span<value::Value>(ctx->callArgs, argCount), options...));
            }
            catch (...)
            {
                keepPendingException(ctx);
            }
        }
    }

    void jit_new_object(value::Value* dest, JitContext* ctx, uint32_t classIndex, size_t argCount)
    {
        createInto<newObject>(dest, ctx, classIndex, argCount);
    }

    void jit_new_value_object(value::Value* dest, JitContext* ctx, uint32_t classIndex, size_t argCount)
    {
        createInto<newValueObject>(dest, ctx, classIndex, argCount);
    }

    void jit_new_stack(value::Value* dest, JitContext* ctx, uint32_t classIndex, size_t argCount)
    {
        createInto<newOnStack>(dest, ctx, classIndex, argCount);
    }

    void jit_new_with_constructor(value::Value* dest, JitContext* ctx, uint32_t classIndex, size_t argCount,
                                  uint32_t signatureIndex, uint32_t opcode)
    {
        createInto<newWithConstructor>(dest, ctx, classIndex, argCount, signatureIndex,
                                       static_cast<bytecode::OpCode>(opcode));
    }

    // Per-scope NEW_STACK release helpers. Hot path: JIT calls these once per
    // block entry / exit when the block contains a NEW_STACK. ENTER stashes
    // the current count; LEAVE returns pool slots accumulated since the
    // matching ENTER. Cheaper than letting CallFrame::kStackObjectsCap saturate
    // and falling back to heap allocation.
    void jit_stack_scope_enter(JitContext* ctx)
    {
        if (vm::runtime::RuntimeFlags::disableStackScopeRelease || !ctx->vm) return;
        auto& callStack = ctx->vm->getCallStackMutable();
        if (!callStack.empty()) callStack.back().enterStackObjectScope();
    }

    void jit_stack_scope_leave(JitContext* ctx)
    {
        if (vm::runtime::RuntimeFlags::disableStackScopeRelease || !ctx->vm) return;
        auto& callStack = ctx->vm->getCallStackMutable();
        if (!callStack.empty()) callStack.back().leaveStackObjectScope();
    }

    void jit_value_to_object(value::Value* val)
    {
        if (!value::isValueObject(*val))
        {
            return;
        }
        const auto valueObj = value::asValueObject(*val);
        if (!valueObj || !valueObj->getClassDefinition())
        {
            return;
        }
        auto instance = value::ObjectInstancePool::getInstance().acquire(valueObj->getClassDefinition());
        instance->loadFromValueObject(*valueObj);
        *val = value::Value(instance);
    }

    void jit_object_to_value(value::Value* val)
    {
        if (!value::isObject(*val))
        {
            return;
        }

        *val = value::asObject(*val)->toValueObject();
    }

    // Speculative-inline value-class temp materialisation. Mirrors
    // VirtualMachine::callMethodFromJitDirect(const Value&,...).
    void jit_materialise_value_receiver_into_local(value::Value* destLocal,
                                                    const value::Value* sourceReceiver)
    {
        if (!value::isValueObject(*sourceReceiver))
        {
            *destLocal = *sourceReceiver;
            return;
        }

        const auto& valueObj = value::asValueObject(*sourceReceiver);
        if (!valueObj || !valueObj->getClassDefinition())
        {
            // Defensive — receiver claims VALUE_OBJECT but bridge is null.
            // Donate the source bytes; inlined body faults on first field
            // access, matching the slow-path outcome.
            *destLocal = *sourceReceiver;
            return;
        }

        auto tempInstance =
            value::ObjectInstancePool::getInstance().acquire(valueObj->getClassDefinition());
        tempInstance->loadFromValueObject(*valueObj);
        *destLocal = value::Value(tempInstance);
    }
}
