#include "ReflectionTestSuite.hpp"

// MYT-550 / MYT-551 / MYT-552: exact invocation, exact construction and
// InvocationTargetException. Every test runs with and without the JIT.
namespace tests::testSuite
{
    using namespace testFramework;

    void ReflectionTestSuite::setupMyt550Tests()
    {
        // === MYT-550: each method invokes itself (canaries flipped in setupMyt538Tests) ===
        addOutputVerificationTest("MYT-550 Invoke Virtual Dispatch", passPath + "invokeVirtualDispatch.mt");
        addOutputVerificationTest("MYT-550 Invoke Interface Mirror Dispatch",
                                  passPath + "invokeInterfaceMirrorDispatch.mt");
        addOutputVerificationTest("MYT-550 Invoke Private No Dispatch", passPath + "invokePrivateNoDispatch.mt");
        addOutputVerificationTest("MYT-550 Invoke Static Same Arity Overloads",
                                  passPath + "invokeStaticSameArityOverloads.mt");
        addOutputVerificationTest("MYT-550 Invoke Async Static And Instance",
                                  passPath + "invokeAsyncStaticAndInstance.mt");

        // === MYT-550: arguments and receivers converted as compiled calls convert them ===
        addOutputVerificationTest("MYT-550 Invoke Boxing Coercion", passPath + "invokeBoxingCoercion.mt");
        addOutputVerificationTest("MYT-550 Invoke Lambda Argument", passPath + "invokeLambdaArgument.mt");
        addOutputVerificationTest("MYT-550 Invoke On Box Receiver", passPath + "invokeOnBoxReceiver.mt");

        // === MYT-550: lookup by parameter types ===
        addOutputVerificationTest("MYT-550 getMethod By Types", passPath + "getMethodByTypes.mt");

        // === MYT-550: JIT / OSR parity ===
        addOutputVerificationTest("MYT-550 Invoke Hot Loop", passPath + "invokeHotLoop.mt");

        // === MYT-550: lib/mtest runs static @BeforeAll / @AfterAll on a null receiver ===
        addOutputVerificationTest("MYT-550 mtest Static Lifecycle Hooks", passPath + "mtestStaticLifecycleHooks.mt");

        // === MYT-550: errors raised before the method runs (IllegalArgumentException) ===
        addTestFromFile("MYT-550 Invoke Null To Non-Nullable", errorPath + "invokeNullToNonNullable.mt",
                        TestType::ERROR_EXPECTED,
                        "Argument 1 of Target.take(Label): null for a parameter of type Label that is not nullable");
        addTestFromFile("MYT-550 Invoke Wrong Receiver Type", errorPath + "invokeWrongReceiverType.mt",
                        TestType::ERROR_EXPECTED,
                        "Receiver of type Other is not an instance of Target (Target.run())");
        addTestFromFile("MYT-550 Invoke Wrong Argument Type", errorPath + "invokeWrongArgType.mt",
                        TestType::ERROR_EXPECTED, "Argument 1 of Target.take(Label): expected Label, got Int");
        addTestFromFile("MYT-550 Invoke Wrong Argument Count", errorPath + "invokeWrongArgCount.mt",
                        TestType::ERROR_EXPECTED, "Target.add(int, int) takes 2 argument(s), got 3");
        addTestFromFile("MYT-550 Invoke Null Receiver For Instance Method", errorPath + "invokeNullReceiverInstance.mt",
                        TestType::ERROR_EXPECTED, "Cannot invoke instance method Target.run() on null");
        addTestFromFile("MYT-550 getMethod Ambiguous Arity", errorPath + "getMethodAmbiguousArity.mt",
                        TestType::ERROR_EXPECTED,
                        "Method show is ambiguous: show(int), show(Label). Use getMethod(name, Class[]) to pick one.");
    }

    void ReflectionTestSuite::setupMyt647Tests()
    {
        // === MYT-647: one await on an async invoke gives the method's value (canary flipped in setupMyt538Tests) ===
        addOutputVerificationTest("MYT-647 Invoke Async Await Int Value", passPath + "invokeAsyncAwaitIntValue.mt");
        addOutputVerificationTest("MYT-647 Invoke Async Void Gives Null", passPath + "invokeAsyncVoidGivesNull.mt");
        addOutputVerificationTest("MYT-647 Invoke Async Static And Override Value",
                                  passPath + "invokeAsyncStaticAndOverrideValue.mt");
        addOutputVerificationTest("MYT-647 Invoke Async Await Twice", passPath + "invokeAsyncAwaitTwice.mt");

        // === MYT-647: one level only, rejections unchanged ===
        addOutputVerificationTest("MYT-647 Invoke Async Nested Promise One Level",
                                  passPath + "invokeAsyncNestedPromiseOneLevel.mt");
        addOutputVerificationTest("MYT-647 Invoke Async Throw Caught By Base",
                                  passPath + "invokeAsyncThrowCaughtByBase.mt");

        // === MYT-647: JIT / OSR parity ===
        addOutputVerificationTest("MYT-647 Invoke Async Hot Loop", passPath + "invokeAsyncHotLoop.mt");
    }

