#pragma once

namespace vm::runtime
{
    class VirtualMachine;
}

namespace services
{
    /**
     * @brief Runs what a program has left on the event loop, until it ends
     *
     * Every way to run a whole program calls it after the program's own code:
     * a script, compiled bytecode and a built executable. Does nothing, and
     * makes no event loop, for a program without async work.
     *
     * Throws the error that ended the program after its own code had waited,
     * the first rejection nobody handled (with a handler of the host set, that
     * one hears of it and the program goes on), or that an `await` would never
     * end because nothing is left that could settle its promise. Past
     * VirtualMachine::setProgramBudget() it throws too.
     */
    void runToEnd(vm::runtime::VirtualMachine& vm);
}
