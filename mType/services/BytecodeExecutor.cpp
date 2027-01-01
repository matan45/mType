#include "BytecodeExecutor.hpp"
#include "ProgramEnd.hpp"
#include "../vm/runtime/VirtualMachine.hpp"

namespace services
{
    value::Value BytecodeExecutor::executeProgram(
        std::shared_ptr<vm::runtime::VirtualMachine> vm,
        const vm::bytecode::BytecodeProgram& program)
    {
        vm->beginProgram();
        value::Value result = vm->execute(program);
        runToEnd(*vm);
        return result;
    }
}
