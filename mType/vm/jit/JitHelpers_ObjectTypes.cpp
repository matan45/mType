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
    namespace
    {
        bool isPrimitiveTypeName(const std::string& typeName)
        {
            return typeName == "Int" || typeName == "int" ||
                   typeName == "Float" || typeName == "float" ||
                   typeName == "Bool" || typeName == "bool" ||
                   typeName == "String" || typeName == "string";
        }

        // The interpreter's first acceptance test for an object against a
        // raw class target: its class is the target or extends it (casts:
        // utils::CastCompatibility's raw rule; instanceof: the erasure and
        // superclass-chain rule). Primitive and box names are left out:
        // those casts convert.
        bool objectHasRawClassTarget(const value::Value& val, const std::string& typeName)
        {
            if (!value::isAnyObject(val) || typeName.find('<') != std::string::npos ||
                isPrimitiveTypeName(typeName))
                return false;
            const auto* obj = value::asObjectInstanceRaw(val);
            if (!obj)
                return false;
            const auto* classDef = obj->getClassDefinitionRaw();
            return classDef && (classDef->getName() == typeName || classDef->isSubclassOf(typeName));
        }

        // Numeric conversions copied from TypeExecutor::castToInt / castToFloat
        // (and the bool identity); anything else goes to the interpreter.
        bool primitiveCastFastPath(const value::Value& src, const std::string& typeName,
                                   value::Value& out)
        {
            if (typeName == "Int" || typeName == "int")
            {
                if (value::isInt(src)) { out = src; return true; }
                if (value::isFloat(src)) { out = static_cast<int64_t>(value::asFloat(src)); return true; }
                if (value::isBool(src)) { out = value::asBool(src) ? int64_t{1} : int64_t{0}; return true; }
                return false;
            }
            if (typeName == "Float" || typeName == "float")
            {
                if (value::isFloat(src)) { out = src; return true; }
                if (value::isInt(src)) { out = static_cast<double>(value::asInt(src)); return true; }
                return false;
            }
            if ((typeName == "Bool" || typeName == "bool") && value::isBool(src))
            {
                out = src;
                return true;
            }
            return false;
        }
    }

    // MYT-610: the interpreter's instanceof (TypeExecutor::checkInstanceOfByName)
    // for every receiver and target: interfaces, type arguments, inline
    // strings and box classes. This used to walk raw class names only, so a
    // hot `o isClassOf SomeInterface` turned false once compiled.
    int64_t jit_instanceof(const value::Value* val, JitContext* ctx,
                           const vm::bytecode::BytecodeProgram* prog,
                           uint32_t typeIndex)
    {
        const std::string& typeName = prog->getConstantPool().getString(typeIndex);
        if (value::isAnyObject(*val) && typeName.find('<') == std::string::npos && !isPrimitiveTypeName(typeName))
        {
            const auto* obj = value::asObjectInstanceRaw(*val);
            const auto* classDef = obj ? obj->getClassDefinitionRaw() : nullptr;
            if (classDef && (classDef->getName() == typeName || classDef->isSubclassOf(typeName)))
                return 1;
            // MYT-610 (perf gate): a class target is reached only along the
            // superclass chain just walked (RuntimeSubtypeChecker::reachesByName),
            // so a miss on one is final; only interface targets take the full check.
            auto* env = ctx->vm ? ctx->vm->environmentPtr() : nullptr;
            if (classDef && env && env->findClass(typeName))
                return 0;
        }
        return vm::runtime::TypeExecutor::checkInstanceOfByName(
            *val, typeName, ctx->vm ? ctx->vm->getEnvironment() : nullptr) ? 1 : 0;
    }

    // MYT-608: the interpreter's cast (TypeExecutor::castValueAt) for every
    // value and target; a failure is stored on ctx->pendingException and the
    // emitter leaves the compiled code (kJitFault). This used to copy objects,
    // strings and arrays through unchecked, so a failing `(Num) o` in hot code
    // succeeded, and string/bool conversions were skipped.
    int64_t jit_cast(value::Value* dest, const value::Value* src, JitContext* ctx,
                     const vm::bytecode::BytecodeProgram* prog, uint32_t typeIndex,
                     uint64_t ip)
    {
        if (ctx->pendingException)
            return kJitFault;
        const std::string& targetType = prog->getConstantPool().getString(typeIndex);
        if (objectHasRawClassTarget(*src, targetType))
        {
            *dest = *src;
            return kJitOk;
        }
        value::Value converted;
        if (primitiveCastFastPath(*src, targetType, converted))
        {
            *dest = std::move(converted);
            return kJitOk;
        }

        auto* typeExecutor = ctx->vm ? ctx->vm->getTypeExecutor() : nullptr;
        if (!typeExecutor)
        {
            *dest = *src;
            return kJitOk;
        }
        try
        {
            value::Value cast = typeExecutor->castValueAt(*src, targetType, prog,
                                                          static_cast<size_t>(ip));
            *dest = std::move(cast);
            return kJitOk;
        }
        catch (...)
        {
            keepPendingException(ctx);
            return kJitFault;
        }
    }

    int64_t jit_check_type(value::Value* dest, const value::Value* src, JitContext* ctx,
                           const vm::bytecode::BytecodeProgram* prog, uint32_t typeIndex,
                           uint64_t ip)
    {
        if (ctx->pendingException)
            return kJitFault;
        const std::string& typeName = prog->getConstantPool().getString(typeIndex);
        try
        {
            value::Value checked = ctx->vm->getTypeExecutor()->primitiveAt(*src, typeName, prog,
                                                                           static_cast<size_t>(ip));
            *dest = std::move(checked);
            return kJitOk;
        }
        catch (...)
        {
            keepPendingException(ctx);
            return kJitFault;
        }
    }

    // MYT-601: the interpreter's own test (TypeExecutor::isInstanceOfBoundType), so compiled and interpreted code agree on
    // every receiver shape (inline strings, interfaces, parameterized names,
    // arrays). An unbound T throws in the interpreter; here the error is
    // stashed on ctx->pendingException and the emitter exits the function.
    int64_t jit_instanceof_typeparam(const value::Value* val,
                                      JitContext* ctx,
                                      uint32_t typeIndex)
    {
        if (ctx->pendingException || !ctx->vm || !ctx->vm->getTypeExecutor())
            return 0;

        const std::string& typeText = ctx->program->getConstantPool().getString(typeIndex);
        try
        {
            return ctx->vm->getTypeExecutor()->isInstanceOfBoundType(*val, typeText) ? 1 : 0;
        }
        catch (...)
        {
            keepPendingException(ctx);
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
                auto forwarded = vm::runtime::utils::resolveForwardedTypeArg(callStack, rawValue);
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

    // MYT-601: the interpreter's cast (TypeExecutor::castToBoundType). A failure
    // is stashed on ctx->pendingException (never thrown through generated code).
    // `*dest` always receives a valid Value.
    void jit_cast_typeparam(value::Value* dest, const value::Value* src,
                             JitContext* ctx,
                             uint32_t typeIndex,
                             uint64_t ip)
    {
        auto* typeExecutor = ctx->vm ? ctx->vm->getTypeExecutor() : nullptr;
        if (ctx->pendingException || !typeExecutor)
        {
            *dest = *src;
            return;
        }

        const std::string& typeText = ctx->program->getConstantPool().getString(typeIndex);
        try
        {
            value::Value cast = typeExecutor->castToBoundType(
                *src, typeText, ctx->program, static_cast<size_t>(ip));
            *dest = std::move(cast);
        }
        catch (...)
        {
            *dest = *src;
            keepPendingException(ctx);
        }
    }
}
