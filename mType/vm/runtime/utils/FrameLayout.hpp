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
}
