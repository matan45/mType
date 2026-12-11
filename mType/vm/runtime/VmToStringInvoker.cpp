#include "VmToStringInvoker.hpp"
#include <vector>
#include "VirtualMachine.hpp"

namespace vm::runtime
{
    // callMethodFromJit runs the method in a nested interpreter loop and
    // restores the VM's state, for a heap object, a stack-promoted object and
    // a value object (on a temporary instance) alike. invokeMethod was tried
    // first: after a toString() that threw was caught by the caller, a later
    // concatenation in the same loop read misaligned operands.
    value::Value VmToStringInvoker::callToString(const value::Value& receiver) const
    {
        return vm.callMethodFromJit(receiver, "toString", std::vector<value::Value>{});
    }
}
