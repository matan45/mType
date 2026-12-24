#include "RunningCalls.hpp"

#include "../VirtualMachine.hpp"
#include "../../bytecode/BytecodeProgram.hpp"
#include "../../jit/JitActivation.hpp"

namespace vm::runtime::utils
{
    namespace
    {
        using Activations = std::vector<const jit::JitActivation*>;

        Activations activationsOf(const VirtualMachine& vm)
        {
            Activations activations;
            for (const auto* activation = vm.getActivation(); activation; activation = activation->outer)
            {
                activations.push_back(activation);
            }
            return {activations.rbegin(), activations.rend()};
        }

        // The calls inside of compiled code. Its own function is the last of
        // `calls`, or is added when it has no call frame.
        void addCompiled(std::vector<RunningCall>& calls, const jit::JitActivation& activation)
        {
            const auto* program = activation.context->program;
            if (activation.function)
            {
                calls.back().instruction = activation.callerInstruction;
                calls.push_back({activation.function, program, 0, false});
            }
            const auto* sites = activation.context->jitCodeCache->callSitesOf(activation.code);
            if (!sites) return;

            const RunningCall recursion{calls.back().function, program, 0, false};
            bool isOutermost = true;
            for (const auto& frame : sites->runningFrames(reinterpret_cast<const void*>(activation.code),
                                                          activation.returnSlot))
            {
                if (!isOutermost) calls.push_back(recursion);
                isOutermost = false;
                for (const auto& place : frame)
                {
                    if (place.isInlined()) calls.push_back({&program->getFrameName(place.inlined), program, 0, false});
                    calls.back().instruction = place.instruction;
                }
            }
        }
    }

    std::vector<RunningCall> runningCalls(const VirtualMachine& vm)
    {
        std::vector<RunningCall> calls;
        const auto& stack = vm.getCallStack();
        const auto activations = activationsOf(vm);
        calls.reserve(stack.size() + activations.size());
        auto next = activations.begin();
        for (std::size_t index = 0; index < stack.size(); ++index)
        {
            const auto& frame = stack[index];
            // A frame's returnAddress is the call instruction itself.
            const std::size_t instruction =
                index + 1 < stack.size() ? stack[index + 1].returnAddress : vm.getInstructionPointer();
            calls.push_back({&vm.frameName(frame), vm.programForFrame(frame), instruction, frame.startedNatively});
            // Compiled code entered with this frame as the last one: it is this
            // frame's, or called by it. The code moves neither the VM's
            // instruction pointer nor writes a returnAddress.
            for (; next != activations.end() && (*next)->frames == index + 1; ++next) addCompiled(calls, **next);
        }
        return calls;
    }
}
