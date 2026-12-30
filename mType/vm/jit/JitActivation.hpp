#pragma once

#include <cstddef>
#include <string>
#include "JitCodeCache.hpp"
#include "JitContext.hpp"
#include "../runtime/VirtualMachine.hpp"

namespace vm::jit
{
    // MYT-743: compiled code that C++ entered and that still runs. The VM links
    // them (VirtualMachine::getActivation), so that a stack trace finds the
    // calls that have no call frame (utils/RunningCalls.cpp).
    struct JitActivation
    {
        const JitActivation* outer;
        const JitContext* context;
        JitFunction code;
        // The compiled function, when it has no call frame of its own.
        const std::string* function;
        std::size_t frames;             // the call frames when it was entered
        std::size_t callerInstruction;  // the interpreter's, when it was entered
        const void* const* returnSlot;  // JitCodeCache::enter
    };

    // Every entry into compiled code. It does not throw: the code leaves an
    // error in context.pendingException.
    inline void runCompiled(JitFunction code, JitContext& context, const std::string* function = nullptr)
    {
        auto& vm = *context.vm;
        JitActivation activation{vm.getActivation(), &context, code, function,
                                 vm.getCallStack().size(), vm.getInstructionPointer(), nullptr};
        vm.setActivation(&activation);
        context.jitCodeCache->enter(code, context, activation.returnSlot);
        vm.setActivation(activation.outer);
    }
}
