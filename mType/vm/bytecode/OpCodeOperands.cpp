#include "OpCodeOperands.hpp"
#include "../../constants/SecurityConstants.hpp"

namespace vm::bytecode
{
    namespace
    {
        using Kind = OperandKind;

        constexpr OpCodeOperands exactly(uint8_t count, Kind first, Kind second = Kind::NUMBER,
                                         Kind third = Kind::NUMBER)
        {
            return {count, count, {first, second, third}};
        }

        // The last of `count` operands may be missing.
        constexpr OpCodeOperands lastOptional(uint8_t count, Kind first, Kind second = Kind::NUMBER,
                                              Kind third = Kind::NUMBER)
        {
            return {static_cast<uint8_t>(count - 1), count, {first, second, third}};
        }

        constexpr OpCodeOperands list(uint8_t least, Kind first, Kind second = Kind::NUMBER)
        {
            return {least, static_cast<uint8_t>(constants::security::MAX_OPERANDS_PER_INSTR),
                    {first, second, Kind::NUMBER}};
        }

        constexpr OpCodeOperands ofFieldsAndTypes(OpCode opcode) noexcept
        {
            switch (opcode)
            {
            // The field, and the class that declares it where that is known.
            case OpCode::GET_FIELD:
            case OpCode::SET_FIELD:
            case OpCode::GET_FIELD_FAST:
            case OpCode::SET_FIELD_FAST:
            case OpCode::INLINE_GET_FIELD:
            case OpCode::INLINE_SET_FIELD:
            case OpCode::ARRAY_GET_FIELD:
            case OpCode::ARRAY_SET_FIELD:
                return lastOptional(2, Kind::STRING_CONSTANT, Kind::STRING_CONSTANT);
            case OpCode::LOAD_GET_FIELD:
                return lastOptional(3, Kind::LOCAL, Kind::STRING_CONSTANT, Kind::STRING_CONSTANT);
            case OpCode::GET_FIELD_TYPED:
            case OpCode::SET_FIELD_TYPED:
            case OpCode::SUPER_GET_FIELD:
            case OpCode::SUPER_SET_FIELD:
                return exactly(2, Kind::STRING_CONSTANT, Kind::STRING_CONSTANT);

            case OpCode::GET_STATIC:
            case OpCode::SET_STATIC:
            case OpCode::INSTANCEOF:
            case OpCode::INSTANCEOF_TYPEPARAM:
            case OpCode::CAST:
            case OpCode::CAST_TYPEPARAM:
            case OpCode::CHECK_TYPE:
                return exactly(1, Kind::STRING_CONSTANT);
            case OpCode::ARRAY_GET:
                return lastOptional(1, Kind::STRING_CONSTANT);
            case OpCode::NEW_ARRAY:
                return lastOptional(2, Kind::STRING_CONSTANT, Kind::NUMBER);
            case OpCode::NEW_ARRAY_MULTI:
                return exactly(3, Kind::STRING_CONSTANT, Kind::NUMBER, Kind::STACK_VALUES);

            case OpCode::STRUCT_HASH_INT:
                return list(1, Kind::NUMBER);
            case OpCode::STRUCT_EQ_INT:
                return list(2, Kind::STRING_CONSTANT);
            default:
                return {};
            }
        }

        constexpr OpCodeOperands ofCalls(OpCode opcode) noexcept
        {
            switch (opcode)
            {
            case OpCode::CALL:
            case OpCode::TAIL_CALL:
            case OpCode::CALL_STATIC:
            case OpCode::CALL_METHOD:
            case OpCode::INVOKE:
                return exactly(2, Kind::STRING_CONSTANT, Kind::STACK_VALUES);
            case OpCode::CALL_FAST:
                return exactly(2, Kind::FUNCTION, Kind::STACK_VALUES);
            case OpCode::SUPER_INVOKE:
                return exactly(3, Kind::STRING_CONSTANT, Kind::STRING_CONSTANT, Kind::STACK_VALUES);

            // MYT-721: the third names the constructor, where there are several.
            case OpCode::NEW_OBJECT:
            case OpCode::NEW_STACK:
            case OpCode::NEW_VALUE_OBJECT:
            case OpCode::SUPER_CONSTRUCTOR:
            case OpCode::THIS_CONSTRUCTOR:
                return lastOptional(3, Kind::STRING_CONSTANT, Kind::STACK_VALUES, Kind::STRING_CONSTANT);

            case OpCode::LAMBDA:
                return list(5, Kind::NUMBER);
            case OpCode::BIND_TYPE_ARGS:
                return list(1, Kind::NUMBER);
            default:
                return ofFieldsAndTypes(opcode);
            }
        }

