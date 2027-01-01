#include "LibraryTestSuite.hpp"
#include <filesystem>
#include <stdexcept>
#include <string>
#include "../testFramework/InProcessLibraryConsumer.hpp"
#include "../testFramework/TempTestFiles.hpp"
#include "../testFramework/LibraryConsumerExe.hpp"
#include "../../services/ScriptInterpreter.hpp"

// Awaits of pending promises inside a library's functions, called by code that
// is not async and goes on meanwhile: a method the host calls, and the main
// function of an exe. The event loop runs the rest once it has returned.
// Projects: wait-lib <- wait-consumer.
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

    void LibraryTestSuite::setupWaitTests()
    {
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
