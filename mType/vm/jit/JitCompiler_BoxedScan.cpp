#include "JitEmissionState.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include "../bytecode/OpCode.hpp"
#include "../optimization/InlineAnalysis.hpp"

namespace vm::jit
{
    using OpCode = bytecode::OpCode;

    // The function a CALL or CALL_FAST names; null when this program has no
    // metadata of it.
    static const bytecode::BytecodeProgram::FunctionMetadata* calledFunction(
        const bytecode::BytecodeProgram& program,
        const bytecode::BytecodeProgram::Instruction& instr)
    {
        const auto operand = static_cast<uint32_t>(instr.inlineOperands[0]);
        if (instr.opcode == OpCode::CALL_FAST) return program.getFunctionByIndex(operand);
        const auto& constants = program.getConstantPool();
        return operand < constants.strings.size() ? program.getFunction(constants.getString(operand)) : nullptr;
    }

    std::string calledReturnType(const bytecode::BytecodeProgram& program,
                                 const bytecode::BytecodeProgram::Instruction& instr)
    {
        if (const auto* callee = calledFunction(program, instr)) return callee->returnType;
        const auto& constants = program.getConstantPool();
        const auto operand = static_cast<uint32_t>(instr.inlineOperands[0]);
        if (instr.opcode == OpCode::CALL && operand < constants.strings.size())
        {
            const std::string& name = constants.getString(operand);
            if (name == "print" || name == "println") return "void";
        }
        return "";
    }

    bool isUnboxedResult(const std::string& returnType)
    {
        return returnType == "int" || returnType == "float" || returnType == "bool" || returnType == "void";
    }

    // MYT-316: cheap eligibility pre-check used by the scan below to decide
    // whether a plain CALL / CALL_FAST should trigger boxed-mode emission.
    // The scan runs once per JIT/OSR compile, BEFORE emission, so this must
    // not duplicate work the real inliner does at emit time — it only needs
    // to be conservative enough that real misses (self-recursion, oversized
    // bodies, try/catch) don't flip the enclosing function into boxed mode
    // for no payoff. Full eligibility / safety checks still run in
    // tryEmitInlinedFunctionCall.
    //
    // `selfFnName` is the function being compiled (mangled name preferred,
    // plain name fallback). Empty for OSR — OSR has no static caller
    // identity, so self-recursion can't be excluded at scan time; the real
    // inliner still rejects it via checkFunctionInlineEligibility.
    static bool calleeMightBeInlineable(
        const bytecode::BytecodeProgram& program,
        const bytecode::BytecodeProgram::Instruction& instr,
        const std::string& selfFnName)
    {
        const auto* callee = calledFunction(program, instr);
        if (!callee) return false;
        if (callee->isNative || callee->isAsync) return false;
        if (!callee->genericTypeParameters.empty()) return false;  // MYT-601
        if (callee->instructionCount == 0) return false;
        if (!callee->exceptionTable.getEntries().empty()) return false;
        if (callee->returnType == "void") return false;

        const bool hasNewStack =
            optimization::containsNewStack(program, *callee);
        const size_t end = callee->startOffset + callee->instructionCount;

        const size_t sizeLimit = hasNewStack
            ? optimization::INLINE_SCOPE_STACK_SIZE_LIMIT
            : optimization::INLINE_SIZE_LIMIT;
        if (callee->instructionCount > sizeLimit) return false;

        // Self-recursion: the real inliner will reject this via SELF_RECURSIVE
        // and tryEmitSelfTailCall / tryEmitSelfDirectCall would have a much
        // better shot in unboxed mode. Don't flip the function to boxed mode
        // for a call site that can't benefit from inlining.
        if (!selfFnName.empty())
        {
            if (callee->name == selfFnName || callee->mangledName == selfFnName)
                return false;
        }

        // Mirror the HAS_NESTED_CALL / HAS_TRY_CATCH / HAS_ASYNC opcodes from
        // scanCalleeOpcodes (InlineAnalysis.cpp). The full deny-list runs at
        // emit time; the pre-check just needs to avoid flipping boxed mode
        // for callees that won't actually inline. Capped at INLINE_SIZE_LIMIT
        // ops above, so the inner loop is O(<=32) per CALL site.
        //
        // MYT-352: NEW_STACK is now an *enabling* opcode, not a blocker —
        // it's the whole point of the lift. Don't deny boxed-mode flipping
        // for callees with NEW_STACK; the real inliner accepts them (per
        // the matching MYT-352 change in InlineAnalysis.cpp).
        for (size_t cip = callee->startOffset; cip < end; ++cip)
        {
            const auto& cinstr = program.getInstruction(cip);
            switch (cinstr.opcode)
            {
                case OpCode::CALL: case OpCode::CALL_FAST:
                case OpCode::CALL_METHOD: case OpCode::CALL_METHOD_CACHED:
                case OpCode::CALL_METHOD_POLY_CACHED:
                case OpCode::CALL_STATIC:
                case OpCode::INVOKE:
                case OpCode::LAMBDA:
                case OpCode::TRY_BEGIN: case OpCode::TRY_END:
                case OpCode::CATCH: case OpCode::FINALLY: case OpCode::THROW: case OpCode::RETHROW:
                case OpCode::AWAIT: case OpCode::CREATE_PROMISE:
                case OpCode::SUPER_INVOKE: case OpCode::SUPER_CONSTRUCTOR:
                case OpCode::SUPER_GET_FIELD: case OpCode::SUPER_SET_FIELD:
                case OpCode::GET_SUPER:
                // MYT-601: mirrors the InlineAnalysis type-parameter deny-list.
                case OpCode::INSTANCEOF_TYPEPARAM:
                case OpCode::CAST_TYPEPARAM:
                case OpCode::BIND_TYPE_ARGS:
                    return false;
                default:
                    break;
            }
        }
        return true;
    }

