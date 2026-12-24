#pragma once
#include "../context/ExecutionContext.hpp"
#include "../../../errors/RuntimeException.hpp"
#include "../../../errors/UserException.hpp"

namespace vm::runtime
{
    class VirtualMachine;

    /**
     * Executes exception handling opcodes: CATCH, FINALLY, THROW, RETHROW.
     *
     * The search for a handler is ExceptionHandler's; it enters at a CATCH or
     * a FINALLY, with the exception as the only operand of the frame.
     */
    class ExceptionExecutor
    {
    public:
        ExceptionExecutor(ExecutionContext& ctx, VirtualMachine* vmPtr)
            : context(ctx), vm(vmPtr) {}
        ~ExceptionExecutor() = default;

        // CATCH <type> <stack-object scopes open around the try>
        void handleCatch(const bytecode::BytecodeProgram::Instruction& instr)
        {
            leaveStackObjectScopes(instr.inlineOperands[1]);
        }

        // FINALLY <stack-object scopes open around the try>
        void handleFinally(const bytecode::BytecodeProgram::Instruction& instr)
        {
            leaveStackObjectScopes(instr.inlineOperands[0]);
        }

        [[noreturn]] void handleThrow(const bytecode::BytecodeProgram::Instruction& instr);
        [[noreturn]] void handleRethrow(const bytecode::BytecodeProgram::Instruction& instr);

    private:
        ExecutionContext& context;
        VirtualMachine* vm;

        // The exception left the try block without its STACK_SCOPE_LEAVEs.
        void leaveStackObjectScopes(size_t depth)
        {
            if (!context.callStack.empty()) context.callStack.back().unwindStackObjectScopes(depth);
        }
    };
}
