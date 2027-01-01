#include "BytecodeExecutor.hpp"
#include "../vm/bytecode/BytecodeProgram.hpp"
#include "../runtime/EventLoop.hpp"
#include "../vm/runtime/VirtualMachine.hpp"

namespace services
{
    value::Value BytecodeExecutor::executeProgram(
        std::shared_ptr<vm::runtime::VirtualMachine> vm,
        const vm::bytecode::BytecodeProgram& program)
    {
        value::Value result = vm->execute(program);
        // Nothing waits in a program without an `await`.
        if (program.hasAwaitInstructions())
        {
            vm->ensureEventLoop()->run();
            vm->finishScript();
        }
        return result;
    }
}
