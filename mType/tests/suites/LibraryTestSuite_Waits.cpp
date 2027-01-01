#include "LibraryTestSuite.hpp"
#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <string>
#include "../testFramework/InProcessLibraryConsumer.hpp"
#include "../testFramework/TempTestFiles.hpp"
#include "../testFramework/LibraryConsumerExe.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../vm/jit/JitCodeCache.hpp"
#include "../../vm/jit/JitProfiler.hpp"
#include "../../vm/jit/LoopProfiler.hpp"
#include "../../vm/jit/OSRManager.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// Awaits of pending promises inside a library's functions, called by code that
// is not async and goes on meanwhile: a method the host calls, and the main
// function of an exe. The event loop runs the rest once it has returned.
// Projects: wait-lib <- wait-consumer, and hot-wait-lib <- hot-wait-consumer,
// where compiled functions wait.
namespace tests::testSuite
{
    using namespace testFramework;
    using services::ScriptAPI;
    using services::ScriptInterpreter;

    namespace
    {
        // Built and run in the temporary folder.
        std::string projects() { return TempTestFiles::copyOf("library/projects"); }
        std::string consumerProject() { return projects() + "wait-consumer/WaitConsumer.mtproj"; }

        std::filesystem::path installWaitLibrary(RemoveOnExit& cleanup)
        {
            return installLibrary(projects() + "wait-lib/WaitLib.mtproj", projects() + "wait-consumer", cleanup);
        }

        void requireOutput(std::string output, const std::string& expected)
        {
            std::erase(output, '\r');
            if (output != expected)
                throw std::runtime_error("expected:\n" + expected + "printed:\n" + output);
        }
    }

    namespace
    {
        std::string hotConsumerProject() { return projects() + "hot-wait-consumer/HotWaitConsumer.mtproj"; }
        const std::string kHotOutput = "called true\nc150 c151 c152 c153 c154 P150 L150 P151 L151 P152 L152 "
                                       "P153 L153 P154 L154 sum 59830\n";

        std::filesystem::path installHotLibrary(RemoveOnExit& cleanup)
        {
            return installLibrary(projects() + "hot-wait-lib/HotWaitLib.mtproj", projects() + "hot-wait-consumer", cleanup);
        }

        bool isCompiled(const vm::runtime::VirtualMachine& vm, const std::string& function)
        {
            const auto programs = vm.getPrograms();
            return std::any_of(programs.begin(), programs.end(), [&](const auto* program) {
                return vm.getJitCodeCache()->contains(program->id(), function);
            });
        }

        // The library's function waits for a promise of the program, whose
        // function waits for one of the library.
        void checkCompiledFunctionsWait(ScriptInterpreter& interp)
        {
            const auto vm = interp.getVM();
            if (vm->isJitEnabled())
            {
                vm->getJitProfiler()->setHotThreshold(2);
                vm->getOSRManager()->getLoopProfiler().setOsrThreshold(3);
            }
            RemoveOnExit cleanup;
            const auto library = installHotLibrary(cleanup);
            requireOutput(runConsumerInProcess(interp, hotConsumerProject(), library, "App", "run", {}), kHotOutput);
            if (!vm->isJitEnabled()) return;
            for (const std::string function : {"Taker::take/Source,int", "Mine::next/int"})
            {
                if (!isCompiled(*vm, function)) throw std::runtime_error(function + " should be compiled");
            }
            if (vm->getCompiledSuspensions() < 10) throw std::runtime_error("ten compiled calls should have waited");
        }
    }

    void LibraryTestSuite::setupWaitTests()
    {
        addInterpreterCallbackTest("MYT-694 Compiled functions of a library and its program wait for each other", "",
                                   checkCompiledFunctionsWait);
        addCallbackTest("MYT-694 Compiled functions of a library and its program wait for each other (exe)", "",
            [](ScriptAPI&)
            {
                RemoveOnExit cleanup;
                installHotLibrary(cleanup);
                requireOutput(runConsumerExe(hotConsumerProject(), cleanup), kHotOutput);
            });
        addInterpreterCallbackTest("Await waits inside a library function called by the host", "",
            [](ScriptInterpreter& interp)
            {
                RemoveOnExit cleanup;
                const auto library = installWaitLibrary(cleanup);
                requireOutput(runConsumerInProcess(interp, consumerProject(), library, "App", "run", {}),
                              "settled true, calls 0\nvalue 47860\n");
            });
        addCallbackTest("Await waits inside a library function (exe)", "",
            [](ScriptAPI&)
            {
                RemoveOnExit cleanup;
                installWaitLibrary(cleanup);
                requireOutput(runConsumerExe(consumerProject(), cleanup),
                              "settled true, calls 0\nmain done true\nvalue 47860\nawaited 47860, calls 5\n");
            });
    }
}
