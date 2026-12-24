#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace vm::bytecode { class BytecodeProgram; }
namespace vm::runtime { class VirtualMachine; }

namespace vm::runtime::utils
{
    // MYT-743: a call that has not returned. Compiled code pushes no call frame
    // for a callee that is inlined, called by the function itself, or entered
    // from the interpreter; a stack trace shows them all the same.
    struct RunningCall
    {
        const std::string* function;
        const bytecode::BytecodeProgram* program;
        std::size_t instruction;  // the one it is at, in `program`
        bool startedNatively;     // CallFrame::startedNatively
    };

    // The outermost first.
    std::vector<RunningCall> runningCalls(const VirtualMachine& vm);
}
