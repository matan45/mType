#pragma once
#include <cstddef>
#include <optional>
#include "../context/ExecutionContext.hpp"

namespace vm::runtime::utils
{
    // How many slots of the operand stack, from its localBase on, the locals
    // of `frame` take. They are reserved when the frame is entered; what an
    // expression pushes is above them. Nothing for a frame that `program`
    // does not know.
    std::optional<std::size_t> localSlotCount(const bytecode::BytecodeProgram& program, const CallFrame& frame);

    // Reserves them for a frame of `function` that is being entered; `this`
    // and the arguments, `pushed` slots, are on the stack already.
    void reserveLocals(StackManager& stack, const bytecode::BytecodeProgram::FunctionMetadata& function,
                       std::size_t pushed);
}