    bool scanOpcodesForBoxedTypes(const bytecode::BytecodeProgram& program,
                                  size_t startOffset, size_t endOffset,
                                  const std::string& selfFnName)
    {
        for (size_t ip = startOffset; ip < endOffset; ++ip)
        {
            const auto& si = program.getInstruction(ip);
            // MYT-316: CALL / CALL_FAST trigger boxed mode only when the
            // callee is a plausible inline candidate or leaves a Value.
            // Self-recursive functions (fib/ack/gcd) keep their unboxed-mode
            // TCO and direct-call optimizations.
            if (si.opcode == OpCode::CALL || si.opcode == OpCode::CALL_FAST)
            {
                if (!isUnboxedResult(calledReturnType(program, si)) ||
                    calleeMightBeInlineable(program, si, selfFnName))
                    return true;
                continue;
            }
            switch (si.opcode)
            {
                case OpCode::PUSH_STRING: case OpCode::STRING_BUILD:
                case OpCode::GET_FIELD:
                case OpCode::GET_FIELD_CACHED: case OpCode::SET_FIELD_CACHED:
                case OpCode::SET_FIELD:   case OpCode::INLINE_SET_FIELD:
                case OpCode::INLINE_GET_FIELD:
                // MYT-152: LOAD_VAR / STORE_VAR produce / consume boxed Values
                // (global or field lookups have no compile-time primitive
                // type), so the enclosing loop must emit in boxed mode.
                // MYT-204: _CACHED variants follow the same boxed-mode rule.
                case OpCode::LOAD_VAR:    case OpCode::STORE_VAR:
                case OpCode::LOAD_VAR_CACHED: case OpCode::STORE_VAR_CACHED:
                case OpCode::GET_STATIC:  case OpCode::SET_STATIC:
                case OpCode::NEW_OBJECT:
                case OpCode::NEW_STACK:   // MYT-134
                case OpCode::NEW_VALUE_OBJECT: case OpCode::OBJECT_TO_VALUE:
                case OpCode::VALUE_TO_OBJECT:  // MYT-631
                case OpCode::CREATE_PROMISE:
                case OpCode::OBJECT_TO_VALUE_CREATE_PROMISE:
                case OpCode::CREATE_PROMISE_RETURN_VALUE:
                case OpCode::AWAIT:
                case OpCode::CALL_METHOD: case OpCode::CALL_METHOD_CACHED:
                case OpCode::CALL_METHOD_POLY_CACHED:  // MYT-203
                case OpCode::CALL_STATIC:
                // MYT-198 / MYT-203: fused _CACHED ops participate in boxed-
                // types mode for the same reason their un-fused variants do —
                // they produce / consume boxed Values on the operand stack.
                case OpCode::LOAD_LOCAL_CALL_CACHED:
                case OpCode::LOAD_LOCAL_CALL_POLY_CACHED:  // MYT-203
                case OpCode::LOAD_LOCAL_GET_FIELD_CACHED:
                case OpCode::NEW_ARRAY:   case OpCode::NEW_ARRAY_MULTI:
                case OpCode::ARRAY_GET:
                case OpCode::ARRAY_SET:   case OpCode::ARRAY_LENGTH:
                case OpCode::ARRAY_LENGTH_LOCAL:
                case OpCode::INSTANCEOF:  case OpCode::INSTANCEOF_TYPEPARAM:
                case OpCode::CAST:        case OpCode::CAST_TYPEPARAM:
                // MYT-147: iterator opcodes receive / produce boxed
                // ObjectInstance values on the operand stack, so the
                // enclosing function must run in boxed-types mode.
                case OpCode::GET_ITERATOR:      case OpCode::ITERATOR_HAS_NEXT:
                case OpCode::ITERATOR_NEXT:     case OpCode::ITERATOR_CLOSE:
                // Specialized primitive-method opcodes receive boxed
                // Int / Float objects, so the enclosing function emits in
                // boxed-types mode.
                case OpCode::INVOKE_INT_ADD: case OpCode::INVOKE_INT_SUB:
                case OpCode::INVOKE_INT_MUL: case OpCode::INVOKE_INT_DIV:
                case OpCode::INVOKE_INT_MOD: case OpCode::INVOKE_INT_NEG:
                case OpCode::INVOKE_INT_ABS: case OpCode::INVOKE_INT_EQUALS:
                case OpCode::INVOKE_INT_COMPARE: case OpCode::INVOKE_INT_GET_VALUE:
                case OpCode::INVOKE_INT_LESS_THAN: case OpCode::INVOKE_INT_LESS_EQUAL:
                case OpCode::INVOKE_INT_GREATER_THAN: case OpCode::INVOKE_INT_GREATER_EQUAL:
                case OpCode::INVOKE_FLOAT_ADD: case OpCode::INVOKE_FLOAT_SUB:
                case OpCode::INVOKE_FLOAT_MUL: case OpCode::INVOKE_FLOAT_DIV:
                case OpCode::INVOKE_FLOAT_NEG: case OpCode::INVOKE_FLOAT_ABS:
                case OpCode::INVOKE_FLOAT_EQUALS: case OpCode::INVOKE_FLOAT_COMPARE:
                case OpCode::INVOKE_FLOAT_GET_VALUE: case OpCode::INVOKE_BOOL_GET_VALUE:
                case OpCode::INVOKE_FLOAT_LESS_THAN: case OpCode::INVOKE_FLOAT_LESS_EQUAL:
                case OpCode::INVOKE_FLOAT_GREATER_THAN: case OpCode::INVOKE_FLOAT_GREATER_EQUAL:
                // Bool/String object methods receive boxed Bool/String objects.
                case OpCode::INVOKE_BOOL_AND: case OpCode::INVOKE_BOOL_OR:
                case OpCode::INVOKE_BOOL_XOR: case OpCode::INVOKE_BOOL_NOT:
                case OpCode::INVOKE_BOOL_EQUALS:
                case OpCode::INVOKE_STRING_LENGTH: case OpCode::INVOKE_STRING_CONCAT:
                case OpCode::INVOKE_STRING_EQUALS: case OpCode::INVOKE_STRING_IS_EMPTY:
                // Its operand is an object or null.
                case OpCode::JUMP_IF_NULL:
                // An exception is an operand and a local.
                case OpCode::TRY_BEGIN: case OpCode::CATCH: case OpCode::FINALLY: case OpCode::RETHROW:
                // Lambdas read the variables where they are boxed.
                case OpCode::LAMBDA:
                    return true;
                default: break;
            }
        }
        return false;
    }
}
