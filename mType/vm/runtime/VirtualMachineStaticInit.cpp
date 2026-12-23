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
        for (const auto& initializerName : bytecodeProgram.getStaticInitializerFunctions())
        {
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

        // An await of a pending promise stops the loop below, instead of
        // suspending the script the initializer runs on top of.
        const RestoreOnExit modeRestorer(inInteropAsyncMode);
        inInteropAsyncMode = true;
        (void)utils::runInteropCall(*this, [&](const NestedEntry& entry, std::optional<std::exception_ptr>& escaped) {
            requireNativeStackForInterop();  // MYT-642
            enterResolvedFrame(target, nullptr, {}, entry.ip);
            if (!runInitializerFrame(entry.depth, target.definingClassName, escaped))
            {
                std::rethrow_exception(std::move(*escaped));  // to the interop call's handlers
            }
            restoreNestedEntry(entry);
            return value::Value(std::monostate{});
        });
    }

    bool VirtualMachine::runInitializerFrame(size_t depth, const std::string& className,
                                             std::optional<std::exception_ptr>& escaped)
    {
        try
        {
            if (!runNestedLoop(depth, /*stopOnAwait=*/true, /*countInstructions=*/true, escaped)) return false;
            if (suspendedByAwait)
            {
                suspendedByAwait = false;
                interopAwaitedPromise = nullptr;
                --instructionPointer;  // the AWAIT advanced it
                throw errors::RuntimeException("Static initializer of class '" + className +
                                               "' awaits a promise that is not settled");
            }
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

    void VirtualMachine::runStaticInitializersForLoadedPrograms()
    {
        // The libraries first, in the order they were loaded: dependencies
        // before what needs them. Looked up again each time, as an initializer
        // may load or unload libraries.
        while (const auto* library = nextUninitializedLibrary())
        {
            runStaticInitializers(*library);
        }
        if (program)
        {
            runStaticInitializers(*program);
        }
    }
}
