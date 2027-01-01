#include "AwaitTestSuite.hpp"
#include <string>

// Who runs when several async calls wait (MYT-684, MYT-685): each fixture says
// what the caller sees while its callees wait, and in which order they go on.
namespace tests::testSuite
{
    namespace
    {
        // Fixtures of await/pass where an await detaches its own function only.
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

        // The same, where compiled code has to wait (MYT-694).
        const char* const kOverlappingCompiled[] = {
            "asyncDeepRecursionJitWarmed.mt", "asyncDetachReceiversJitWarmed.mt",
            "asyncHotFunctionWaitsLateInHandlers.mt",
            "asyncOperandsOnStackJitWarmed.mt", "asyncOsrLoopStartsCalls.mt",
            "asyncOverlappingDelaysJitWarmed.mt", "asyncPendingCalleeUnderJitCaller.mt",
            "asyncRecursionOverlaps.mt", "asyncSharedPendingPromiseManyAwaitersJitWarmed.mt",
            "asyncSideEffectBeforePendingAwaitOnceJitWarmed.mt",
            "asyncUnawaitedPendingCallerContinuesJitWarmed.mt"};

        // The same output as when a wait stopped everything (before MYT-693).
        const char* const kEitherWay[] = {
            "asyncBranchesAcrossWaits.mt", "asyncGenericCallsOverlap.mt", "asyncLoopVariablePerCall.mt",
            "asyncObjectsOutliveCaller.mt", "asyncRejectionCaughtAtTopLevel.mt",
            "asyncRejectionHandledBeforeDrain.mt", "asyncValueClassMethodWaits.mt",
            "asyncValueClassWriteBack.mt", "asyncWaitAfterLoopObjects.mt",
            "asyncWaitingFunctionKeepsObjects.mt"};
    }

    void AwaitTestSuite::addPassFixture(const std::string& file)
    {
        addOutputVerificationTest("MYT-681 " + file, passPath + file);
    }

    void AwaitTestSuite::setupSchedulingTests()
    {
        for (const char* file : kEitherWay) addPassFixture(file);
        for (const char* file : kOverlapping) addPassFixture(file);
        for (const char* file : kOverlappingCompiled) addPassFixture(file);
        // The program lives as long as it has work, without a cap (MYT-696).
        for (const char* file : {"asyncFanOutThousand.mt", "asyncMoreThanTenThousandTicks.mt", "asyncWaitPastTenSeconds.mt"})
            addPassFixture(file);
        for (const char* file : {"asyncOverlappingDelays.mt", "asyncAwaitInFinallyWithPendingException.mt", "asyncDetachReceivers.mt"})
            addMtcRoundTripTest(std::string("MYT-686 ") + file + " (.mtc)", passPath + file);
        // MYT-686: a @Test that waits; the runner awaits it.
        addOutputVerificationTest("MYT-686 Mtest Awaits A Pending Promise",
                                  "mType/tests/testFiles/lib/mtest/examples/runPendingAwaitTest.mt");
        addOutputVerificationTest("MYT-686 Mtest Calculator Example",
                                  "mType/tests/testFiles/lib/mtest/examples/runCalculatorTest.mt");
    }
}
