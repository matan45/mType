#pragma once

#include "../../../debugger/IScriptCalls.hpp"

namespace vm::runtime { class VirtualMachine; }

namespace vm::runtime::utils
{
    /**
     * MYT-757: the calls of a VM, for the debugger. One that waits at an
     * `await` is below those the event loop runs meanwhile, so that a step
     * over the `await` ends behind it.
     */
    class ScriptCalls : public debugger::IScriptCalls
    {
    public:
        explicit ScriptCalls(const VirtualMachine& vm);

        std::vector<debugger::CallFrame> frames() const override;
        int depth() const override;

    private:
        const VirtualMachine& vm;
    };
}
