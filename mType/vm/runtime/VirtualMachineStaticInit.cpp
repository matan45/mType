#include "VirtualMachine.hpp"
#include <algorithm>
#include <cstddef>
#include <exception>
#include <optional>
#include <string>
#include <utility>
#include "../bytecode/BytecodeProgram.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../errors/ScriptException.hpp"
#include "utils/InteropCallShell.hpp"
#include "utils/ResolvedCallTarget.hpp"

// The static initializers of the programs a VM runs.
namespace vm::runtime
{
    namespace
    {
        // "<ClassName>::<static_init>$static"
        std::string classOfInitializer(const std::string& initializerName)
        {
            const size_t separator = initializerName.find("::");
            return separator == std::string::npos ? std::string() : initializerName.substr(0, separator);
        }

        template <typename T>
        class RestoreOnExit
        {
        public:
            explicit RestoreOnExit(T& variable) : variable(variable), saved(variable) {}
            ~RestoreOnExit() { variable = saved; }
            RestoreOnExit(const RestoreOnExit&) = delete;
            RestoreOnExit& operator=(const RestoreOnExit&) = delete;

        private:
            T& variable;
            T saved;
        };
    }

    // The program's entry in runningInitializers.
    class VirtualMachine::RunningScope
    {
    public:
        RunningScope(std::vector<RunningInitializer>& all, const bytecode::BytecodeProgram* program, size_t parked)
            : running(all) { running.push_back({program, std::string(), parked}); }
        ~RunningScope() { running.pop_back(); }
        RunningScope(const RunningScope&) = delete;
        RunningScope& operator=(const RunningScope&) = delete;

    private:
        std::vector<RunningInitializer>& running;
    };

    bool VirtualMachine::isInitializationWaiting(const bytecode::BytecodeProgram& prog) const
    {
        return std::any_of(runningInitializers.begin(), runningInitializers.end(), [&](const auto& running) {
            return running.program == &prog && running.parkedBelow < parkedStacks.size();
        });
    }

    bool VirtualMachine::isInitializationUnfinished(const bytecode::BytecodeProgram& prog) const
    {
        return !runningInitializers.empty() &&
            (staticInitializedPrograms.count(&prog) == 0 ||
             std::any_of(runningInitializers.begin(), runningInitializers.end(),
                         [&](const auto& running) { return running.program == &prog; }));
    }

    void VirtualMachine::requireNotWaiting(const std::string& initializerName) const
    {
        for (const auto& running : runningInitializers)
        {
            if (running.name == initializerName && running.parkedBelow < parkedStacks.size())
            {
                throw errors::RuntimeException("class '" + classOfInitializer(initializerName) +
                                               "' is not ready: another task waits in its static initializer");
            }
        }
    }

    void VirtualMachine::runStaticInitializers(const bytecode::BytecodeProgram& bytecodeProgram)
    {
        bytecodeProgram.markTakenByVm();  // MYT-645
        // Idempotency check first — return immediately for an already-
        // initialized program without touching `program` or executionCtx.
        if (staticInitializedPrograms.count(&bytecodeProgram) > 0)
        {
            return;
        }
        const bool isLoaded =
            std::find(loadedPrograms.begin(), loadedPrograms.end(), &bytecodeProgram) != loadedPrograms.end();
        if (!isLoaded && program != &bytecodeProgram)
        {
            setProgram(&bytecodeProgram);
        }

        // Now, not at the end: an initializer that loads a library comes here
        // again for every program that is not initialized yet.
        staticInitializedPrograms.insert(&bytecodeProgram);
        const RunningScope running(runningInitializers, &bytecodeProgram, parkedStacks.size());
        for (const auto& initializerName : bytecodeProgram.getStaticInitializerFunctions())
        {
            if (executedStaticInitializers.count(initializerName) > 0) requireNotWaiting(initializerName);
            runningInitializers.back().name = initializerName;
            // MYT-325: skip duplicates when the same class lives in multiple
            // loaded programs (e.g. embedded main bytecode plus a sidecar
            // .mtcLib that also defines the class). The synthetic name is
            // identical across every program carrying that class.
            if (scriptInitializes(bytecodeProgram, initializerName) ||
                !executedStaticInitializers.insert(initializerName).second)
            {
                continue;
            }
            try
            {
                runStaticInitializer(bytecodeProgram, initializerName);
            }
            catch (...)
            {
                // Not initialized: a later call must not take it for ready.
                executedStaticInitializers.erase(initializerName);
                staticInitializedPrograms.erase(&bytecodeProgram);
                throw;
            }
        }
    }

