#include "ExeTestSuite.hpp"

#include <fstream>
#include <stdexcept>
#include <string>
#include "../testFramework/LibraryConsumerExe.hpp"
#include "../testFramework/TempTestFiles.hpp"
#include "../testFramework/TestCase.hpp"
#include "../testFramework/TestRunner.hpp"

// The exit code of a built program counts, not only what it prints.
namespace tests::testSuite
{
    using namespace testFramework;
    using services::ScriptAPI;

    namespace
    {
        // MYT-683: a program that prints what its test expects and then ends
        // with an error fails the test. (The test passed.)
        void checkErrorAfterExpectedOutput(ScriptAPI&)
        {
            const std::string folder = TempTestFiles::copyOf("exe") + "failsAfterOutput/";
            const std::string project = folder + "FailsAfterOutputExe.mtproj";
            {
                RemoveOnExit cleanup;
                const ProgramRun run = runProjectExe(project, cleanup);
                if (run.exitCode != 1 || !run.output.starts_with("result 7"))
                    throw std::runtime_error("exit code " + std::to_string(run.exitCode) + ", printed:\n" + run.output);
                // The report names the temporary folder.
                std::ofstream(folder + "FailsAfterOutputExe.expected", std::ios::binary) << run.output;
            }
            TestCase test("fails after its output", project, TestType::EXE_TEST);
            TestRunner("Exit code").runTest(test);
            if (test.getStatus() != TestStatus::FAILED ||
                !test.getErrorMessage().starts_with("The program failed after the expected output (exit code: "))
                throw std::runtime_error("the exe test of a program that fails says: " + test.getErrorMessage());
        }

        void checkAsyncMainFails(ScriptAPI&)
        {
            RemoveOnExit cleanup;
            const std::string project = TempTestFiles::copyOf("exe") + "asyncMainFails/AsyncMainFailsExe.mtproj";
            const ProgramRun run = runProjectExe(project, cleanup);
            if (run.exitCode == 0) throw std::runtime_error("exit code 0, printed:\n" + run.output);
            for (const std::string text : {"main starts", "error[", "IllegalStateException", "main failed late", "Main.mt:11"})
            {
                if (run.output.find(text) == std::string::npos)
                    throw std::runtime_error("'" + text + "' is missing in:\n" + run.output);
            }
        }
    }

    void ExeTestSuite::addExitCodeTests()
    {
        addCallbackTest("MYT-683 An Exe Test Needs Exit Code 0", "", checkErrorAfterExpectedOutput);
        addExeTest("MYT-686 An Async Main Waits For Overlapping Calls",
                   TempTestFiles::copyOf("exe") + "asyncWaits/AsyncWaitsExe.mtproj");
        addCallbackTest("MYT-687 An Async Main Fails After A Wait", "", checkAsyncMainFails);
    }
}
