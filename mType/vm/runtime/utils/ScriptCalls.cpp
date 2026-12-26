#include "ScriptCalls.hpp"

#include <cstddef>
#include <string>
#include <vector>

#include "RunningCalls.hpp"
#include "../VirtualMachine.hpp"
#include "../../../debugger/DebugContext.hpp"
#include "../../../debugger/DebuggerConstants.hpp"

namespace vm::runtime::utils
{
    namespace
    {
        // The script's own code is the first frame of its execution.
        std::size_t callsIn(const VirtualMachine& vm, const std::vector<CallFrame>& stack)
        {
            const bool isScript = !stack.empty() && vm.frameName(stack.front()) == SCRIPT_FUNCTION;
            return stack.size() - (isScript ? 1 : 0);
        }
    }

    ScriptCalls::ScriptCalls(const VirtualMachine& vm)
        : vm(vm)
    {
    }

    std::vector<debugger::CallFrame> ScriptCalls::frames() const
    {
        std::vector<debugger::CallFrame> frames;
        for (const auto& calls : {waitingCalls(vm), runningCalls(vm)})
        {
            for (const auto& call : calls)
            {
                const std::string name = *call.function == SCRIPT_FUNCTION
                    ? debugger::constants::SCRIPT_FRAME : *call.function;
                // The place where native code started an async call is not
                // known: a frame without a file is shown without a source.
                frames.emplace_back(name, placeOf(call).value_or(errors::SourceLocation("", 0, 0)),
                                    static_cast<int>(frames.size()));
            }
        }
        return frames;
    }

    int ScriptCalls::depth() const
    {
        std::size_t depth = callsIn(vm, vm.getCallStack());
        for (const auto& waiting : vm.waitingExecutions())
        {
            depth += callsIn(vm, *waiting.frames);
        }
        return static_cast<int>(depth);
    }
}