    // MYT-719: a program that runs from its top-level code initializes its
    // classes there, at their declarations. A library that has one of them
    // too would reset the fields the program is using.
    bool VirtualMachine::scriptInitializes(const bytecode::BytecodeProgram& bytecodeProgram,
                                           const std::string& initializerName) const
    {
        return program && program != &bytecodeProgram && program->id() == scriptProgramId &&
            program->getFunction(initializerName) != nullptr;
    }

    // As an interop call, on top of whatever runs: a script's loadLibrary()
    // comes here from native code, with the script's frames below.
    void VirtualMachine::runStaticInitializer(const bytecode::BytecodeProgram& bytecodeProgram,
                                              const std::string& initializerName)
    {
        utils::ResolvedCallTarget target;
        target.program = &bytecodeProgram;
        target.function = bytecodeProgram.getFunction(initializerName);
        if (!target.function)
        {
            throw errors::RuntimeException("Static initializer '" + initializerName + "' has no bytecode");
        }
        target.frameName = bytecodeProgram.internFrameName(initializerName);
        target.definingClassName = classOfInitializer(initializerName);
        const auto slot = std::find(loadedPrograms.begin(), loadedPrograms.end(), &bytecodeProgram);
        target.programIndex = slot == loadedPrograms.end() ? 0 : static_cast<size_t>(slot - loadedPrograms.begin());

        // A library may be initialized before there is a main program.
        if (!executionCtx || !controlFlowExecutor) ensureExecutors();
        const RestoreOnExit programRestorer(program);
        if (!program) program = &bytecodeProgram;

        (void)utils::runInteropCall(*this, [&](const NestedEntry& entry, std::optional<std::exception_ptr>& escaped) {
            requireNativeStackForInterop();  // MYT-642
            enterResolvedFrame(target, nullptr, std::span<const value::Value>{}, entry.ip);
            if (!runInitializerFrame(entry.depth, escaped))
            {
                std::rethrow_exception(std::move(*escaped));  // to the interop call's handlers
            }
            restoreNestedEntry(entry);
            return value::Value(std::monostate{});
        });
    }

    bool VirtualMachine::runInitializerFrame(size_t depth, std::optional<std::exception_ptr>& escaped)
    {
        try
        {
            // An await in it waits here, while other tasks run.
            if (!runNestedLoop(depth, /*countInstructions=*/true, escaped)) return false;
            requireFramesUnwound(depth);  // MYT-636
            return true;
        }
        catch (errors::ScriptException& e)
        {
            // An engine error without a place: here. The interop shell only
            // knows the call sites, the first of which is the loadLibrary().
            const auto* loc = executionCtx->program->getSourceLocation(instructionPointer);
            if (loc) e.setLocation(errors::SourceLocation(loc->filename, loc->line, loc->column));
            escaped.emplace(std::current_exception());
            return false;
        }
    }

    const bytecode::BytecodeProgram* VirtualMachine::nextUninitializedLibrary() const
    {
        const auto next = std::find_if(loadedPrograms.begin(), loadedPrograms.end(), [this](const auto* loaded) {
            return loaded && loaded != program && staticInitializedPrograms.count(loaded) == 0;
        });
        return next == loadedPrograms.end() ? nullptr : *next;
    }

    void VirtualMachine::runStaticInitializersOfLibraries()
    {
        // In the order they were loaded: dependencies before what needs them.
        // Looked up again each time, as an initializer may load or unload
        // libraries.
        while (const auto* library = nextUninitializedLibrary())
        {
            runStaticInitializers(*library);
        }
    }

    void VirtualMachine::runStaticInitializersForLoadedPrograms()
    {
        runStaticInitializersOfLibraries();
        if (program)
        {
            runStaticInitializers(*program);
        }
    }
}
