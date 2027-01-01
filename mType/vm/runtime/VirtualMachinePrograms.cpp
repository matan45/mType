#include "VirtualMachine.hpp"
#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include "context/AsyncContinuation.hpp"
#include "../bytecode/BytecodeProgram.hpp"
#include "../jit/JitCodeCache.hpp"
#include "../jit/JitIteratorSlotCache.hpp"
#include "../jit/JitProfiler.hpp"
#include "../jit/OSRManager.hpp"
#include "../jit/ic/InlineCacheTable.hpp"

// The programs a VM runs: the main program (index 0) and the loaded libraries,
// and what goes with a program when it is replaced or unloaded.
namespace vm::runtime
{
    void VirtualMachine::setProgram(const bytecode::BytecodeProgram* prog)
    {
        // Only forget the OLD program's init state on swap. Library
        // entries in staticInitializedPrograms must survive a main-
        // program swap, otherwise loaded libraries get re-initialized
        // and any side effects (counter increments, registrations)
        // run twice.
        if (program != prog && program != nullptr)
        {
            staticInitializedPrograms.erase(program);
        }
        // MYT-718: a library loaded before any main program has slot 0; it
        // must keep a slot of its own.
        const bool libraryFirst = !loadedPrograms.empty() && loadedPrograms[0] && loadedPrograms[0] != program;
        program = prog;
        bumpProgramTag();  // MYT-549
        if (prog)
        {
            prog->markTakenByVm();  // MYT-645
        }
        if (executionCtx)
        {
            executionCtx->program = prog;
        }
        // Ensure main program is at index 0 in loadedPrograms
        if (loadedPrograms.empty() || libraryFirst)
        {
            const auto correct = [](CallFrame& frame) { ++frame.programIndex; };
            std::for_each(callStack.begin(), callStack.end(), correct);
            for (const auto& parked : parkedStacks) std::for_each(parked.frames->begin(), parked.frames->end(), correct);
            for (const auto& call : waitingCalls.all()) correct(call->frame());
            loadedPrograms.insert(loadedPrograms.begin(), prog);
        }
        else
        {
            loadedPrograms[0] = prog;
        }
        enterMainProgram(prog);
    }

    void VirtualMachine::enterMainProgram(const bytecode::BytecodeProgram* prog)
    {
        const uint32_t id = prog ? prog->id() : 0;
        if (mainProgramId != 0 && mainProgramId != id)
        {
            dropCompiledState();
            abandonCallsOfMain();
        }
        mainProgramId = id;
    }

    void VirtualMachine::abandonCallsOfMain()
    {
        script = nullptr;
        scriptFailure = nullptr;
        waitingCalls.abandonIf([](const CallFrame& frame) { return frame.programIndex == 0; },
                               "The async call was abandoned: its program was replaced or started again while it waited");
    }

    void VirtualMachine::addLoadedProgram(const bytecode::BytecodeProgram* prog)
    {
        if (prog)
        {
            prog->markTakenByVm();  // MYT-645
        }
        // MYT-556: index 0 is the main program (setProgram keeps it there).
        // A script that runs without setProgram has an empty list; a
        // library it loads (Library.load) must not take slot 0, or every
        // frame of the main program (programIndex 0) would return into
        // the library's code and end the run.
        if (loadedPrograms.empty() && program && program != prog)
        {
            loadedPrograms.push_back(program);
        }
        loadedPrograms.push_back(prog);
        bumpProgramTag();  // MYT-549
    }

    bool VirtualMachine::removeLoadedProgram(const bytecode::BytecodeProgram* prog)
    {
        // Never remove the main program
        if (prog == program)
        {
            return false;
        }
        const auto it = std::find(loadedPrograms.begin(), loadedPrograms.end(), prog);
        if (it == loadedPrograms.end())
        {
            return false;
        }
        const auto removed = static_cast<size_t>(it - loadedPrograms.begin());
        loadedPrograms.erase(it);
        // The later programs' indices moved: so do those of their frames,
        // active or put aside (cached ones are dropped below, resolved targets
        // by the tag, a lambda looks its program up).
        const auto correct = [removed](CallFrame& frame) {
            if (frame.programIndex > removed) --frame.programIndex;
        };
        std::for_each(callStack.begin(), callStack.end(), correct);
        for (const auto& parked : parkedStacks) std::for_each(parked.frames->begin(), parked.frames->end(), correct);
        for (const auto& call : waitingCalls.all()) correct(call->frame());
        bumpProgramTag();  // MYT-549
        forgetStaticInitializers(*prog);
        dropCompiledState();
        return true;
    }

