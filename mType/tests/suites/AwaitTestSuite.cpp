#include "AwaitTestSuite.hpp"
#include "../../constants/ExecutionMode.hpp"

namespace tests::testSuite
{
    using namespace testFramework;
    using namespace constants;

    void AwaitTestSuite::setupTests()
    {
        // Async/await functionality tests (using bytecode VM mode)
        // Basic async/await functionality tests
        addOutputVerificationTest("Basic Async Function",
                        passPath + "basicAsyncFunction.mt");
        addOutputVerificationTest("Async With Arrays",
                        passPath + "asyncWithArrays.mt");
        addOutputVerificationTest("Nested Async Calls",
                        passPath + "nestedAsyncCalls.mt");
        addOutputVerificationTest("Async Methods",
                        passPath + "asyncMethods.mt");
        addOutputVerificationTest("Async With Generics",
                        passPath + "asyncWithGenerics.mt");
        addOutputVerificationTest("Multiple Awaits",
                        passPath + "multipleAwaits.mt");
        addOutputVerificationTest("Async Void Return",
                        passPath + "asyncVoidReturn.mt");

        // Advanced async/await features
        addOutputVerificationTest("Async Inheritance With Super",
                        passPath + "asyncInheritanceWithSuper.mt");
        addOutputVerificationTest("Async Interface Methods",
                        passPath + "asyncInterfaceMethods.mt");
        addOutputVerificationTest("Async Lambda Functions",
                        passPath + "asyncLambdaFunctions.mt");
        addOutputVerificationTest("Awaiting Resolved Promise",
                        passPath + "awaitingResolvedPromise.mt");
        addOutputVerificationTest("Promise Storage Edge Cases",
                        passPath + "promiseStorageEdgeCases.mt");

        // Async with exception handling (try-catch-finally)
        addOutputVerificationTest("Async Try-Catch Basic",
                        passPath + "asyncTryCatchBasic.mt");
        addOutputVerificationTest("Async Finally Return Order",
                        passPath + "asyncFinallyReturnOrder.mt");
        addOutputVerificationTest("Async Nested Try-Catch",
                        passPath + "asyncNestedTryCatch.mt");

        // === NEW EDGE CASE TESTS ===
        // Advanced async control flow scenarios

        addOutputVerificationTest("Async Control Flow Comprehensive",
                        passPath + "asyncControlFlowComprehensive.mt");

        // Race Condition & Concurrency Tests (8 tests)
        addOutputVerificationTest("Async Parallel Promises",
                        passPath + "asyncParallelPromises.mt");
        addOutputVerificationTest("Async Promise Array",
                        passPath + "asyncPromiseArray.mt");
        addOutputVerificationTest("Async Execution Order",
                        passPath + "asyncExecutionOrder.mt");
        addOutputVerificationTest("Async Concurrent Modification",
                        passPath + "asyncConcurrentModification.mt");
        addOutputVerificationTest("Async Nested Concurrency",
                        passPath + "asyncNestedConcurrency.mt");
        addOutputVerificationTest("Async Promise Chaining",
                        passPath + "asyncPromiseChaining.mt");
        addOutputVerificationTest("Async Conditional Promises",
                        passPath + "asyncConditionalPromises.mt");
        addOutputVerificationTest("Async Promise Reassignment",
                        passPath + "asyncPromiseReassignment.mt");

        // Exception & Error Handling Tests (10 tests)
        addOutputVerificationTest("Async Exception Propagation",
                        passPath + "asyncExceptionPropagation.mt");
        addOutputVerificationTest("Async Nested Exception Handling",
                        passPath + "asyncNestedExceptionHandling.mt");
        addOutputVerificationTest("Async Exception In Constructor",
                        passPath + "asyncExceptionInConstructor.mt");
        addOutputVerificationTest("Async Rethrow Exception",
                        passPath + "asyncRethrowException.mt");
        addOutputVerificationTest("Async Multiple Exception Handlers",
                        passPath + "asyncMultipleExceptionHandlers.mt");
        addOutputVerificationTest("Async Exception In Finally",
                        passPath + "asyncExceptionInFinally.mt");
        addOutputVerificationTest("Async Complex Call Stack Exception",
                        passPath + "asyncComplexCallStackException.mt");
        addOutputVerificationTest("Async Exception After Partial Execution",
                        passPath + "asyncExceptionAfterPartialExecution.mt");
        addOutputVerificationTest("Async Pre-Rejected Promise Stored",
                        passPath + "asyncPreRejectedPromiseStored.mt");
        addOutputVerificationTest("Async Pre-Rejected Promise Fanout",
                        passPath + "asyncPreRejectedPromiseFanout.mt");
        addOutputVerificationTest("Async Lambda Pre-Rejected Promise",
                        passPath + "asyncLambdaPreRejectedPromise.mt");

        // Complex Expression Tests (8 tests)
        addOutputVerificationTest("Await In Binary Expression",
                        passPath + "awaitInBinaryExpression.mt");
        addOutputVerificationTest("Await In Method Chain",
                        passPath + "awaitInMethodChain.mt");
        addOutputVerificationTest("Await In Array Access",
                        passPath + "awaitInArrayAccess.mt");
        addOutputVerificationTest("Await In Ternary",
                        passPath + "awaitInTernary.mt");
        addOutputVerificationTest("Await As Argument",
                        passPath + "awaitAsArgument.mt");
        addOutputVerificationTest("Await In Complex Expression",
                        passPath + "awaitInComplexExpression.mt");
        addOutputVerificationTest("Await In Concatenation",
                        passPath + "awaitInConcatenation.mt");
        addOutputVerificationTest("Await In New Expression",
                        passPath + "awaitInNewExpression.mt");

        // Recursive & Control Flow Tests (10 tests)
        addOutputVerificationTest("Async Direct Recursion",
                        passPath + "asyncDirectRecursion.mt");
        addOutputVerificationTest("Async Mutual Recursion",
                        passPath + "asyncMutualRecursion.mt");
        addOutputVerificationTest("Async Await In Loop Condition",
                        passPath + "asyncAwaitInLoopCondition.mt");
        addOutputVerificationTest("Async Await In For Loop",
                        passPath + "asyncAwaitInForLoop.mt");
        addOutputVerificationTest("Async Await In While Loop",
                        passPath + "asyncAwaitInWhileLoop.mt");
        addOutputVerificationTest("Async Break In Loop",
                        passPath + "asyncBreakInLoop.mt");
        addOutputVerificationTest("Async Continue In Loop",
                        passPath + "asyncContinueInLoop.mt");
        addOutputVerificationTest("Async Nested Loops",
                        passPath + "asyncNestedLoops.mt");
        addOutputVerificationTest("Async Switch Statement",
                        passPath + "asyncSwitchStatement.mt");

        // Memory & Resource Tests (6 tests)
        addOutputVerificationTest("Async Promise Garbage Collection",
                        passPath + "asyncPromiseGarbageCollection.mt");
        addOutputVerificationTest("Async Circular Promise Reference",
                        passPath + "asyncCircularPromiseReference.mt");
        addOutputVerificationTest("Async Large Promise Chain",
                        passPath + "asyncLargePromiseChain.mt");
        addOutputVerificationTest("Async Promise In Class Field",
                        passPath + "asyncPromiseInClassField.mt");
        addOutputVerificationTest("Async Promise In Static Field",
                        passPath + "asyncPromiseInStaticField.mt");
        addOutputVerificationTest("Async Memory Stress",
                        passPath + "asyncMemoryStress.mt");

        // Modifiers & Type System Tests (8 tests)
        addOutputVerificationTest("Async Private Method",
                        passPath + "asyncPrivateMethod.mt");
        addOutputVerificationTest("Async Protected Method",
                        passPath + "asyncProtectedMethod.mt");
        addOutputVerificationTest("Async Override Method",
                        passPath + "asyncOverrideMethod.mt");
        addOutputVerificationTest("Async Static Method Variant",
                        passPath + "asyncStaticMethodVariant.mt");
        addOutputVerificationTest("Async Promise Covariance",
                        passPath + "asyncPromiseCovariance.mt");
        addOutputVerificationTest("Async Generic Promise",
                        passPath + "asyncGenericPromise.mt");
        addOutputVerificationTest("Async Promise Cast",
                        passPath + "asyncPromiseCast.mt");

        // Error tests (expected to fail)
        addTestFromFile("Async Without Promise Return",
                        errorPath + "asyncWithoutPromiseReturn.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Async With Primitive Return",
                        errorPath + "asyncWithPrimitiveReturn.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Await Outside Async",
                        errorPath + "awaitOutsideAsync.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Async Method Without Promise",
                        errorPath + "asyncMethodWithoutPromise.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Async Returning Void",
                        errorPath + "asyncReturningVoid.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Async Constructor",
                        errorPath + "asyncConstructor.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Async Unhandled Exception",
                        errorPath + "asyncUnhandledException.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Async Wrong Exception Type",
                        errorPath + "asyncWrongExceptionType.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Async Infinite Recursion",
                        errorPath + "asyncInfiniteRecursion.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Async Final Method Error",
                        errorPath + "asyncFinalMethodError.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Await In Constructor Error",
                        errorPath + "awaitInConstructorError.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Await In Static Initializer",
                        errorPath + "awaitInStaticInitializer.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Await On Non-Promise",
                        errorPath + "awaitOnNonPromise.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Await In Sync Lambda",
                        errorPath + "awaitInSyncLambda.mt",
                        TestType::ERROR_EXPECTED);
        // MYT-651: an async interface method is checked as an async class method is.
        addTestFromFile("MYT-651 Async Interface Method Without Promise",
                        errorPath + "asyncInterfaceMethodWithoutPromise.mt",
                        TestType::ERROR_EXPECTED,
                        "Async functions must return Promise<T> type. Found: int");

        // Edge Context Tests (2 more pass tests)
        addOutputVerificationTest("Async Main Function",
                        passPath + "asyncMainFunction.mt");
        addOutputVerificationTest("Async Anonymous Block",
                        passPath + "asyncAnonymousBlock.mt");

        // MYT-113: mtest async-test support regression suite. Drives
        // AsyncAwaitRunnerTest via the mtest framework's async runner so
        // a regression in invokeMethod / TestRunner await wiring is caught
        // by the standard --tests pipeline.
        addOutputVerificationTest("Mtest Async Runner",
                        "mType/tests/testFiles/lib/mtest/examples/runAsyncAwaitRunnerTest.mt");

        // MYT-114: EventLoop queueMutex re-entry regression suite. Pins the
        // checkCompletedPromises drain fix so callbacks reached via promise
        // settlement cannot deadlock the loop on the same thread.
        addOutputVerificationTest("Async Rejection Chain Reentry",
                        passPath + "asyncRejectionChainReentry.mt");
        addOutputVerificationTest("Async Sequential Awaits Same Tick",
                        passPath + "asyncSequentialAwaitsSameTick.mt");
        addOutputVerificationTest("Async Parallel Rejection Fanout",
                        passPath + "asyncParallelRejectionFanout.mt");

        // MYT-265: Script-level pending promises. These force executeAwait()
        // through the event-loop suspend/resume branch instead of the
        // synchronously fulfilled/rejected fast paths.
        addOutputVerificationTest("Async Pending Await Suspend",
                        passPath + "asyncPendingAwaitSuspend.mt");
        addOutputVerificationTest("Async Pending Await Rejection",
                        passPath + "asyncPendingAwaitRejection.mt");
        addOutputVerificationTest("Async Pending Await In Loop",
                        passPath + "asyncPendingAwaitInLoop.mt");

        // MYT-265: JIT-warmed variants. Each calls a hot async function 200x
        // (> JIT threshold = 100), so jit_await observes a pending promise and
        // waits in place, below the compiled code's native frames
        // (VirtualMachine::awaitFromJit).
        addOutputVerificationTest("Async Pending Await Suspend (JIT-warmed)",
                        passPath + "asyncPendingAwaitSuspendJitWarmed.mt");
        addOutputVerificationTest("Async Pending Await Rejection (JIT-warmed)",
                        passPath + "asyncPendingAwaitRejectionJitWarmed.mt");
        addOutputVerificationTest("Async Pending Await In Loop (JIT-warmed)",
                        passPath + "asyncPendingAwaitInLoopJitWarmed.mt");
        // MYT-647: compiled code calls an async lambda through invokeLambda;
        // one await on its result must give the value, as with --no-jit.
        addOutputVerificationTest("MYT-647 Async Lambda From JIT Caller Gives Value",
                        passPath + "myt647AsyncLambdaFromJitCaller.mt");

        // === CROSS-FEATURE EDGE CASES ===
        addOutputVerificationTest("Async Final Capture Lambda",
                        passPath + "asyncFinalCaptureLambda.mt");

        // === ADDITIONAL ASYNC EDGE CASES - completed promise / multi-await / finally / cleanup ===
        addOutputVerificationTest("Await On Already Completed Promise",
                        passPath + "awaitOnAlreadyCompletedPromise.mt");
        addOutputVerificationTest("Multiple Awaits Same Promise",
                        passPath + "multipleAwaitsSamePromise.mt");
        addOutputVerificationTest("Finally After Async Exception",
                        passPath + "finallyAfterAsyncException.mt");
        addOutputVerificationTest("Async Exception Propagates Across Await",
                        passPath + "asyncExceptionPropagatesAcrossAwait.mt");
        addOutputVerificationTest("Async Try Finally Resource Cleanup",
                        passPath + "asyncTryFinallyResourceCleanup.mt");

        addOutputVerificationTest("Throw Before First Await",
                        passPath + "throwBeforeFirstAwait.mt");

        // === EXPANDED ASYNC COVERAGE: PENDING-PROMISE TIMING ===
        // Tests forcing executeAwait's suspend branch and (for the
        // JIT-warmed twins) the wait in place below compiled code, beyond
        // the MYT-265 trinity.
        addOutputVerificationTest("Async Pending Two Delays Summed",
                        passPath + "asyncPendingTwoDelaysSummed.mt");
        addOutputVerificationTest("Async Pending Two Delays Summed (JIT-warmed)",
                        passPath + "asyncPendingTwoDelaysSummedJitWarmed.mt");
        addOutputVerificationTest("Async Pending Zero Ms Delay",
                        passPath + "asyncPendingZeroMsDelay.mt");
        addOutputVerificationTest("Async Pending Zero Ms Delay (JIT-warmed)",
                        passPath + "asyncPendingZeroMsDelayJitWarmed.mt");
        addOutputVerificationTest("Async Pending Interleaved Settlement Order",
                        passPath + "asyncPendingInterleavedSettlementOrder.mt");
        addOutputVerificationTest("Async Pending Delay In Try Finally",
                        passPath + "asyncPendingDelayInTryFinally.mt");
        addOutputVerificationTest("Async Pending Delay In Try Finally (JIT-warmed)",
                        passPath + "asyncPendingDelayInTryFinallyJitWarmed.mt");
        addOutputVerificationTest("Async Pending Delay Reject Fanout",
                        passPath + "asyncPendingDelayRejectFanout.mt");
        addOutputVerificationTest("Async Pending Delay Inside Loop Body",
                        passPath + "asyncPendingDelayInsideLoopBody.mt");
        addOutputVerificationTest("Async Pending Delay Inside Loop Body (JIT-warmed)",
                        passPath + "asyncPendingDelayInsideLoopBodyJitWarmed.mt");

        // === EXPANDED ASYNC COVERAGE: STATE ACROSS AWAIT ===
        // ExecutionSnapshot fidelity probes for locals, this-binding,
        // captured outer scope, loop variables, and array index/slot
        // survival across real event-loop suspensions.
        addOutputVerificationTest("Async Local Alive Across Await",
                        passPath + "asyncLocalAliveAcrossAwait.mt");
        addOutputVerificationTest("Async This Binding Across Await",
                        passPath + "asyncThisBindingAcrossAwait.mt");
        addOutputVerificationTest("Async Captured Outer Scope Across Await",
                        passPath + "asyncCapturedOuterScopeAcrossAwait.mt");
        addOutputVerificationTest("Async Loop Var Across Await",
                        passPath + "asyncLoopVarAcrossAwait.mt");
        addOutputVerificationTest("Async Loop Var Across Await (JIT-warmed)",
                        passPath + "asyncLoopVarAcrossAwaitJitWarmed.mt");
        addOutputVerificationTest("Async Array Index Across Await",
                        passPath + "asyncArrayIndexAcrossAwait.mt");

        // === EXPANDED ASYNC COVERAGE: OOP / GENERICS ===
        // Async super chains beyond two levels, generic async
        // identity, multi-invocation of async lambdas, async methods
        // on parameterized classes, and covariant return-type
        // declaration on overrides.
        addOutputVerificationTest("Async Super Chain Three Levels",
                        passPath + "asyncSuperChainThreeLevels.mt");
        addOutputVerificationTest("Async Super Chain Three Levels (JIT-warmed)",
                        passPath + "asyncSuperChainThreeLevelsJitWarmed.mt");
        addOutputVerificationTest("Async Generic Identity Promise",
                        passPath + "asyncGenericIdentityPromise.mt");
        addOutputVerificationTest("Async Lambda In A Plain Function",
                        passPath + "asyncLambdaInPlainFunction.mt");
        addOutputVerificationTest("Async Lambda Passed To Hof",
                        passPath + "asyncLambdaPassedToHof.mt");
        addOutputVerificationTest("Async Method On Parameterized Class",
                        passPath + "asyncMethodOnParameterizedClass.mt");
        addOutputVerificationTest("Async Override Returns More Specific",
                        passPath + "asyncOverrideReturnsMoreSpecific.mt");

        // === MYT-719: what a suspended call puts aside ===
        for (const char* fixture : {"myt719BodyResumesElsewhere", "myt719RejectionCaughtInBody", "myt719ObjectAcrossTopLevelAwait"})
        {
            addOutputVerificationTest(std::string("MYT-719 ") + fixture, passPath + fixture + ".mt");
        }

        // === MYT-724: a promise is an Object ===
        for (const char* fixture : {"myt724PromiseIsObject", "myt724PromiseObjectMethods", "myt724PromiseInContainers"})
        {
            addOutputVerificationTest(std::string("MYT-724 ") + fixture, passPath + fixture + ".mt");
            addMtcRoundTripTest(std::string("MYT-724 ") + fixture + " (.mtc)", passPath + fixture + ".mt");
        }
        addOutputVerificationTest("MYT-724 Promise Object Methods In Hot Code", passPath + "myt724PromiseHot.mt");
        addOutputVerificationTest("MYT-724 A Forgotten Await Prints The Promise", passPath + "myt724ForgottenAwait.mt");
        addTestFromFile("MYT-724 A Promise Has Only Object's Methods",
                        errorPath + "myt724PromiseUnknownMember.mt",
                        TestType::ERROR_EXPECTED,
                        "Instance method 'then' not found in class 'Promise'");
        addOutputVerificationTest("Async Pending Await In Hot Loops",
                        passPath + "asyncPendingAwaitInHotLoops.mt");
        addOutputVerificationTest("Async Exception Becomes A Rejected Promise",
                        passPath + "asyncExceptionBecomesRejection.mt");

        // === A WAIT BELOW NATIVE FRAMES ===
        // The first pending promise turns up after the callers were compiled,
        // or below a native that called back into the script: the wait must
        // give its value there, and no effect may happen twice.
        addOutputVerificationTest("Wait Starts Late: Direct Calls",
                        passPath + "lateWaitDirectCalls.mt");
        addOutputVerificationTest("Wait Starts Late: Methods Interfaces Lambdas Constructors",
                        passPath + "lateWaitReceivers.mt");
        addOutputVerificationTest("Wait Starts Late: Rejections And Exceptions",
                        passPath + "lateWaitRejections.mt");
        addOutputVerificationTest("Wait Starts Late: Hot Loops",
                        passPath + "lateWaitHotLoops.mt");
        addOutputVerificationTest("Wait Below A Native Callback",
                        passPath + "waitBelowNativeCallback.mt");
        addOutputVerificationTest("Wait In Finally Below A Native Callback",
                        passPath + "waitInFinallyBelowNative.mt");
        addOutputVerificationTest("Reflective Wait Resumed At Another Depth",
                        passPath + "reflectiveWaitOtherDepth.mt");
        addOutputVerificationTest("Reflective Waits Nested",
                        passPath + "reflectiveWaitsNested.mt");
        addOutputVerificationTest("Wait Keeps Top Level Objects",
                        passPath + "waitKeepsTopLevelObjects.mt");
        addOutputVerificationTest("Compound Assignment Across An Await",
                        passPath + "compoundTargetAcrossAwait.mt");
        addOutputVerificationTest("Value Field Store Across Await", passPath + "valueFieldAcrossAwait.mt");
        addTestFromFile("Wait That Would Never End",
                        errorPath + "waitWouldNeverEnd.mt",
                        TestType::ERROR_EXPECTED,
                        "await would never end: nothing is left to run that could settle the promise");

        // === MYT-744: only an async body makes a Promise of its value ===
        addTestFromFile("MYT-744 Promise Variable From A Value",
                        errorPath + "promiseVariableFromValue.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot assign Int to Promise<Int>");
        addTestFromFile("MYT-744 Promise Return From A Value",
                        errorPath + "promiseReturnFromValue.mt",
                        TestType::ERROR_EXPECTED,
                        "expected Promise<Int> but got Int. Return a Promise<Int>, or make the function async.");
        addTestFromFile("MYT-744 Promise Method Return From A Value",
                        errorPath + "promiseMethodReturnFromValue.mt",
                        TestType::ERROR_EXPECTED,
                        "expected Promise<Int> but got Int. Return a Promise<Int>, or make the function async.");
        addTestFromFile("MYT-744 Promise Argument From A Value",
                        errorPath + "promiseArgumentFromValue.mt",
                        TestType::ERROR_EXPECTED,
                        "expects Promise<Int> but got Int");
        addTestFromFile("MYT-744 Promise Field From A Value",
                        errorPath + "promiseFieldFromValue.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot assign Int to Promise<Int>");
        addTestFromFile("MYT-744 Promise Array Element From A Value",
                        errorPath + "promiseElementFromValue.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot assign Int to Promise<Int>");
        addTestFromFile("MYT-744 Promise Of A Promise From A Promise",
                        errorPath + "promiseOfPromiseFromPromise.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot assign Promise<Int> to Promise<Promise<Int>>");
        addTestFromFile("MYT-744 Plain Function That Returns No Promise",
                        errorPath + "plainFunctionWithoutPromise.mt",
                        TestType::ERROR_EXPECTED,
                        "must return a value of type 'Promise<void>'");
        addTestFromFile("MYT-744 Async Void Function Returns A Value",
                        errorPath + "asyncVoidReturnsValue.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot return a value from a function with return type 'Promise<void>'");

        // === MYT-743: an error of the run time in an async body ===
        addTestFromFile("MYT-743 Error In An Async Body Keeps Its Place",
                        errorPath + "myt743AsyncErrorPlace.mt",
                        TestType::ERROR_EXPECTED,
                        "myt743AsyncErrorPlace.mt:6:24: Runtime error: Modulo by zero");

        // === MYT-738: awaits in try, catch and finally blocks ===
        addOutputVerificationTest("MYT-738 Await In Try, Catch And Finally",
                        passPath + "myt738AwaitInTryCatchFinally.mt");
        addMtcRoundTripTest("MYT-738 Await In Try, Catch And Finally (.mtc)",
                        passPath + "myt738AwaitInTryCatchFinally.mt");

        // === MYT-747: an await among the arguments of a call on a value object ===
        addOutputVerificationTest("MYT-747 Await In Arguments", passPath + "myt747AwaitInArguments.mt");
        addMtcRoundTripTest("MYT-747 Await In Arguments (.mtc)", passPath + "myt747AwaitInArguments.mt");

        // === MYT-753: 'async' of a function comes after 'function' ===
        addTestFromFile("MYT-753 Async Before Function", errorPath + "myt753AsyncBeforeFunction.mt",
                        TestType::ERROR_EXPECTED,
                        "'async' of a function comes after 'function': 'function async f()'");

        // === MYT-753: 'async' of a member comes after 'function' ===
        const std::pair<std::string, std::string> asyncFirst[] = {{"asyncBeforeFunctionInClass", "3:12"},
                                                                  {"asyncBeforeAbstractFunction", "3:21"},
                                                                  {"asyncBeforeFunctionInInterface", "2:5"}};
        for (const auto& [file, place] : asyncFirst)
        {
            addTestFromFile("MYT-753 " + file, errorPath + file + ".mt", TestType::ERROR_EXPECTED,
                            file + ".mt:" + place +
                                ": 'async' of a function comes after 'function': 'function async f()'");
        }

        setupBlockOnTests();
    }
}
