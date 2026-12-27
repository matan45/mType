#include "TypeExecutor.hpp"
#include <cstddef>
#include <cstdint>
#include "../utils/CastCompatibility.hpp"
#include "../utils/ErrorLocationHelper.hpp"
#include "../utils/NullCheckUtils.hpp"
#include "../utils/TypeArgResolution.hpp"
#include "../../../value/ValueShim.hpp"

namespace vm::runtime
{
    namespace
    {
        // Cast errors read their source location from context.program /
        // context.instructionPointer. Compiled code does not advance them, so
        // point them at the JIT's cast site for the duration of the call.
        class LocationScope
        {
        public:
            LocationScope(ExecutionContext& ctx, const bytecode::BytecodeProgram* program, size_t instructionPointer)
                : ctx(ctx), savedProgram(ctx.program), savedIp(ctx.instructionPointer)
            {
                if (program)
                {
                    ctx.program = program;
                }
                ctx.instructionPointer = instructionPointer;
            }
            ~LocationScope()
            {
                ctx.program = savedProgram;
                ctx.instructionPointer = savedIp;
            }
            LocationScope(const LocationScope&) = delete;
            LocationScope& operator=(const LocationScope&) = delete;

        private:
            ExecutionContext& ctx;
            const bytecode::BytecodeProgram* savedProgram;
            size_t savedIp;
        };
    }

    TypeExecutor::TypeExecutor(ExecutionContext& ctx,
                               std::shared_ptr<environment::Environment> env)
        : context(ctx)
        , environment(std::move(env))
    {}

    bool TypeExecutor::checkInstanceOfByName(
        const value::Value& val,
        const std::string& targetTypeName,
        const std::shared_ptr<environment::Environment>& env) {
        if (checkInstanceofPrimitive(val, targetTypeName)) {
            return true;
        }
        return checkInstanceofObject(val, targetTypeName, env.get());
    }

    const std::string* TypeExecutor::boundTypeName(const std::string& typeText, std::string& storage) const {
        if (!utils::isBareTypeName(typeText)) {
            storage = utils::bindMarkedType(typeText, context.callStack);
            return &storage;
        }
        // Per-frame precedence (typeArgBindings, then receiver class-level
        // bindings) lives in utils::resolveTypeParamInFrame.
        return context.callStack.empty() ? nullptr
                                         : utils::resolveTypeParamInFrame(context.callStack.back(), typeText, storage);
    }

