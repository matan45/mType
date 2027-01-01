#include "LibraryTestSuite.hpp"
#include <algorithm>
#include <stdexcept>
#include <string>
#include "../testFramework/InProcessLibraryConsumer.hpp"
#include "../testFramework/LibraryConsumerExe.hpp"
#include "../testFramework/ParityRun.hpp"
#include "../testFramework/TempTestFiles.hpp"

// MYT-686: calls that wait at the same time, across a library and in a server.
// Projects: overlap-lib <- overlap-consumer.
namespace tests::testSuite
{
    using namespace testFramework;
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
        addCallbackTest("MYT-686 Overlapping calls into a library (exe)", "", checkOverlapExe);

        addOutputVerificationTest("MYT-686 Network Tests Of The Library", kNetwork + "pass/runNetworkTests.mt");
        addOutputVerificationTest("MYT-686 Server Handlers Overlap", kNetwork + "pass/serverHandlersOverlap.mt");
        addOutputVerificationTest("MYT-686 A Server Keeps The Program Alive", kNetwork + "pass/serverKeepsProgramAlive.mt");

        const std::string rejects = kNetwork + "error/serverHandlerRejectsAfterAwait.mt";
        addCallbackTest("MYT-686 A Server Handler Rejects After An Await", "", [rejects](ScriptAPI&) {
            requireReport(rejects, {"error[", "IllegalStateException", "handler of hello",
                                    "serverHandlerRejectsAfterAwait.mt:15"});
        });
    }
}
