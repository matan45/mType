#include "ExceptionExecutor.hpp"
#include "../../../value/ValueShim.hpp"
#include "../utils/UserThrow.hpp"
#include "../VirtualMachine.hpp"

namespace vm::runtime
{
    // MYT-320: marker handlers (TryBegin/TryEnd/Catch/Finally) live inline in
    // the header. Only handleThrow stays here; it is exception-cold.

    void ExceptionExecutor::handleThrow(const bytecode::BytecodeProgram::Instruction& instr)
    {
        (void)instr;
        value::Value exceptionValue = context.stackManager->pop();
        // MYT-625: one implementation, shared with the JIT's jit_throw_value.
        utils::throwUserValue(*vm, context.program, context.instructionPointer, exceptionValue);
    }
}
