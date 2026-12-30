#include "LibraryTestSuite.hpp"
#include <filesystem>
#include <stdexcept>
#include <string>
#include "../testFramework/InProcessLibraryConsumer.hpp"
#include "../testFramework/TempTestFiles.hpp"
#include "../testFramework/LibraryConsumerExe.hpp"
#include "../../services/ScriptInterpreter.hpp"

// Awaits of pending promises inside a library's functions. In process the
// host calls a method that is not async, so the wait has no task to suspend;
// in the exe the program runs as a task that is suspended while a library's
// function is the innermost frame. Projects: wait-lib <- wait-consumer.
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
        const std::string kRunOutput = "settled true, calls 5\nvalue 47860\n";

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

    void LibraryTestSuite::setupWaitTests()
    {
        addInterpreterCallbackTest("Await waits inside a library function called by the host", "",
            [](ScriptInterpreter& interp)
            {
                RemoveOnExit cleanup;
                const auto library = installWaitLibrary(cleanup);
                requireOutput(runConsumerInProcess(interp, consumerProject(), library, "App", "run", {}), kRunOutput);
            });
        addCallbackTest("Await waits inside a library function (exe)", "",
            [](ScriptAPI&)
            {
                RemoveOnExit cleanup;
                installWaitLibrary(cleanup);
                requireOutput(runConsumerExe(consumerProject(), cleanup), kRunOutput + "awaited 47860, calls 5\nmain done true\n");
            });
    }
}
