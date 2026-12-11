#pragma once
#include "ExecutionStrategy.hpp"
#include "../vm/bytecode/BytecodeProgram.hpp"
#include <memory>

namespace vm::compiler
{
    class BytecodeCompiler;
}

namespace vm::runtime
{
    class VirtualMachine;
}

namespace services
{
    class ImportResolver;
    class ScriptAPI;

    /**
     * Execution strategy for bytecode VM mode
     * Compiles AST to bytecode and executes on virtual machine
     */
    class BytecodeExecutionStrategy : public ExecutionStrategy
    {
    private:
        vm::compiler::BytecodeCompiler* compiler;
        std::shared_ptr<vm::runtime::VirtualMachine> vm;
        ImportResolver* importResolver;
        ScriptAPI* scriptAPI;  // For updating bytecode program reference

        // MYT-612: the last compiled program stays alive until the next run,
        // so ScriptAPI::callFunction after runScript finds the functions it
        // compiled. It was a stack local of execute(): calling a function of
        // a finished script read freed memory.
        std::unique_ptr<vm::bytecode::BytecodeProgram> currentProgram;

        // Helper for executing compiled bytecode program
        value::Value executeBytecodeProgram(const vm::bytecode::BytecodeProgram& program);

    public:
        BytecodeExecutionStrategy(vm::compiler::BytecodeCompiler* comp,
                                 std::shared_ptr<vm::runtime::VirtualMachine> virtualMachine,
                                 ImportResolver* resolver,
                                 ScriptAPI* api = nullptr);
        ~BytecodeExecutionStrategy() override = default;

        value::Value execute(ast::ASTNode* ast) override;
    };
}
