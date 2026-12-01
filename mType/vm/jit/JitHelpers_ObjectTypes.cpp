#include "JitHelpers.hpp"
#include "../../value/ValueShim.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/ValueObject.hpp"
#include "../runtime/utils/TypeArgResolution.hpp"
#include "../runtime/VirtualMachine.hpp"
#include "../runtime/executors/TypeExecutor.hpp"
#include "../bytecode/BytecodeProgram.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include <cstdint>
#include <exception>
#include <string>
#include <utility>

namespace vm::jit
{
    int64_t jit_instanceof(const value::Value* val,
                            const vm::bytecode::BytecodeProgram* prog,
                            uint32_t typeIndex)
    {
        const std::string& typeName = prog->getConstantPool().getString(typeIndex);

        // MYT-606: arrays answer as in the interpreter (`Object`, or an exact
        // `Elem[]` match); this helper used to report false for every array.
        // The array check needs no environment.
        if (val->tag() == value::ValueType::ARRAY)
            return vm::runtime::TypeExecutor::checkInstanceOfByName(*val, typeName, nullptr) ? 1 : 0;

        if (typeName == "Int" || typeName == "int")
            return value::isInt(*val) ? 1 : 0;
        if (typeName == "Float" || typeName == "float")
            return value::isFloat(*val) ? 1 : 0;
        if (typeName == "Bool" || typeName == "bool")
            return value::isBool(*val) ? 1 : 0;
        if (typeName == "String" || typeName == "string")
            return (value::isString(*val) ||
                    value::isInternedString(*val)) ? 1 : 0;

        if (value::isAnyObject(*val))
        {
            auto* raw = value::asObjectInstanceRaw(*val);
            auto classDef = raw->getClassDefinition();
            while (classDef)
            {
                if (classDef->getName() == typeName) return 1;
                classDef = classDef->getParentClass();
            }
        }

        if (value::isValueObject(*val))
        {
            auto valueObj = value::asValueObject(*val);
            auto classDef = valueObj->getClassDefinition();
            while (classDef)
            {
                if (classDef->getName() == typeName) return 1;
                classDef = classDef->getParentClass();
            }
        }

        return 0;
    }

    void jit_cast(value::Value* dest, const value::Value* src,
                   const vm::bytecode::BytecodeProgram* prog,
                   uint32_t typeIndex)
    {
        const std::string& targetType = prog->getConstantPool().getString(typeIndex);

        if (targetType == "Int" || targetType == "int")
        {
            if (value::isInt(*src))
                { *dest = *src; return; }
            if (value::isFloat(*src))
                { *dest = static_cast<int64_t>(value::asFloat(*src)); return; }
            if (value::isBool(*src))
                { *dest = value::asBool(*src) ? static_cast<int64_t>(1) : static_cast<int64_t>(0); return; }
        }
        else if (targetType == "Float" || targetType == "float")
        {
            if (value::isFloat(*src))
                { *dest = *src; return; }
            if (value::isInt(*src))
                { *dest = static_cast<double>(value::asInt(*src)); return; }
        }
        else if (targetType == "Bool" || targetType == "bool")
        {
            if (value::isBool(*src))
                { *dest = *src; return; }
            if (value::isInt(*src))
                { *dest = (value::asInt(*src) != 0); return; }
        }

        *dest = *src;
    }

    // MYT-601: resolves the type parameter with the interpreter's own
    // call-stack walk (TypeExecutor::resolveTypeParameter) and then runs the
    // interpreter's instanceof, so compiled and interpreted code agree on
    // every receiver shape (inline strings, interfaces, parameterized names,
    // arrays). An unbound T throws in the interpreter; here the error is
    // stashed on ctx->pendingException and the emitter exits the function.
    int64_t jit_instanceof_typeparam(const value::Value* val,
                                      JitContext* ctx,
                                      uint32_t paramNameIndex)
    {
        if (ctx->pendingException || !ctx->vm || !ctx->vm->getTypeExecutor())
            return 0;

        const std::string& paramName = ctx->program->getConstantPool().getString(paramNameIndex);
        try
        {
            const std::string resolved = ctx->vm->getTypeExecutor()->resolveTypeParameter(paramName);
            return vm::runtime::TypeExecutor::checkInstanceOfByName(
                *val, resolved, ctx->vm->getEnvironment()) ? 1 : 0;
        }
        catch (...)
        {
            ctx->pendingException = std::current_exception();
            return 0;
        }
    }

