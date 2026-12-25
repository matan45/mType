#pragma once
#include "CompilerContext.hpp"
#include "../../bytecode/ExceptionTable.hpp"

namespace vm::compiler::visitors
{
    // Adds a handler to the exception table of the function being compiled, or
    // of the script. The catch clauses of one try statement are tried in the
    // order they are added in.
    void addExceptionHandler(CompilerContext& ctx, const bytecode::ExceptionTableEntry& handler);
}
