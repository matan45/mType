#include "AwaitTestSuite.hpp"
#include <string>
#include <vector>
#include "../testFramework/ParityRun.hpp"

// Async code that must end with an error (MYT-683, MYT-687, MYT-698): what the
// script printed before, the text of the error and its place, on both tiers.
namespace tests::testSuite
{
    using services::ScriptAPI;
    using testFramework::requireReport;

    namespace
    {
        struct Failure
        {
            std::string file;
            std::vector<std::string> expected;
        };

        std::vector<Failure> failures()
        {
            return {
                {"asyncUncaughtInOverlap.mt", {"both wait\nitem 1\n", "error[", "IllegalStateException", "no item 2", "asyncUncaughtInOverlap.mt:8"}},
                {"asyncWrongExceptionType.mt", {"Attempting to catch wrong type\nThrowing ExceptionA\nFinally\n", "error[", "ExceptionA", "Type A error", "asyncWrongExceptionType.mt:11"}},
                {"asyncThrowsNonException.mt", {"error[", "Cannot throw a value of type 'Plain'", "asyncThrowsNonException.mt:12"}},
                {"asyncUnhandledException.mt", {"error[", "UnhandledException", "This will not be caught", "asyncUnhandledException.mt:24"}},
                {"asyncRejectionNeverAwaited.mt", {"script goes on\n", "error[", "IllegalStateException", "nobody waits for me", "asyncRejectionNeverAwaited.mt:7"}},
                {"asyncRejectionNeverAwaitedAfterWait.mt", {"started 1\n", "error[", "IllegalStateException", "late and alone 7", "asyncRejectionNeverAwaitedAfterWait.mt:8"}},
                {"asyncRejectionAwaitedTooLate.mt", {"error[", "asked for too late", "asyncRejectionAwaitedTooLate.mt:7"}},
                {"asyncMainRejectedNotAwaited.mt", {"main starts\n", "error[", "Array index out of bounds: 2", "asyncMainRejectedNotAwaited.mt:10"}},
                {"asyncWaitsForItself.mt", {"error[", "never end", "asyncWaitsForItself.mt:12"}},
                {"asyncWaitsForItselfCollected.mt", {"script ends\n", "error[", "never end", "asyncWaitsForItselfCollected.mt:13"}},
                {"asyncWaitForEachOther.mt", {"script ends\n", "error[", "never end", "asyncWaitForEachOther.mt:14"}},
            };
        }
    }

    void AwaitTestSuite::setupFailureTests()
    {
        for (const auto& failure : failures())
        {
            const std::string script = errorPath + failure.file;
            const std::string name = "MYT-681 " + failure.file;
            addCallbackTest(name, "", [script, expected = failure.expected](ScriptAPI&) { requireReport(script, expected); });
        }
    }
}
