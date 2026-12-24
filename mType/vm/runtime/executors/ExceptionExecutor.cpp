#include "ExceptionExecutor.hpp"
#include "../../../value/ValueShim.hpp"
#include "../utils/UserThrow.hpp"
#include "../VirtualMachine.hpp"

namespace vm::runtime
{
    void ExceptionExecutor::handleThrow(const bytecode::BytecodeProgram::Instruction& /*instr*/)
    {
        const value::Value exceptionValue = context.stackManager->pop();
        // MYT-625: one implementation, shared with the JIT's jit_throw_value.
        utils::throwUserValue(*vm, context.program, context.instructionPointer, exceptionValue);
    }

    void ExceptionExecutor::handleRethrow(const bytecode::BytecodeProgram::Instruction& /*instr*/)
    {
        const value::Value exceptionValue = context.stackManager->pop();
        utils::rethrowUserValue(*vm, context.program, context.instructionPointer, exceptionValue);
    }
}
