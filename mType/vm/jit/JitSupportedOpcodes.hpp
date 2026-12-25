#pragma once
#include "../bytecode/OpCode.hpp"

namespace vm::jit
{
    // The opcodes a function or a loop may contain to be compiled.
    bool supportsOpcode(bytecode::OpCode opcode);

    // The opcodes a callee may contain to be inlined into compiled code:
    // every one that has an emitter, but LAMBDA. The inliner adds its own
    // refusals (InlineAnalysis.cpp).
    bool canInlineOpcode(bytecode::OpCode opcode);
}
