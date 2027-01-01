#include "AwaitTestSuite.hpp"
#include <string>
#include <utility>

// MYT-699: `await` belongs in async code and at the top level, blockOn(promise)
// waits everywhere else, and `await` and the built-in functions say at compile
// time what they do not take.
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

        addOutputVerificationTest("MYT-699 awaitVoid", passPath + "awaitVoid.mt");
        const std::pair<const char*, const char*> noPromise[] = {
            {"awaitOnNonPromise.mt", "The operand of 'await' must be a Promise, not int"},
            {"awaitObjectNotAPromise.mt", "The operand of 'await' must be a Promise, not Apple"},
            {"awaitArray.mt", "The operand of 'await' must be a Promise, not Promise<Int>[]"},
            {"awaitConditionalNotAPromise.mt", "The operand of 'await' must be a Promise, not string"},
            {"awaitVoidAsInt.mt", "Cannot use the result of 'await delay()' as a value: it returns void"},
            {"awaitVoidPrinted.mt", "Cannot use the result of 'await delay()' as a value: it returns void"},
        };
        for (const auto& [fixture, error] : noPromise)
        {
            addTestFromFile(std::string("MYT-699 ") + fixture, errorPath + fixture,
                            TestType::ERROR_EXPECTED, error);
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
            {"blockOnWhileCallsFail.mt", "RuntimeException: nobody awaits this"},
            {"blockOnInt.mt", "Function 'blockOn' parameter 1 expects Promise<T> but got int"},
            {"blockOnNull.mt", "Function 'blockOn' parameter 1 expects Promise<T> but got null"},
            {"blockOnObject.mt", "Function 'blockOn' parameter 1 expects Promise<T> but got Object"},
            {"blockOnNullable.mt", "Cannot pass nullable value"},
            {"blockOnNoArgument.mt", "Function 'blockOn' expects 1 parameter(s) but got 0"},
            {"blockOnVoidAsInt.mt", "Cannot use the result of 'blockOn()' as a value: it returns void"},
            {"blockOnVoidPrinted.mt", "Cannot use the result of 'blockOn()' as a value: it returns void"},
        };
        for (const auto& [fixture, error] : refused)
        {
            addTestFromFile(std::string("MYT-699 ") + fixture, errorPath + fixture,
                            TestType::ERROR_EXPECTED, error);
        }
    }

    void AwaitTestSuite::setupValueClassChangeTests()
    {
        addOutputVerificationTest("MYT-699 valueClassAsyncChanges", passPath + "valueClassAsyncChanges.mt");
        addMtcRoundTripTest("MYT-699 valueClassAsyncChanges (.mtc)", passPath + "valueClassAsyncChanges.mt");

        const std::string after = " after an 'await'";
        const std::string inLoop = " in a loop that has an 'await'";
        const std::string rest = " in an async method of value class 'Counter': the caller gets the value object back "
                                 "at the first wait, so the change would be lost. "
                                 "Change it before the first 'await', or return the new value.";
        const std::string n = "Cannot change field 'n'";
        const auto call = [](const std::string& method) {
            return "Cannot call '" + method + "', which changes the value object,";
        };
        const std::pair<const char*, std::string> refused[] = {
            {"valueChangeAfterAwait.mt", n + after},
            {"valueChangeBareName.mt", n + after},
            {"valueChangeCompound.mt", n + after},
            {"valueChangeIncrement.mt", n + after},
            {"valueChangeDecrementBareName.mt", n + after},
            {"valueChangeToAwaitedValue.mt", n + after},
            {"valueChangeInBranch.mt", n + after},
            {"valueChangeInLoop.mt", n + inLoop},
            {"valueChangeInForUpdate.mt", n + after},
            {"valueChangeInnerValue.mt", "Cannot change field 'step'" + after},
            {"valueChangeInLambda.mt", n + after},
            {"valueChangeByCall.mt", call("growTwice") + after},
            {"valueChangeByBareCall.mt", call("grow") + inLoop},
            {"valueChangeByInnerCall.mt", call("grow") + after},
        };
        for (const auto& [fixture, error] : refused)
        {
            addTestFromFile(std::string("MYT-699 ") + fixture, errorPath + fixture,
                            TestType::ERROR_EXPECTED, error + rest);
        }
    }

    void AwaitTestSuite::setupBuiltinArgumentTests()
    {
        addOutputVerificationTest("MYT-699 builtinArguments", passPath + "builtinArguments.mt");
        const std::pair<const char*, const char*> refused[] = {
            {"delayText.mt", "Function 'delay' parameter 1 expects int but got string"},
            {"delayFloat.mt", "Function 'delay' parameter 1 expects int but got float"},
            {"delayRejectNoException.mt", "Function 'delayReject' parameter 2 expects Exception but got NoException"},
        };
        for (const auto& [fixture, error] : refused)
        {
            addTestFromFile(std::string("MYT-699 ") + fixture, errorPath + fixture,
                            TestType::ERROR_EXPECTED, error);
        }
    }
}
