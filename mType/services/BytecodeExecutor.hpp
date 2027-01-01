#pragma once
#include "../value/ValueType.hpp"
#include "../vm/bytecode/BytecodeProgram.hpp"
#include <memory>

namespace vm::runtime
{
    class VirtualMachine;
}

namespace services
{
    // Runs a whole program: its own code, then what it left on the event loop
    // (ProgramEnd.hpp).
    class BytecodeExecutor
    {
    public:
        // Gives the value of the program's own code; throws what ended it.
        static value::Value executeProgram(
            std::shared_ptr<vm::runtime::VirtualMachine> vm,
            const vm::bytecode::BytecodeProgram& program);
    };
}
