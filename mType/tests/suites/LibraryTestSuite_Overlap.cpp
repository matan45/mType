#include "LibraryTestSuite.hpp"
#include <algorithm>
#include <stdexcept>
#include <string>
#include "AsyncCanaries.hpp"
#include "../testFramework/InProcessLibraryConsumer.hpp"
#include "../testFramework/LibraryConsumerExe.hpp"
#include "../testFramework/ParityRun.hpp"
#include "../testFramework/TempTestFiles.hpp"

// MYT-686: calls that wait at the same time, across a library and in a server.
// Projects: overlap-lib <- overlap-consumer.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace asyncCanaries;
    using services::ScriptAPI;

    namespace
    {
        const std::string kNetwork = "mType/tests/testFiles/network/";

        void checkOverlapExe(ScriptAPI&)
        {
            RemoveOnExit cleanup;
            const std::string projects = TempTestFiles::copyOf("library/projects");
            const std::string consumer = projects + "overlap-consumer/OverlapConsumer.mtproj";
            installLibrary(projects + "overlap-lib/OverlapLib.mtproj", projects + "overlap-consumer", cleanup);
            std::string output = runConsumerExe(consumer, cleanup);
            std::erase(output, '\r');
            const std::string expected = "called: lib1 lib2 app3 app4 both \n1 2 14 lib step 9\n"
                                         "then: lib1 lib2 app3 app4 both lib9 lib2+ app3+ app4+ lib1+ lib9+ \n";
            if (output != expected) throw std::runtime_error("expected:\n" + expected + "printed:\n" + output);
        }
    }

    void LibraryTestSuite::setupOverlapTests()
    {
        if (kDetach) addCallbackTest("MYT-686 Overlapping calls into a library (exe)", "", checkOverlapExe);
        else addSkippedTest("MYT-686 Overlapping calls into a library (exe)",
                            "canary, fails today: one call after the other (MYT-693). Fixture: library/projects/overlap-consumer");

        addOutputVerificationTest("MYT-686 Network Tests Of The Library", kNetwork + "pass/runNetworkTests.mt");
        addOutputVerificationTest("MYT-686 Server Handlers Overlap", kNetwork + "pass/serverHandlersOverlap.mt");
        if (kDetach) addOutputVerificationTest("MYT-686 A Server Keeps The Program Alive", kNetwork + "pass/serverKeepsProgramAlive.mt");
        else addSkippedTest("MYT-686 A Server Keeps The Program Alive",
                            "canary, fails today: the client's call ends before the script goes on (MYT-693). Fixture: " +
                                kNetwork + "pass/serverKeepsProgramAlive.mt");

        const std::string rejects = kNetwork + "error/serverHandlerRejectsAfterAwait.mt";
        if (kUnhandled)
            addCallbackTest("MYT-686 A Server Handler Rejects After An Await", "", [rejects](ScriptAPI&) {
                requireReport(rejects, {"error[", "IllegalStateException", "handler of hello",
                                        "serverHandlerRejectsAfterAwait.mt:15"});
            });
        else addSkippedTest("MYT-686 A Server Handler Rejects After An Await",
                            "canary, fails today: the rejection is lost, exit 0 (MYT-698). Fixture: " + rejects);
    }
}
