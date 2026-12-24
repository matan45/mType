#pragma once
#include "CompilerContext.hpp"
#include "../control/ExceptionContextManager.hpp"
#include "../control/LoopContextManager.hpp"
#include "../control/SwitchContextManager.hpp"

namespace vm::compiler::visitors
{
    /**
     * Hides the loops, switches and try statements around a function or lambda
     * while its body compiles: a `break` in the body does not leave a loop
     * around it, and a `return` does not run a finally block around it.
     */
    class ExitIsolation
    {
    public:
        explicit ExitIsolation(CompilerContext& context);
        ~ExitIsolation();
        ExitIsolation(const ExitIsolation&) = delete;
        ExitIsolation& operator=(const ExitIsolation&) = delete;

    private:
        CompilerContext& ctx;
        control::LoopContextManager loops;
        control::SwitchContextManager switches;
        control::ExceptionContextManager tries;
    };
}
