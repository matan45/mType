#include "FrameLayout.hpp"

namespace vm::runtime::utils
{
    std::optional<std::size_t> localSlotCount(const bytecode::BytecodeProgram& program, const CallFrame& frame)
    {
        if (const auto* function = program.getFunctionMeta(frame.functionName))
        {
            return function->localCount;
        }
        // The top-level code is not registered as a function; the compiler
        // publishes its count by itself.
        if (program.getFrameName(frame.functionName) == "__script_main__")
        {
            return program.getTopLevelLocalCount();
        }
        return std::nullopt;
    }

    void reserveLocals(StackManager& stack, const bytecode::BytecodeProgram::FunctionMetadata& function,
                       std::size_t pushed)
    {
        for (std::size_t slot = pushed; slot < function.localCount; ++slot)
        {
            stack.push(std::monostate{});
        }
    }
}
