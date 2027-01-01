#include "AwaitTestSuite.hpp"
#include <chrono>
#include <stdexcept>
#include <string>
#include "../../gc/GC.hpp"
#include "../testFramework/TestCase.hpp"
#include "../testFramework/TestRunner.hpp"

// MYT-683: a test that does not end fails by its name, and the next one runs.
namespace tests::testSuite
{
    using namespace testFramework;
    using services::ScriptInterpreter;

    namespace
    {
        const std::string kFiles = "mType/tests/testFiles/";

        void requireStopped(const std::string& file, TestType type, bool jitEnabled)
        {
            const auto interpreters = gc::GC::get()->rootCollectorCount();
            TestRunner runner("Deadline");
            TestCase endless("endless", kFiles + file, type);
            endless.setJitEnabled(jitEnabled);
            endless.setTimeLimit(std::chrono::milliseconds(300));
            runner.runTest(endless);
            if (endless.getStatus() != TestStatus::FAILED || endless.getErrorMessage() != "did not end within 300 ms")
                throw std::runtime_error(file + " was not stopped: " + endless.getErrorMessage());
            if (gc::GC::get()->rootCollectorCount() != interpreters)
                throw std::runtime_error("the interpreter of the stopped " + file + " is still alive");

            TestCase next("next", kFiles + "await/pass/asyncRejectionCaughtAtTopLevel.mt", TestType::OUTPUT_EXPECTED);
            next.setJitEnabled(jitEnabled);
            runner.runTest(next);
            if (next.getStatus() != TestStatus::PASSED)
                throw std::runtime_error("the test after " + file + " failed: " + next.getErrorMessage());
        }
    }

    void AwaitTestSuite::setupDeadlineTests()
    {
        for (const bool jitEnabled : {true, false})
        {
            const std::string tier = jitEnabled ? "" : " (--no-jit)";
            addInterpreterCallbackTest("MYT-683 a loop that always has work is stopped" + tier, "",
                [jitEnabled](ScriptInterpreter&) { requireStopped("harness/neverSettles.mt", TestType::OUTPUT_EXPECTED, jitEnabled); });
            addInterpreterCallbackTest("MYT-683 a script that never returns is stopped" + tier, "",
                [jitEnabled](ScriptInterpreter&) { requireStopped("harness/neverReturns.mt", TestType::OUTPUT_EXPECTED, jitEnabled); });
            // Below native code another loop runs the calls.
            addInterpreterCallbackTest("MYT-683 an endless method behind Method.invoke is stopped" + tier, "",
                [jitEnabled](ScriptInterpreter&) { requireStopped("harness/neverReturnsInInvoke.mt", TestType::OUTPUT_EXPECTED, jitEnabled); });
            addInterpreterCallbackTest("MYT-683 an endless toString() is stopped" + tier, "",
                [jitEnabled](ScriptInterpreter&) { requireStopped("harness/neverReturnsInToString.mt", TestType::OUTPUT_EXPECTED, jitEnabled); });
            // An expected error is not the interruption.
            addInterpreterCallbackTest("MYT-683 an endless error test fails" + tier, "",
                [jitEnabled](ScriptInterpreter&) { requireStopped("harness/neverReturns.mt", TestType::ERROR_EXPECTED, jitEnabled); });
        }
    }
}