    // Stage type-arg bindings for the next CALL_*. Populates the pool-backed
    // pending map directly in-place; mirrors TypeExecutor::handleBindTypeArgs.
    void jit_bind_type_args(JitContext* ctx, uint64_t ip)
    {
        if (!ctx->vm || !ctx->program) return;

        // Per-IP fast path: when every binding at this site is Concrete, the
        // resolved pairs are stable. Bulk-copy from the cached snapshot.
        const size_t bindIp = static_cast<size_t>(ip);
        if (auto* cached = ctx->program->findCachedState(bindIp);
            cached && cached->cachedTypeArgBindingsValid)
        {
            auto& staged = ctx->vm->beginPendingTypeArgs();
            for (const auto& [paramName, resolved] : cached->cachedTypeArgBindings) {
                staged.emplace(paramName, resolved);
            }
            return;
        }

        const auto& instr = ctx->program->getInstructions()[bindIp];
        if (instr.numOperands() == 0) return;
        const auto& constantPool = ctx->program->getConstantPool();
        const size_t n = static_cast<size_t>(instr.inlineOperands[0]);
        if (instr.numOperands() < 1 + 3 * n) return;

        auto& staged = ctx->vm->beginPendingTypeArgs();
        const auto& callStack = ctx->vm->getCallStack();

        bool allConcrete = true;
        std::vector<std::pair<std::string, std::string>> snapshot;
        snapshot.reserve(n);

        for (size_t i = 0; i < n; ++i) {
            const size_t base = 1 + 3 * i;
            const std::string& paramName = constantPool.getString(
                static_cast<uint32_t>(instr.operandAt(base + 0)));
            const auto kind = static_cast<vm::bytecode::TypeArgValueKind>(
                static_cast<uint8_t>(instr.operandAt(base + 1)));
            const std::string& rawValue = constantPool.getString(
                static_cast<uint32_t>(instr.operandAt(base + 2)));

            std::string resolved;
            if (kind == vm::bytecode::TypeArgValueKind::ForwardFromCaller) {
                allConcrete = false;
                // MYT-603: mirrors TypeExecutor::handleBindTypeArgs.
                std::optional<std::string> forwarded;
                if (!callStack.empty()) {
                    forwarded = vm::runtime::utils::resolveForwardedTypeArg(callStack.back(), rawValue);
                }
                if (!forwarded) {
                    continue;
                }
                resolved = std::move(*forwarded);
            } else {
                resolved = rawValue;
                if (allConcrete) {
                    snapshot.emplace_back(paramName, resolved);
                }
            }

            staged.emplace(paramName, std::move(resolved));
        }

        if (allConcrete) {
            auto& slot = ctx->program->getOrCreateCachedState(bindIp);
            slot.cachedTypeArgBindings = std::move(snapshot);
            slot.cachedTypeArgBindingsValid = true;
        }
    }

    // MYT-601: mirrors TypeExecutor::handleCastTypeParam. An unresolvable T is
    // a no-op; otherwise the interpreter's cast runs and a failure is stashed
    // on ctx->pendingException (never thrown through generated code). `*dest`
    // always receives a valid Value.
    void jit_cast_typeparam(value::Value* dest, const value::Value* src,
                             JitContext* ctx,
                             uint32_t paramNameIndex,
                             uint64_t ip)
    {
        auto* typeExecutor = ctx->vm ? ctx->vm->getTypeExecutor() : nullptr;
        if (ctx->pendingException || !typeExecutor)
        {
            *dest = *src;
            return;
        }

        const std::string& paramName = ctx->program->getConstantPool().getString(paramNameIndex);
        std::string resolved;
        try
        {
            resolved = typeExecutor->resolveTypeParameter(paramName);
        }
        catch (const errors::RuntimeException&)
        {
            *dest = *src;
            return;
        }

        try
        {
            value::Value cast = typeExecutor->castValueAt(
                *src, resolved, ctx->program, static_cast<size_t>(ip));
            *dest = std::move(cast);
        }
        catch (...)
        {
            *dest = *src;
            ctx->pendingException = std::current_exception();
        }
    }
}