        constexpr OpCodeOperands ofJumpsAndPlaces(OpCode opcode) noexcept
        {
            switch (opcode)
            {
            case OpCode::JUMP:
            case OpCode::JUMP_IF_FALSE:
            case OpCode::JUMP_IF_TRUE:
            case OpCode::JUMP_IF_NULL:
            case OpCode::JUMP_BACK:
            case OpCode::JUMP_IF_FALSE_OR_POP:
            case OpCode::JUMP_IF_TRUE_OR_POP:
                return exactly(1, Kind::TARGET);
            case OpCode::SWITCH_STRING:
                return list(2, Kind::TARGET);

            case OpCode::GET_ITERATOR:
            case OpCode::LINE:
                return lastOptional(1, Kind::NUMBER);
            case OpCode::SOURCE_FILE:
                return lastOptional(1, Kind::STRING_CONSTANT);
            case OpCode::CATCH:  // with the open scopes of stack objects, as FINALLY
                return exactly(2, Kind::STRING_CONSTANT, Kind::NUMBER);
            case OpCode::FINALLY:
                return exactly(1, Kind::NUMBER);

            default:
                return ofCalls(opcode);
            }
        }
    }

    OpCodeOperands operandsOf(OpCode opcode) noexcept
    {
        switch (opcode)
        {
        case OpCode::PUSH_INT:
            return exactly(1, Kind::INT_CONSTANT);
        case OpCode::PUSH_FLOAT:
            return exactly(1, Kind::FLOAT_CONSTANT);
        case OpCode::PUSH_STRING:
        case OpCode::LOAD_VAR:
        case OpCode::STORE_VAR:
        case OpCode::LOAD_GLOBAL:
        case OpCode::STORE_GLOBAL:
            return exactly(1, Kind::STRING_CONSTANT);
        case OpCode::DECLARE_VAR:
            return exactly(3, Kind::STRING_CONSTANT, Kind::STRING_CONSTANT, Kind::NUMBER);
        case OpCode::PUSH_BOOL:
            return exactly(1, Kind::NUMBER);
        case OpCode::STRING_BUILD:
            return exactly(1, Kind::STACK_VALUES);

        case OpCode::LOAD_LOCAL:
        case OpCode::ADD_INT_STORE_LOCAL:
        case OpCode::ARRAY_LENGTH_LOCAL:
            return exactly(1, Kind::LOCAL);
        case OpCode::STORE_LOCAL:  // the variable's name
            return lastOptional(2, Kind::LOCAL, Kind::STRING_CONSTANT);
        case OpCode::LOAD_STORE_LOCAL:
        case OpCode::LOAD_LOAD_ADD_INT:
        case OpCode::LOAD_LOAD_SUB_INT:
        case OpCode::LOAD_LOAD_MUL_INT:
            return exactly(2, Kind::LOCAL, Kind::LOCAL);

        default:
            return ofJumpsAndPlaces(opcode);
        }
    }

    bool isRuntimeOnly(OpCode opcode) noexcept
    {
        switch (opcode)
        {
        case OpCode::CALL_METHOD_CACHED:
        case OpCode::CALL_METHOD_POLY_CACHED:
        case OpCode::GET_FIELD_CACHED:
        case OpCode::SET_FIELD_CACHED:
        case OpCode::LOAD_VAR_CACHED:
        case OpCode::STORE_VAR_CACHED:
        case OpCode::ADD_INT_CONST:
        case OpCode::LOAD_LOCAL_CALL_CACHED:
        case OpCode::LOAD_LOCAL_CALL_POLY_CACHED:
        case OpCode::LOAD_LOCAL_GET_FIELD_CACHED:
        case OpCode::LOAD_LOCAL_INT:
        case OpCode::LOAD_LOCAL_FLOAT:
        case OpCode::LOAD_LOCAL_BOOL:
        case OpCode::LOAD_LOCAL_BOXED_INST:
        case OpCode::STORE_LOCAL_INT:
        case OpCode::STORE_LOCAL_FLOAT:
        case OpCode::STORE_LOCAL_BOOL:
        case OpCode::STORE_LOCAL_BOXED_INST:
        // Emitted by trySpecializeBitwise.
        case OpCode::BITWISE_AND_INT:
        case OpCode::BITWISE_OR_INT:
        case OpCode::BITWISE_XOR_INT:
        case OpCode::LEFT_SHIFT_INT:
        case OpCode::RIGHT_SHIFT_INT:
        case OpCode::BITWISE_NOT_INT:
            return true;
        default:
            return false;
        }
    }
}
