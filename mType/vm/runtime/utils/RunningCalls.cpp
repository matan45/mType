#include "RunningCalls.hpp"

#include "../VirtualMachine.hpp"
#include "../../bytecode/BytecodeProgram.hpp"
#include "../../jit/JitActivation.hpp"
#include "../context/AsyncContinuation.hpp"
#include "../../../value/PromiseValue.hpp"
#include <algorithm>

namespace vm::runtime::utils
{
    namespace
    {
        using Activations = std::vector<const jit::JitActivation*>;

        // Those entered with at least `frames` call frames.
        Activations activationsOf(const VirtualMachine& vm, std::size_t frames)
        {
            Activations activations;
            for (const auto* activation = vm.getActivation(); activation && activation->frames >= frames;
                 activation = activation->outer)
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

        // The call that awaits the promise of `call`: the first, if several do.
        const AsyncContinuation* awaiterOf(const AsyncContinuation& call)
        {
            for (const auto& reaction : call.result()->pendingReactions())
            {
                const auto* awaiter = dynamic_cast<const AsyncContinuation*>(reaction.get());
                if (awaiter && awaiter->isWaiting()) return awaiter;
            }
            return nullptr;
        }

        // Where `call` was made, as far as its program is still loaded.
        std::optional<errors::SourceLocation> callSiteOf(const VirtualMachine& vm, const AsyncContinuation& call)
        {
            for (const auto* program : vm.getPrograms())
            {
                if (program->id() == call.callSite().program) return placeOf({nullptr, program, call.callSite().instruction});
            }
            return std::nullopt;
        }

        // `awaiter` as the caller of `call`: at the call if it made it, else
        // at its `await`.
        RunningCall awaiting(const VirtualMachine& vm, const AsyncContinuation& awaiter, const AsyncContinuation& call)
        {
            const auto& frame = awaiter.frame();
            const auto* program = vm.programForFrame(frame);
            const CallSite& site = call.callSite();
            const bool madeIt = site.program == program->id() && site.caller == frame.functionName;
            return {&vm.frameName(frame), program, madeIt ? site.instruction : awaiter.awaitAt()};
        }

        std::vector<RunningCall> awaitersOf(const VirtualMachine& vm, const AsyncContinuation* call)
        {
            // Two calls that await each other would go round for ever.
            constexpr std::size_t MOST_SHOWN = 1000;
            std::vector<RunningCall> calls;
            while (calls.size() < MOST_SHOWN)
            {
                const auto* awaiter = awaiterOf(*call);
                if (!awaiter) break;
                calls.push_back(awaiting(vm, *awaiter, *call));
                call = awaiter;
            }
            std::reverse(calls.begin(), calls.end());
            return calls;
        }

        // The last one that awaits `call`, or `call` itself.
        const AsyncContinuation& outermostOf(const AsyncContinuation& call)
        {
            constexpr std::size_t MOST_SHOWN = 1000;
            const auto* outermost = &call;
            for (std::size_t shown = 0; shown < MOST_SHOWN; ++shown)
            {
                const auto* awaiter = awaiterOf(*outermost);
                if (!awaiter) break;
                outermost = awaiter;
            }
            return *outermost;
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
        if (first < stack.size() && stack[first].isResumed) calls = awaitersOf(vm, vm.getResumed());
        const auto activations = activationsOf(vm, 0);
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
        if (first < stack.size() && stack[first].isResumed)
        {
            calls.front().madeAt = callSiteOf(vm, outermostOf(*vm.getResumed()));
        }
        return calls;
    }

    CallSite callSiteOfTopCall(const VirtualMachine& vm)
    {
        const auto& stack = vm.getCallStack();
        if (stack.size() < 2) return {};
        const std::size_t index = stack.size() - 2;
        std::vector<RunningCall> compiled;
        for (const auto* activation : activationsOf(vm, index + 1))
        {
            if (activation->frames != index + 1) continue;
            if (compiled.empty()) compiled.push_back(callOf(vm, stack, index, 0));
            addCompiled(compiled, *activation);
        }
        if (compiled.empty())
        {
            return {vm.programForFrame(stack[index])->id(), stack[index].functionName, stack.back().returnAddress};
        }
        const RunningCall& caller = compiled.back();
        return {caller.program->id(), caller.program->internFrameName(*caller.function), caller.instruction};
    }

    std::size_t callDepth(const VirtualMachine& vm)
    {
        const auto& stack = vm.getCallStack();
        if (stack.empty()) return 0;
        const std::size_t first = firstCall(stack);
        const auto awaiters = stack[first].isResumed ? awaitersOf(vm, vm.getResumed()) : std::vector<RunningCall>{};
        const std::string& outermost = awaiters.empty() ? vm.frameName(stack[first]) : *awaiters.front().function;
        return awaiters.size() + stack.size() - first - (outermost == SCRIPT_FUNCTION ? 1 : 0);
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
