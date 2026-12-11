#pragma once
#include "utils/ValueConcat.hpp"

namespace vm::runtime
{
    class VirtualMachine;

    /**
     * MYT-612: calls a script toString() for utils::ValueConcat (string
     * concatenation in both tiers, and print) through
     * VirtualMachine::callMethodFromJit, which runs it in a nested interpreter
     * loop and restores the VM's state, so it is safe from inside an
     * instruction handler or a JIT helper. A value object runs it on a
     * temporary instance, as every value-class method call does. A script
     * exception it throws propagates to the caller's try/catch.
     */
    class VmToStringInvoker final : public utils::ValueConcat::ToStringInvoker
    {
    public:
        explicit VmToStringInvoker(VirtualMachine& virtualMachine) : vm(virtualMachine) {}

        value::Value callToString(const value::Value& receiver) const override;

    private:
        VirtualMachine& vm;
    };
}
