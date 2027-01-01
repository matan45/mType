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
                calls.push_back({activation.function, program, 0});
            }
            const auto* sites = activation.context->jitCodeCache->callSitesOf(activation.code);
            if (!sites) return;

            const RunningCall recursion{calls.back().function, program, 0};
            bool isOutermost = true;
            for (const auto& frame : sites->runningFrames(reinterpret_cast<const void*>(activation.code),
                                                          activation.returnSlot))
            {
                if (!isOutermost) calls.push_back(recursion);
                isOutermost = false;
                for (const auto& place : frame)
                {
                    if (place.isInlined()) calls.push_back({&program->getFrameName(place.inlined), program, 0});
                    calls.back().instruction = place.instruction;
                }
            }
        }

        // The call of `stack[index]`; the last one is at `instruction`.
        RunningCall callOf(const VirtualMachine& vm, const std::vector<CallFrame>& stack, std::size_t index,
                           std::size_t instruction)
        {
            const auto& frame = stack[index];
            // A frame's returnAddress is the call instruction itself.
            if (index + 1 < stack.size()) instruction = stack[index + 1].returnAddress;
            return {&vm.frameName(frame), vm.programForFrame(frame), instruction};
        }

        std::size_t firstCall(const std::vector<CallFrame>& stack)
        {
            for (std::size_t index = stack.size(); index > 0; --index)
            {
                if (stack[index - 1].isResumed) return index - 1;
            }
            return 0;
        }
    }

    std::vector<RunningCall> runningCalls(const VirtualMachine& vm)
    {
        const auto& stack = vm.getCallStack();
        const std::size_t first = firstCall(stack);
        std::vector<RunningCall> calls;
        const auto activations = activationsOf(vm);
        calls.reserve(stack.size() + activations.size());
        auto next = activations.begin();
        while (next != activations.end() && (*next)->frames <= first) ++next;
        for (std::size_t index = first; index < stack.size(); ++index)
        {
            calls.push_back(callOf(vm, stack, index, vm.getInstructionPointer()));
            // Compiled code entered with this frame as the last one: it is this
            // frame's, or called by it. The code moves neither the VM's
            // instruction pointer nor writes a returnAddress.
            for (; next != activations.end() && (*next)->frames == index + 1; ++next) addCompiled(calls, **next);
        }
        return calls;
    }

    std::vector<RunningCall> waitingCalls(const VirtualMachine& vm)
    {
        std::vector<RunningCall> calls;
        for (const auto& waiting : vm.waitingExecutions())
        {
            for (std::size_t index = 0; index < waiting.frames->size(); ++index)
            {
                calls.push_back(callOf(vm, *waiting.frames, index, waiting.awaitAt));
            }
        }
        return calls;
    }

    std::optional<errors::SourceLocation> placeOf(const RunningCall& call)
    {
        const auto* location = call.program ? call.program->getSourceLocation(call.instruction) : nullptr;
        if (!location) return std::nullopt;
        return errors::SourceLocation(location->filename, location->line, location->column);
    }
}
