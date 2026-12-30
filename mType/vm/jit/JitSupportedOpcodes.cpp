#include "JitSupportedOpcodes.hpp"
#include <cstdint>
#include <unordered_set>

namespace vm::jit
{
    using OpCode = bytecode::OpCode;

    static const std::unordered_set<uint8_t>& supportedOpcodes()
    {
        static const std::unordered_set<uint8_t> supported = {
            static_cast<uint8_t>(OpCode::PUSH_INT),
            static_cast<uint8_t>(OpCode::PUSH_FLOAT),
            static_cast<uint8_t>(OpCode::PUSH_BOOL),
            static_cast<uint8_t>(OpCode::PUSH_NULL),
            static_cast<uint8_t>(OpCode::POP),
            static_cast<uint8_t>(OpCode::DUP),
            static_cast<uint8_t>(OpCode::SWAP),

            static_cast<uint8_t>(OpCode::ADD_INT),
            static_cast<uint8_t>(OpCode::SUB_INT),
            static_cast<uint8_t>(OpCode::MUL_INT),
            static_cast<uint8_t>(OpCode::DIV_INT),
            static_cast<uint8_t>(OpCode::NEG),
            static_cast<uint8_t>(OpCode::INT_TO_FLOAT),
            static_cast<uint8_t>(OpCode::INC),
            static_cast<uint8_t>(OpCode::DEC),

            static_cast<uint8_t>(OpCode::ADD_FLOAT),
            static_cast<uint8_t>(OpCode::SUB_FLOAT),
            static_cast<uint8_t>(OpCode::MUL_FLOAT),
            static_cast<uint8_t>(OpCode::DIV_FLOAT),

            static_cast<uint8_t>(OpCode::ADD),
            static_cast<uint8_t>(OpCode::SUB),
            static_cast<uint8_t>(OpCode::MUL),
            static_cast<uint8_t>(OpCode::DIV),
            static_cast<uint8_t>(OpCode::MOD),

            static_cast<uint8_t>(OpCode::EQ),
            static_cast<uint8_t>(OpCode::NE),
            static_cast<uint8_t>(OpCode::LT),
            static_cast<uint8_t>(OpCode::GT),
            static_cast<uint8_t>(OpCode::LE),
            static_cast<uint8_t>(OpCode::GE),
            static_cast<uint8_t>(OpCode::EQ_INT),
            static_cast<uint8_t>(OpCode::NE_INT),
            static_cast<uint8_t>(OpCode::LT_INT),
            static_cast<uint8_t>(OpCode::GT_INT),

            static_cast<uint8_t>(OpCode::NOT),
            static_cast<uint8_t>(OpCode::AND),
            static_cast<uint8_t>(OpCode::OR),

            static_cast<uint8_t>(OpCode::BITWISE_AND_OP),
            static_cast<uint8_t>(OpCode::BITWISE_OR_OP),
            static_cast<uint8_t>(OpCode::BITWISE_XOR_OP),
            static_cast<uint8_t>(OpCode::LEFT_SHIFT_OP),
            static_cast<uint8_t>(OpCode::RIGHT_SHIFT_OP),
            static_cast<uint8_t>(OpCode::BITWISE_NOT_OP),
            static_cast<uint8_t>(OpCode::BITWISE_AND_INT),
            static_cast<uint8_t>(OpCode::BITWISE_OR_INT),
            static_cast<uint8_t>(OpCode::BITWISE_XOR_INT),
            static_cast<uint8_t>(OpCode::LEFT_SHIFT_INT),
            static_cast<uint8_t>(OpCode::RIGHT_SHIFT_INT),
            static_cast<uint8_t>(OpCode::BITWISE_NOT_INT),

            static_cast<uint8_t>(OpCode::LOAD_LOCAL),
            static_cast<uint8_t>(OpCode::STORE_LOCAL),
            // MYT-199: type-quickened LOAD_LOCAL / STORE_LOCAL variants are
            // jittable via the generic emit path — see the switch arms in
            // JitCompiler_ControlFlow.cpp.
            static_cast<uint8_t>(OpCode::LOAD_LOCAL_INT),
            static_cast<uint8_t>(OpCode::LOAD_LOCAL_FLOAT),
            static_cast<uint8_t>(OpCode::LOAD_LOCAL_BOOL),
            static_cast<uint8_t>(OpCode::LOAD_LOCAL_BOXED_INST),
            static_cast<uint8_t>(OpCode::STORE_LOCAL_INT),
            static_cast<uint8_t>(OpCode::STORE_LOCAL_FLOAT),
            static_cast<uint8_t>(OpCode::STORE_LOCAL_BOOL),
            static_cast<uint8_t>(OpCode::STORE_LOCAL_BOXED_INST),
            static_cast<uint8_t>(OpCode::LOAD_VAR),
            static_cast<uint8_t>(OpCode::STORE_VAR),
            static_cast<uint8_t>(OpCode::LOAD_VAR_CACHED),     // MYT-204
            static_cast<uint8_t>(OpCode::STORE_VAR_CACHED),    // MYT-204
            // MYT-208: DECLARE_VAR can appear in a function's metadata range
            // when the FunctionCompiler overcounts instructionCount and picks
            // up trailing top-level globals. At runtime the function returns
            // before reaching them so the JIT-emitted call is unreachable —
            // but canCompile still validates every opcode in the range, so
            // we need a JIT emitter to satisfy the supported-opcode check.
            static_cast<uint8_t>(OpCode::DECLARE_VAR),

            static_cast<uint8_t>(OpCode::JUMP),
            static_cast<uint8_t>(OpCode::JUMP_IF_FALSE),
            static_cast<uint8_t>(OpCode::JUMP_IF_TRUE),
            static_cast<uint8_t>(OpCode::JUMP_IF_NULL),
            static_cast<uint8_t>(OpCode::JUMP_IF_FALSE_OR_POP),
            static_cast<uint8_t>(OpCode::JUMP_IF_TRUE_OR_POP),
            static_cast<uint8_t>(OpCode::JUMP_BACK),
            static_cast<uint8_t>(OpCode::RETURN),
            static_cast<uint8_t>(OpCode::RETURN_VALUE),

            static_cast<uint8_t>(OpCode::CALL),
            static_cast<uint8_t>(OpCode::CALL_FAST),

            static_cast<uint8_t>(OpCode::PUSH_STRING),
            static_cast<uint8_t>(OpCode::STRING_BUILD),

            static_cast<uint8_t>(OpCode::GET_FIELD),
            static_cast<uint8_t>(OpCode::GET_FIELD_CACHED),    // MYT-194
            static_cast<uint8_t>(OpCode::GET_FIELD_TYPED),     // MYT-212/MYT-225
            static_cast<uint8_t>(OpCode::SET_FIELD),
            static_cast<uint8_t>(OpCode::SET_FIELD_CACHED),    // MYT-194
            static_cast<uint8_t>(OpCode::SET_FIELD_TYPED),     // MYT-212/MYT-225
            static_cast<uint8_t>(OpCode::INLINE_GET_FIELD),
            static_cast<uint8_t>(OpCode::INLINE_SET_FIELD),
            static_cast<uint8_t>(OpCode::GET_STATIC),
            static_cast<uint8_t>(OpCode::SET_STATIC),

            static_cast<uint8_t>(OpCode::CALL_METHOD),
            static_cast<uint8_t>(OpCode::CALL_METHOD_CACHED),  // MYT-173
            static_cast<uint8_t>(OpCode::CALL_METHOD_POLY_CACHED), // MYT-203
            static_cast<uint8_t>(OpCode::LOAD_LOCAL_CALL_CACHED),   // MYT-198
            static_cast<uint8_t>(OpCode::LOAD_LOCAL_CALL_POLY_CACHED), // MYT-203
            static_cast<uint8_t>(OpCode::LOAD_LOCAL_GET_FIELD_CACHED), // MYT-198
            static_cast<uint8_t>(OpCode::ADD_INT_CONST),       // MYT-198

            // MYT-202: compile-time fused superinstructions. Emitted natively
            // as the equivalent unfused sequence (two LOAD_LOCALs + arith,
            // etc.) by the per-category emit switches — the JIT-side speedup
            // over the interpreter comes for free once each component is
            // already JIT-emittable.
            static_cast<uint8_t>(OpCode::LOAD_LOAD_ADD_INT),
            static_cast<uint8_t>(OpCode::LOAD_LOAD_SUB_INT),
            static_cast<uint8_t>(OpCode::LOAD_LOAD_MUL_INT),
            static_cast<uint8_t>(OpCode::LOAD_GET_FIELD),
            static_cast<uint8_t>(OpCode::LOAD_STORE_LOCAL),
            static_cast<uint8_t>(OpCode::ADD_INT_STORE_LOCAL),

            static_cast<uint8_t>(OpCode::CALL_STATIC),

            static_cast<uint8_t>(OpCode::NEW_OBJECT),
            static_cast<uint8_t>(OpCode::NEW_STACK),   // MYT-134
            static_cast<uint8_t>(OpCode::STACK_SCOPE_ENTER),
            static_cast<uint8_t>(OpCode::STACK_SCOPE_LEAVE),
            static_cast<uint8_t>(OpCode::NEW_ARRAY),
            static_cast<uint8_t>(OpCode::NEW_ARRAY_MULTI),
            static_cast<uint8_t>(OpCode::ARRAY_GET),
            static_cast<uint8_t>(OpCode::ARRAY_SET),
            static_cast<uint8_t>(OpCode::ARRAY_LENGTH),
            static_cast<uint8_t>(OpCode::ARRAY_GET_FIELD),
            static_cast<uint8_t>(OpCode::ARRAY_SET_FIELD),
            static_cast<uint8_t>(OpCode::ARRAY_LENGTH_LOCAL),

            static_cast<uint8_t>(OpCode::INSTANCEOF),
            static_cast<uint8_t>(OpCode::INSTANCEOF_TYPEPARAM),  // MYT-228
            static_cast<uint8_t>(OpCode::CAST),
            static_cast<uint8_t>(OpCode::CAST_TYPEPARAM),        // MYT-222 / MYT-228
            static_cast<uint8_t>(OpCode::CHECK_TYPE),            // MYT-752
            static_cast<uint8_t>(OpCode::BIND_TYPE_ARGS),        // MYT-228

            static_cast<uint8_t>(OpCode::NEW_VALUE_OBJECT),
            static_cast<uint8_t>(OpCode::OBJECT_TO_VALUE),
            static_cast<uint8_t>(OpCode::VALUE_TO_OBJECT),  // MYT-631
            static_cast<uint8_t>(OpCode::CREATE_PROMISE),
            static_cast<uint8_t>(OpCode::THROW),
            static_cast<uint8_t>(OpCode::RETHROW),
            static_cast<uint8_t>(OpCode::TRY_BEGIN),
            static_cast<uint8_t>(OpCode::TRY_END),
            static_cast<uint8_t>(OpCode::CATCH),
            static_cast<uint8_t>(OpCode::FINALLY),
            static_cast<uint8_t>(OpCode::OBJECT_TO_VALUE_CREATE_PROMISE),
            static_cast<uint8_t>(OpCode::CREATE_PROMISE_RETURN_VALUE),
            static_cast<uint8_t>(OpCode::AWAIT),

            static_cast<uint8_t>(OpCode::INVOKE_INT_ADD),
            static_cast<uint8_t>(OpCode::INVOKE_INT_SUB),
            static_cast<uint8_t>(OpCode::INVOKE_INT_MUL),
            static_cast<uint8_t>(OpCode::INVOKE_INT_DIV),
            static_cast<uint8_t>(OpCode::INVOKE_INT_MOD),
            static_cast<uint8_t>(OpCode::INVOKE_INT_NEG),
            static_cast<uint8_t>(OpCode::INVOKE_INT_ABS),
            static_cast<uint8_t>(OpCode::INVOKE_INT_EQUALS),
            static_cast<uint8_t>(OpCode::INVOKE_INT_COMPARE),
            static_cast<uint8_t>(OpCode::INVOKE_INT_GET_VALUE),
            static_cast<uint8_t>(OpCode::INVOKE_INT_LESS_THAN),
            static_cast<uint8_t>(OpCode::INVOKE_INT_LESS_EQUAL),
            static_cast<uint8_t>(OpCode::INVOKE_INT_GREATER_THAN),
            static_cast<uint8_t>(OpCode::INVOKE_INT_GREATER_EQUAL),

            static_cast<uint8_t>(OpCode::INVOKE_FLOAT_ADD),
            static_cast<uint8_t>(OpCode::INVOKE_FLOAT_SUB),
            static_cast<uint8_t>(OpCode::INVOKE_FLOAT_MUL),
            static_cast<uint8_t>(OpCode::INVOKE_FLOAT_DIV),
            static_cast<uint8_t>(OpCode::INVOKE_FLOAT_NEG),
            static_cast<uint8_t>(OpCode::INVOKE_FLOAT_ABS),
            static_cast<uint8_t>(OpCode::INVOKE_FLOAT_EQUALS),
            static_cast<uint8_t>(OpCode::INVOKE_FLOAT_COMPARE),
            static_cast<uint8_t>(OpCode::INVOKE_FLOAT_GET_VALUE),
            static_cast<uint8_t>(OpCode::INVOKE_BOOL_GET_VALUE),
            static_cast<uint8_t>(OpCode::INVOKE_FLOAT_LESS_THAN),
            static_cast<uint8_t>(OpCode::INVOKE_FLOAT_LESS_EQUAL),
            static_cast<uint8_t>(OpCode::INVOKE_FLOAT_GREATER_THAN),
            static_cast<uint8_t>(OpCode::INVOKE_FLOAT_GREATER_EQUAL),

            // Bool object methods — pure value ops on raw bool, JIT inline-emitted.
            static_cast<uint8_t>(OpCode::INVOKE_BOOL_AND),
            static_cast<uint8_t>(OpCode::INVOKE_BOOL_OR),
            static_cast<uint8_t>(OpCode::INVOKE_BOOL_XOR),
            static_cast<uint8_t>(OpCode::INVOKE_BOOL_NOT),
            static_cast<uint8_t>(OpCode::INVOKE_BOOL_EQUALS),

            // String object methods — call C++ handlers via cc.invoke (concat
            // allocates and length/equals/isEmpty access the pool, all too
            // complex to inline in the JIT). Still skips IC + frame setup.
            static_cast<uint8_t>(OpCode::INVOKE_STRING_LENGTH),
            static_cast<uint8_t>(OpCode::INVOKE_STRING_CONCAT),
            static_cast<uint8_t>(OpCode::INVOKE_STRING_EQUALS),
            static_cast<uint8_t>(OpCode::INVOKE_STRING_IS_EMPTY),

            static_cast<uint8_t>(OpCode::LAMBDA),
            static_cast<uint8_t>(OpCode::GET_ITERATOR),
            static_cast<uint8_t>(OpCode::ITERATOR_HAS_NEXT),
            static_cast<uint8_t>(OpCode::ITERATOR_NEXT),
            static_cast<uint8_t>(OpCode::ITERATOR_CLOSE),

            static_cast<uint8_t>(OpCode::LINE),
            static_cast<uint8_t>(OpCode::SOURCE_FILE),
            static_cast<uint8_t>(OpCode::NOP),
            static_cast<uint8_t>(OpCode::LOOP_START),
            static_cast<uint8_t>(OpCode::LOOP_END),
            static_cast<uint8_t>(OpCode::PROFILE_ENTER),
            static_cast<uint8_t>(OpCode::PROFILE_EXIT),
            static_cast<uint8_t>(OpCode::HALT),
        };
        return supported;
    }

    bool supportsOpcode(OpCode opcode)
    {
        return supportedOpcodes().count(static_cast<uint8_t>(opcode)) != 0;
    }

    bool canInlineOpcode(OpCode opcode)
    {
        // A lambda shares the call frame of its function; an inlined body has none.
        if (opcode == OpCode::LAMBDA) return false;
        return opcode == OpCode::STRUCT_HASH_INT || opcode == OpCode::STRUCT_EQ_INT || supportsOpcode(opcode);
    }
}