    void ReflectionTestSuite::setupMyt551Tests()
    {
        // === MYT-551: the selected constructor runs (canary flipped in setupMyt538Tests) ===
        addOutputVerificationTest("MYT-551 Constructor By Types", passPath + "ctorByTypes.mt");
        addOutputVerificationTest("MYT-551 Constructor Exact, Not Selected By Arguments",
                                  passPath + "ctorExactNotArgSelected.mt");
        addOutputVerificationTest("MYT-551 getConstructor No Arg Implicit", passPath + "getConstructorNoArgImplicit.mt");

        // === MYT-551: closed generic constructor views (D2) ===
        addOutputVerificationTest("MYT-551 newInstance Closed Generic Views", passPath + "newInstanceClosedGenericViews.mt");
        addOutputVerificationTest("MYT-551 newInstance HashMap Native Store",
                                  passPath + "newInstanceHashMapNativeStore.mt");

        // === MYT-551: Class.newInstance(), access, value classes ===
        addOutputVerificationTest("MYT-551 Class newInstance No Arg", passPath + "classNewInstanceNoArg.mt");
        addOutputVerificationTest("MYT-551 Private Constructor Accessible", passPath + "privateCtorAccessible.mt");
        addOutputVerificationTest("MYT-551 newInstance Value Class", passPath + "newInstanceValueClass.mt");

        // === MYT-551: JIT / OSR parity ===
        addOutputVerificationTest("MYT-551 newInstance Hot Loop", passPath + "newInstanceHotLoop.mt");

        // === MYT-551: errors raised before the constructor runs ===
        addTestFromFile("MYT-551 newInstance Abstract", errorPath + "newInstanceAbstract.mt", TestType::ERROR_EXPECTED,
                        "Cannot instantiate abstract class: Shape");
        addTestFromFile("MYT-551 newInstance Interface", errorPath + "newInstanceInterface.mt",
                        TestType::ERROR_EXPECTED, "Cannot instantiate interface: Drawable");
        addTestFromFile("MYT-551 newInstance Wrong Arguments", errorPath + "newInstanceWrongArgs.mt",
                        TestType::ERROR_EXPECTED, "Argument 1 of new P(int): expected int, got String");
        addTestFromFile("MYT-551 newInstance Closed Wrong Type Argument", errorPath + "newInstanceClosedWrongTypeArg.mt",
                        TestType::ERROR_EXPECTED, "Argument 1 of new Holder<Int>(Int): expected Int, got String");
    }

    void ReflectionTestSuite::setupMyt552Tests()
    {
        // === MYT-552: what the target throws arrives wrapped (pin flipped in setupMyt538Tests) ===
        addOutputVerificationTest("MYT-552 Invoke Wraps Target Exception", passPath + "invokeWrapsTargetException.mt");
        addOutputVerificationTest("MYT-552 newInstance Wraps Target Exception",
                                  passPath + "newInstanceWrapsTargetException.mt");
        addOutputVerificationTest("MYT-552 Nested Invoke Message Flat", passPath + "nestedInvokeMessageFlat.mt");
        addOutputVerificationTest("MYT-552 Invoke Finally Runs Once", passPath + "invokeFinallyRunsOnce.mt");

        // === MYT-552: not wrapped ===
        addOutputVerificationTest("MYT-552 Reflection Errors Not Wrapped", passPath + "reflectionErrorsNotWrapped.mt");
        addOutputVerificationTest("MYT-552 Async Rejection Unwrapped", passPath + "invokeAsyncRejectionUnwrapped.mt");
        addOutputVerificationTest("MYT-743 Async Target Fails With An Error Of The Run Time",
                                  passPath + "myt743InvokeAsyncError_pass.mt");
        addOutputVerificationTest("MYT-744 A Lambda As Argument And Field Value", passPath + "myt744LambdaArguments.mt");
        // "Without lib/reflect the original propagates" is host-driven since
        // MYT-555 (setupMyt555Tests).

        // === MYT-552: lib/mtest classifies the cause ===
        addOutputVerificationTest("MYT-552 mtest Classifies Thrown Cause", passPath + "mtestClassifiesThrownCause.mt");

        // === MYT-552: JIT / OSR parity ===
        addOutputVerificationTest("MYT-552 Invoke Throw Hot Loop", passPath + "invokeThrowHotLoop.mt");
    }
}
