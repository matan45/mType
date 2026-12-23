#include "LibraryTestSuite.hpp"
#include <filesystem>
#include <stdexcept>
#include <string>
#include "../testFramework/InProcessLibraryConsumer.hpp"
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
        const std::string kProjects = "mType/tests/testFiles/library/projects/";
        const std::string kConsumer = kProjects + "wait-consumer/WaitConsumer.mtproj";
        const std::string kRunOutput = "settled true, calls 5\nvalue 47860\n";

        std::filesystem::path installWaitLibrary(RemoveOnExit& cleanup)
        {
            return installLibrary(kProjects + "wait-lib/WaitLib.mtproj", kProjects + "wait-consumer", cleanup);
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
                requireOutput(runConsumerInProcess(interp, kConsumer, library, "App", "run", {}), kRunOutput);
            });
        addCallbackTest("Await waits inside a library function (exe)", "",
            [](ScriptAPI&)
            {
                RemoveOnExit cleanup;
                installWaitLibrary(cleanup);
                requireOutput(runConsumerExe(kConsumer, cleanup), kRunOutput + "awaited 47860, calls 5\nmain done true\n");
            });
    }
}