    void VirtualMachine::forgetStaticInitializers(const bytecode::BytecodeProgram& prog)
    {
        staticInitializedPrograms.erase(&prog);
        for (const auto& name : prog.getStaticInitializerFunctions())
        {
            // A class another program defines too is still there, initialized.
            const std::string className = name.substr(0, name.find("::"));
            if (!environment || !environment->findClass(className))
            {
                executedStaticInitializers.erase(name);
            }
        }
    }

    bool VirtualMachine::isProgramRunning(const bytecode::BytecodeProgram* prog) const
    {
        const auto runs = [&](const std::vector<CallFrame>& frames) {
            return std::any_of(frames.begin(), frames.end(), [&](const CallFrame& frame) {
                return frame.programIndex < loadedPrograms.size() && loadedPrograms[frame.programIndex] == prog;
            });
        };
        return runs(callStack) || std::any_of(parkedStacks.begin(), parkedStacks.end(),
                                              [&](const auto& parked) { return runs(*parked.frames); });
    }

    void VirtualMachine::abandonCallsInto(const bytecode::BytecodeProgram& prog, const std::string& library)
    {
        waitingCalls.abandonIf([&](const CallFrame& frame) {
            return frame.programIndex < loadedPrograms.size() && loadedPrograms[frame.programIndex] == &prog;
        }, "The async call was abandoned: its library '" + library + "' was unloaded while it waited");
        nativeCallbacks.dropInto(prog, library);
    }

    bool VirtualMachine::isProgramSuspended(const bytecode::BytecodeProgram* prog) const
    {
        return waitingCalls.any([&](const CallFrame& frame) {
            return frame.programIndex < loadedPrograms.size() && loadedPrograms[frame.programIndex] == prog;
        });
    }

    std::vector<const bytecode::BytecodeProgram*> VirtualMachine::getPrograms() const
    {
        std::vector<const bytecode::BytecodeProgram*> programs = loadedPrograms;
        std::erase(programs, nullptr);
        if (program && std::find(programs.begin(), programs.end(), program) == programs.end())
        {
            programs.push_back(program);
        }
        return programs;
    }

    size_t VirtualMachine::indexOfProgram(const bytecode::BytecodeProgram* prog) const
    {
        for (size_t i = 0; i < loadedPrograms.size(); ++i)
        {
            if (loadedPrograms[i] == prog)
            {
                return i;
            }
        }
        return callStack.empty() ? 0 : callStack.back().programIndex;
    }

    void VirtualMachine::retainUntilIdle(std::shared_ptr<const void> object)
    {
        retained.push_back(std::move(object));
        releaseRetiredState();
    }

    // Compiled code and the inline caches go together: the code holds the
    // address of its caches, so neither may be retired without the other.
    void VirtualMachine::dropCompiledState()
    {
        if (jitCodeCache) jitCodeCache->retireAll();
        if (osrManager) osrManager->clear();
        if (jitProfiler) jitProfiler->reset();
        if (inlineCacheTable) inlineCacheTable->retireAll();
        jit::clearIteratorSlotCache();
        for (const auto* loaded : loadedPrograms)
        {
            if (loaded) loaded->clearCachedTargets();
        }
        releaseRetiredState();
    }

    void VirtualMachine::releaseRetiredState()
    {
        if (jitNativeDepth > 0 || (osrManager && osrManager->isRunning()))
        {
            return;
        }
        if (jitCodeCache) jitCodeCache->releaseRetired();
        if (inlineCacheTable) inlineCacheTable->releaseRetired();
        retained.clear();
    }
}
