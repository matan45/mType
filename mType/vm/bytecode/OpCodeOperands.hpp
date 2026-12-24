#pragma once
#include <array>
#include <cstdint>
#include "OpCode.hpp"

namespace vm::bytecode
{
    // What an operand of an instruction is.
    enum class OperandKind : uint8_t
    {
        NUMBER,           // stands for itself
        INT_CONSTANT,     // an index of the constant pool
        FLOAT_CONSTANT,
        STRING_CONSTANT,
        LOCAL,            // a slot of the function's frame
        TARGET,           // an instruction of the function to go on at
        FUNCTION,         // an index of the program's functions
        STACK_VALUES      // how many values the instruction takes from the stack
    };

    // The operands of an opcode. Those after the third are the variable part of
    // LAMBDA, SWITCH_STRING, BIND_TYPE_ARGS, STRUCT_HASH_INT and STRUCT_EQ_INT
    // (BytecodeVerifier_Lists.cpp).
    struct OpCodeOperands
    {
        uint8_t least = 0;
        uint8_t most = 0;
        std::array<OperandKind, 3> kinds{};
    };

    // For every opcode a .mtc can have (MYT-318: executors use the operands
    // without checking how many there are).
    OpCodeOperands operandsOf(OpCode opcode) noexcept;

    // Whether only the interpreter makes this opcode, by rewriting an
    // instruction it has run.
    bool isRuntimeOnly(OpCode opcode) noexcept;
}
