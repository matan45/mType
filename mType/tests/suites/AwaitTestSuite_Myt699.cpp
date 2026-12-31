#include "AwaitTestSuite.hpp"
#include <string>
#include <utility>

// MYT-699: blockOn(promise) waits in code that is not async.
namespace tests::testSuite
{
    using namespace testFramework;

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
