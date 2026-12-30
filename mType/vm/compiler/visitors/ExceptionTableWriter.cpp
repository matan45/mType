#include "ExceptionTableWriter.hpp"

namespace vm::compiler::visitors
{
    void addExceptionHandler(CompilerContext& ctx, const bytecode::ExceptionTableEntry& handler)
    {
        // A function is registered before its body compiles.
        if (auto* handlers = ctx.program.exceptionTableOf(ctx.functionFrameManager.getCurrentFunctionName()))
        {
            handlers->addEntry(handler);
        }
    }
}
