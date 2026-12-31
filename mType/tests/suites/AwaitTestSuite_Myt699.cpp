#include "AwaitTestSuite.hpp"
#include <string>
#include <utility>

// MYT-699: `await` belongs in async code and at the top level, and
// blockOn(promise) waits everywhere else.
namespace tests::testSuite
{
    using namespace testFramework;

    void AwaitTestSuite::setupMisplacedAwaitTests()
    {
        const std::string rule = "'await' can only be used inside async functions or at the top level: ";
        const std::string function = "this function is not async. Write 'function async', or wait with blockOn(promise)";
        const std::string method = "this method is not async. Write 'function async', or wait with blockOn(promise)";
        const std::string lambda = "this lambda is not async. Write 'async' in front of it, or wait with blockOn(promise)";
        const std::string constructor =
            "a constructor cannot be async. Await before you create the object, or wait with blockOn(promise)";
        const std::string field = "a field initializer cannot be async. Wait with blockOn(promise)";
        const std::pair<const char*, const std::string&> refused[] = {
            {"awaitOutsideAsync.mt", function},
            {"awaitInSyncMethod.mt", method},
            {"awaitInSyncStaticMethod.mt", method},
            {"awaitInConstructorError.mt", constructor},
            {"awaitInSuperArguments.mt", constructor},
            {"awaitInFieldInitializer.mt", field},
            {"awaitInStaticInitializer.mt", field},
            {"awaitInSyncLambda.mt", lambda},
            {"awaitInSyncLambdaTopLevel.mt", lambda},
            {"awaitInSyncLambdaInAsyncFunction.mt", lambda},
        };
        for (const auto& [fixture, reason] : refused)
        {
            addTestFromFile(std::string("MYT-699 ") + fixture, errorPath + fixture,
                            TestType::ERROR_EXPECTED, rule + reason);
        }
    }

    void AwaitTestSuite::setupBlockOnTests()
    {
        for (const char* fixture : {"blockOnSettled.mt", "blockOnPending.mt", "blockOnRejected.mt", "blockOnNested.mt",
                                    "blockOnHot.mt", "blockOnOnly.mt", "blockOnGeneric.mt", "blockOnNeverEndsCaught.mt"})
        {
            addOutputVerificationTest(std::string("MYT-699 ") + fixture, passPath + fixture);
            addMtcRoundTripTest(std::string("MYT-699 ") + fixture + " (.mtc)", passPath + fixture);
        }
        addOutputVerificationTest("MYT-699 blockOnOwnFunction", passPath + "blockOnOwnFunction.mt");
        addOutputVerificationTest("MYT-699 delayZeroYields", passPath + "delayZeroYields.mt");

        const std::pair<const char*, const char*> refused[] = {
            {"blockOnNeverSettles.mt", "blockOn would never end: nothing is left to run that could settle the promise"},
            {"blockOnInt.mt", "Function 'blockOn' parameter 1 expects Promise<T> but got int"},
            {"blockOnNull.mt", "Function 'blockOn' parameter 1 expects Promise<T> but got null"},
            {"blockOnObject.mt", "Function 'blockOn' parameter 1 expects Promise<T> but got Object"},
            {"blockOnNullable.mt", "Cannot pass nullable value"},
            {"blockOnNoArgument.mt", "Function 'blockOn' expects 1 parameter(s) but got 0"},
        };
        for (const auto& [fixture, error] : refused)
        {
            addTestFromFile(std::string("MYT-699 ") + fixture, errorPath + fixture,
                            TestType::ERROR_EXPECTED, error);
        }
    }
}
