#include "AwaitTestSuite.hpp"
#include <string>
#include "AsyncCanaries.hpp"

// Who runs when several async calls wait (MYT-684, MYT-685): each fixture says
// what the caller sees while its callees wait, and in which order they go on.
namespace tests::testSuite
{
    using namespace asyncCanaries;

    namespace
    {
        // Fixtures of await/pass that need the detaching await.
        const char* const kOverlapping[] = {
            "asyncAwaitInCatch.mt", "asyncAwaitInFinallyWithPendingException.mt",
            "asyncCapturedVariableChangedWhileWaiting.mt", "asyncContinuationOrderFifo.mt",
            "asyncDetachReceivers.mt", "asyncDetachThroughSyncFrame.mt", "asyncDetachTryCatchFinally.mt",
            "asyncDetachedCallOutlivesScript.mt", "asyncDetachedPromiseAwaitedLater.mt",
            "asyncForEachBodyWaits.mt", "asyncForgottenCallsKeepOrder.mt", "asyncHotLoopsOverlap.mt",
            "asyncLongPromiseChain.mt", "asyncOperandsOnStack.mt", "asyncOverlappingDelays.mt",
            "asyncPlaceAfterResume.mt", "asyncProducersAndConsumers.mt", "asyncPromiseOfPendingPromise.mt",
            "asyncRejectionAfterWaitCaught.mt", "asyncResumeAtOtherDepth.mt",
            "asyncReturnThroughWaitingFinally.mt", "asyncSettledAwaitDoesNotYield.mt",
            "asyncSharedPendingPromiseTwoAwaiters.mt", "asyncSideEffectBeforePendingAwaitOnce.mt",
            "asyncStartedByConstructor.mt", "asyncStaticsChangedWhileWaiting.mt",
            "asyncTextBuiltAcrossWaits.mt", "asyncTimersByDeadline.mt", "asyncTimersEqualDeadlines.mt",
            "asyncTopLevelOverlap.mt", "asyncTwoRejectionsSameDrain.mt",
            "asyncUnawaitedPendingCallerContinues.mt", "asyncVoidCallsOverlap.mt"};

        // The same, where compiled code has to wait. Without MYT-694 they pass
        // with --no-jit only (asyncRecursionOverlaps: at usual thresholds too).
        const char* const kOverlappingCompiled[] = {
            "asyncDetachReceiversJitWarmed.mt", "asyncHotFunctionWaitsLateInHandlers.mt",
            "asyncOperandsOnStackJitWarmed.mt", "asyncOsrLoopStartsCalls.mt",
            "asyncOverlappingDelaysJitWarmed.mt", "asyncPendingCalleeUnderJitCaller.mt",
            "asyncRecursionOverlaps.mt", "asyncSharedPendingPromiseManyAwaitersJitWarmed.mt",
            "asyncSideEffectBeforePendingAwaitOnceJitWarmed.mt",
            "asyncUnawaitedPendingCallerContinuesJitWarmed.mt"};

        // The same output before and after the change.
        const char* const kEitherWay[] = {
            "asyncBranchesAcrossWaits.mt", "asyncGenericCallsOverlap.mt", "asyncLoopVariablePerCall.mt",
            "asyncObjectsOutliveCaller.mt", "asyncRejectionCaughtAtTopLevel.mt",
            "asyncRejectionHandledBeforeDrain.mt", "asyncValueClassMethodWaits.mt",
            "asyncValueClassWriteBack.mt", "asyncWaitAfterLoopObjects.mt",
            "asyncWaitingFunctionKeepsObjects.mt"};
    }

    void AwaitTestSuite::addCanary(const std::string& file, bool reached, const std::string& today)
    {
        const std::string name = "MYT-681 " + file;
        if (reached) addOutputVerificationTest(name, passPath + file);
        else addSkippedTest(name, "canary, fails today: " + today + " Fixture: " + passPath + file);
    }

    void AwaitTestSuite::setupSchedulingTests()
    {
        const std::string waits = "the caller waits until its callee has ended (MYT-693).";
        for (const char* file : kEitherWay) addCanary(file, true, "");
        for (const char* file : kOverlapping) addCanary(file, kDetach, waits);
        for (const char* file : kOverlappingCompiled) addCanary(file, kDetach && kCompiled, waits);
        addCanary("asyncFanOutThousand.mt", kDetach && kLifetime, "one call after the other, cut off after 10 s (MYT-693, MYT-696).");
        addCanary("asyncMoreThanTenThousandTicks.mt", kLifetime, "the loop gives up after 10,000 turns, exit 0 (MYT-696).");
        addCanary("asyncWaitPastTenSeconds.mt", kLifetime, "the loop gives up after 10 s, exit 0 (MYT-696).");
        if (kDetach)
        {
            for (const char* file : {"asyncOverlappingDelays.mt", "asyncAwaitInFinallyWithPendingException.mt", "asyncDetachReceivers.mt"})
                addMtcRoundTripTest(std::string("MYT-686 ") + file + " (.mtc)", passPath + file);
        }
        // MYT-686: a @Test that waits; the runner awaits it.
        addOutputVerificationTest("MYT-686 Mtest Awaits A Pending Promise",
                                  "mType/tests/testFiles/lib/mtest/examples/runPendingAwaitTest.mt");
        addOutputVerificationTest("MYT-686 Mtest Calculator Example",
                                  "mType/tests/testFiles/lib/mtest/examples/runCalculatorTest.mt");
    }
}
