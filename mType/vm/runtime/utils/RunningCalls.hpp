#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include "../../../errors/SourceLocation.hpp"

namespace vm::bytecode { class BytecodeProgram; }
namespace vm::runtime { class VirtualMachine; struct CallSite; }

namespace vm::runtime::utils
{
    // The function name of the frame of a script's own code.
    inline constexpr std::string_view SCRIPT_FUNCTION = "__script_main__";

    // MYT-743: a call that has not returned. Compiled code pushes no call frame
    // for a callee that is inlined, called by the function itself, or entered
    // from the interpreter; a stack trace shows them all the same.
    struct RunningCall
    {
        const std::string* function;
        const bytecode::BytecodeProgram* program;
        std::size_t instruction;  // the one it is at, in `program`
        // Of the first call, when its caller went on without it: where it was made.
        std::optional<errors::SourceLocation> madeAt = std::nullopt;
    };

    // The outermost first. The event loop runs a call on after an `await`, so
    // what is below it on the stack did not call it: those that await it, as
    // far as there are any, stand there instead.
    std::vector<RunningCall> runningCalls(const VirtualMachine& vm);

    // Where the function that runs now was called: the last but one of them.
    // Empty when nothing in the script called it.
    CallSite callSiteOfTopCall(const VirtualMachine& vm);

    // How many calls runningCalls() gives, without the script's own code and
    // what compiled code called without a call frame.
    std::size_t callDepth(const VirtualMachine& vm);

    // The same of the executions that wait at an `await` while the event loop
    // runs others: they are below the running ones.
    std::vector<RunningCall> waitingCalls(const VirtualMachine& vm);

    // Where `call` is.
    std::optional<errors::SourceLocation> placeOf(const RunningCall& call);
}
