#include "ExceptionTableWriter.hpp"
#include <string>

namespace vm::compiler::visitors
{
    void addExceptionHandler(CompilerContext& ctx, const bytecode::ExceptionTableEntry& handler)
    {
        const std::string functionName = ctx.functionFrameManager.getCurrentFunctionName();
        if (functionName.empty())
        {
            ctx.program.getGlobalExceptionTable().addEntry(handler);
            return;
        }
        // Registered before its body compiles.
        auto* metadata = const_cast<bytecode::BytecodeProgram::FunctionMetadata*>(
            ctx.program.getFunction(functionName));
        if (metadata)
        {
            metadata->exceptionTable.addEntry(handler);
        }
    }
}