    void TypeExecutor::handleBindTypeArgs(const bytecode::BytecodeProgram::Instruction& instr) {
        // MYT-228: stage type-arg bindings for the next CALL_*. Operand layout:
        //   operands[0] = n (pair count)
        //   operands[1 + 3*i + 0] = paramName constant-pool index
        //   operands[1 + 3*i + 1] = TypeArgValueKind (Concrete / ForwardFromCaller)
        //   operands[1 + 3*i + 2] = value constant-pool index
        // Forward-from-caller resolves against the CURRENT top frame's bindings
        // (we haven't pushed the new frame yet). Storing concrete names means
        // the resolver doesn't need a fixpoint walk later.
        if (instr.numOperands() == 0) {
            throw errors::RuntimeException("BIND_TYPE_ARGS: missing operand count");
        }

        // Per-IP fast path: when every binding at this site is Concrete, the
        // resolved (paramName, resolved) pairs are stable. Snapshot once on
        // first execution and bulk-copy thereafter.
        const size_t bindIp = context.instructionPointer;
        if (auto* cached = context.findCachedState(bindIp);
            cached && cached->cachedTypeArgBindingsValid)
        {
            auto& staged = context.pendingTypeArgs.acquireFresh();
            for (const auto& [paramName, resolved] : cached->cachedTypeArgBindings) {
                staged.emplace(paramName, resolved);
            }
            return;
        }

        const auto& constantPool = context.program->getConstantPool();
        const size_t n = static_cast<size_t>(instr.inlineOperands[0]);
        // Variable-arity guard — well-formed bytecode satisfies this; a
        // malformed .mtc would otherwise read past the operand vector.
        if (instr.numOperands() < 1 + 3 * n) {
            throw errors::RuntimeException("BIND_TYPE_ARGS: malformed operands");
        }

        auto& staged = context.pendingTypeArgs.acquireFresh();

        bool allConcrete = true;
        std::vector<std::pair<std::string, std::string>> snapshot;
        snapshot.reserve(n);

        for (size_t i = 0; i < n; ++i) {
            const size_t base = 1 + 3 * i;
            const std::string& paramName = constantPool.getString(
                static_cast<uint32_t>(instr.operandAt(base + 0)));
            const auto kind = static_cast<bytecode::TypeArgValueKind>(
                static_cast<uint8_t>(instr.operandAt(base + 1)));
            const std::string& rawValue = constantPool.getString(
                static_cast<uint32_t>(instr.operandAt(base + 2)));

            std::string resolved;
            if (kind == bytecode::TypeArgValueKind::ForwardFromCaller) {
                // Forward-from-caller depends on caller frame state — site is uncacheable.
                allConcrete = false;
                // MYT-603: substitutes inside composites (`T[]`, `Bx<T>`);
                // an unbound bare name is left out (see resolveForwardedTypeArg).
                auto forwarded = utils::resolveForwardedTypeArg(context.callStack, rawValue);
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
            auto& slot = context.getOrCreateCachedState(bindIp);
            slot.cachedTypeArgBindings = std::move(snapshot);
            slot.cachedTypeArgBindingsValid = true;
        }
    }

    void TypeExecutor::handleCastTypeParam(const bytecode::BytecodeProgram::Instruction& instr) {
        const std::string& typeText = context.program->getConstantPool().getString(instr.inlineOperands[0]);
        const value::Value val = context.stackManager->pop();
        context.stackManager->push(castToBoundType(val, typeText, context.program, context.instructionPointer));
    }

    void TypeExecutor::handleCheckType(const bytecode::BytecodeProgram::Instruction& instr) {
        const std::string& typeName = context.program->getConstantPool().getString(instr.inlineOperands[0]);
        const value::Value val = context.stackManager->pop();
        context.stackManager->push(toPrimitive(val, typeName));
    }

    value::Value TypeExecutor::castToBoundType(const value::Value& val, const std::string& typeText,
                                               const bytecode::BytecodeProgram* program,
                                               size_t instructionPointer) {
        std::string storage;
        const auto* bound = boundTypeName(typeText, storage);
        // Phase 1 generics: a generic method called without type arguments has
        // no reified T, and a cast to it is a no-op.
        return bound ? castValueAt(val, *bound, program, instructionPointer) : val;
    }

    // MYT-601: one cast routine for CAST, CAST_TYPEPARAM and the JIT's
    // jit_cast_typeparam, so a failing `(T) o` throws the same error in
    // compiled code as in the interpreter.
    value::Value TypeExecutor::castValueToTypeName(const value::Value& val, const std::string& targetTypeName) {
        // MYT-281 / MYT-600: arrays never go through castToObject; T bound to
        // an array type (`<Num[]>`) casts like `(Num[])`.
        if (val.tag() == value::ValueType::ARRAY) {
            return castArrayValue(val, targetTypeName);
        }
        // MYT-611: a primitive target unwraps a box of that primitive; the
        // box class as a target (below) keeps the box.
        if (auto unboxed = unboxForPrimitiveCast(val, targetTypeName)) {
            return *unboxed;
        }
        // `(Int) null` is null, as for any class; `(int) null` failed above.
        if (utils::isNullValue(val)) {
            return val;
        }
        // Only a primitive converts. An object is cast to a box class like to
        // any other class: `(String) o` made a string of the Int in `o`.
        if (value::isInt(val) || value::isFloat(val) || value::isBool(val) || value::isAnyString(val)) {
            if (targetTypeName == "Int" || targetTypeName == "int") {
                return castToInt(val);
            }
            if (targetTypeName == "Float" || targetTypeName == "float") {
                return castToFloat(val);
            }
            if (targetTypeName == "String" || targetTypeName == "string") {
                return valueToString(val);
            }
            if (targetTypeName == "Bool" || targetTypeName == "bool") {
                return castToBool(val);
            }
        }
        return castToObject(val, targetTypeName);
    }

    value::Value TypeExecutor::castValueAt(const value::Value& val,
                                           const std::string& targetTypeName,
                                           const bytecode::BytecodeProgram* program,
                                           size_t instructionPointer) {
        const LocationScope scope(context, program, instructionPointer);
        return castValueToTypeName(val, targetTypeName);
    }

    value::Value TypeExecutor::primitiveAt(const value::Value& val, const std::string& typeName,
                                           const bytecode::BytecodeProgram* program, size_t instructionPointer) {
        const LocationScope scope(context, program, instructionPointer);
        return toPrimitive(val, typeName);
    }

    // MYT-281: array values flow through Object slots and back.
    // `(Object)arr` is an identity cast; `(T[])obj` is identity when the
    // receiver matches (preserves NativeArray bridge), or an error when
    // the narrow element type disagrees. Never funnel an array through
    // castToObject — that would try to materialize an ObjectInstance.
    // Shared by CAST and (MYT-600) CAST_TYPEPARAM with T bound to an array.
    value::Value TypeExecutor::castArrayValue(const value::Value& val, const std::string& targetTypeName) {
        if (targetTypeName == "Object") {
            return val;
        }
        const bool targetIsArrayType =
            targetTypeName.size() >= 2 &&
            targetTypeName.compare(targetTypeName.size() - 2, 2, "[]") == 0;
        if (targetIsArrayType) {
            if (value::isNativeArray(val)) {
                auto arr = value::asNativeArray(val);
                std::string fullName = arr->getElementTypeName() + "[]";
                if (utils::CastCompatibility::mayBeSameType(fullName, targetTypeName, environment.get())) {
                    return val;
                }
                utils::ErrorLocationHelper::throwUserException(context, environment,
                    "ClassCastException",
                    "cannot cast " + fullName + " to " + targetTypeName);
            }
            // MYT-281: multi-dim primitive arrays carry element type in
            // defaultValue_'s tag and rank in dimensions_. Match strict —
            // both rank and element type must agree. Sub-views inherit
            // defaultValue_ with decremented rank, so a sub-array of
            // `int[][][]` correctly matches `int[][]`.
            std::string multiDimFullName = reconstructMultiArrayTypeName(val);
            if (!multiDimFullName.empty()) {
                if (multiDimFullName == targetTypeName) {
                    return val;
                }
                utils::ErrorLocationHelper::throwUserException(context, environment,
                    "ClassCastException",
                    "cannot cast " + multiDimFullName + " to " + targetTypeName);
            }
            // Defaults we can't classify (monostate-defaulted arrays not
            // produced by buildMultiArray) keep the prior pass-through.
            return val;
        }
        utils::ErrorLocationHelper::throwUserException(context, environment,
            "ClassCastException",
            "cannot cast array to " + targetTypeName);
    }

    void TypeExecutor::handleCast(const bytecode::BytecodeProgram::Instruction& instr) {
        const std::string& targetTypeName = context.program->getConstantPool().getString(instr.inlineOperands[0]);
        value::Value val = context.stackManager->pop();
        context.stackManager->push(castValueToTypeName(val, targetTypeName));
    }

    bool TypeExecutor::checkInstanceofPrimitive(const value::Value& val, const std::string& targetTypeName) {
        if (targetTypeName == "Int" || targetTypeName == "int") {
            return value::isInt(val);
        }
        if (targetTypeName == "Float" || targetTypeName == "float") {
            return value::isFloat(val);
        }
        if (targetTypeName == "Bool" || targetTypeName == "bool") {
            return value::isBool(val);
        }
        if (targetTypeName == "String" || targetTypeName == "string") {
            // MYT-317: STRING_INLINE matches the String type check.
            return value::isAnyString(val);
        }
        return false;
    }
}
