#include "AwaitTestSuite.hpp"
#include <string>
#include <vector>
#include "AsyncCanaries.hpp"
#include "../testFramework/ParityRun.hpp"

// Async code that must end with an error (MYT-683, MYT-687, MYT-698): what the
// script printed before, the text of the error and its place, on both tiers.
namespace tests::testSuite
{
    using namespace asyncCanaries;
    using services::ScriptAPI;
    using testFramework::requireReport;

    namespace
    {
        struct Failure
        {
            std::string file;
            bool reached;
            std::string today;
            std::vector<std::string> expected;
        };

        const std::string kLost = "the rejection is lost, exit 0 (MYT-698).";
        const std::string kSilent = "the script ends silently, exit 0 (MYT-683).";

        std::vector<Failure> failures()
        {
            return {
                {"asyncUncaughtInOverlap.mt", kDetach, "the calls run one after the other (MYT-693).", {"both wait\nitem 1\n", "error[", "IllegalStateException", "no item 2", "asyncUncaughtInOverlap.mt:8"}},
                {"asyncWrongExceptionType.mt", true, "", {"Attempting to catch wrong type\nThrowing ExceptionA\nFinally\n", "error[", "ExceptionA", "Type A error", "asyncWrongExceptionType.mt:11"}},
                {"asyncThrowsNonException.mt", true, "", {"error[", "Cannot throw a value of type 'Plain'", "asyncThrowsNonException.mt:12"}},
                {"asyncUnhandledException.mt", true, "", {"error[", "UnhandledException", "This will not be caught", "asyncUnhandledException.mt:24"}},
                {"asyncRejectionNeverAwaited.mt", kUnhandled, kLost, {"script goes on\n", "error[", "IllegalStateException", "nobody waits for me", "asyncRejectionNeverAwaited.mt:7"}},
                {"asyncRejectionNeverAwaitedAfterWait.mt", kUnhandled, kLost, {"started 1\n", "error[", "IllegalStateException", "late and alone 7", "asyncRejectionNeverAwaitedAfterWait.mt:8"}},
                {"asyncRejectionAwaitedTooLate.mt", kUnhandled, kLost, {"error[", "asked for too late", "asyncRejectionAwaitedTooLate.mt:7"}},
                {"asyncMainRejectedNotAwaited.mt", kUnhandled, kLost, {"main starts\n", "error[", "Array index out of bounds: 2", "asyncMainRejectedNotAwaited.mt:10"}},
                {"asyncWaitsForItself.mt", kDetach && kHonestEnd, "the await gives 0 (MYT-693).", {"error[", "never end", "asyncWaitsForItself.mt:12"}},
                {"asyncWaitsForItselfCollected.mt", kDetach && kHonestEnd, kSilent, {"script ends\n", "error[", "never end", "asyncWaitsForItselfCollected.mt:13"}},
                {"asyncWaitForEachOther.mt", kDetach && kHonestEnd, kSilent, {"script ends\n", "error[", "never end", "asyncWaitForEachOther.mt:14"}},
            };
        }
    }

    void AwaitTestSuite::setupFailureTests()
    {
        for (const auto& failure : failures())
        {
            const std::string script = errorPath + failure.file;
            const std::string name = "MYT-681 " + failure.file;
            if (failure.reached)
                addCallbackTest(name, "", [script, expected = failure.expected](ScriptAPI&) { requireReport(script, expected); });
            else
                addSkippedTest(name, "canary, fails today: " + failure.today + " Fixture: " + script);
        }
    }
}
