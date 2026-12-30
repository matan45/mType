#include "LambdaTestSuite.hpp"
#include <string>
#include <utility>
#include <vector>

namespace tests::testSuite
{
    using namespace testFramework;

    void LambdaTestSuite::setupTests()
    {
        // Basic lambda functionality tests
        addOutputVerificationTest("Basic Expression Lambda",
                        passPath + "basicExpressionLambda.mt");
        addOutputVerificationTest("Basic Block Lambda",
                        passPath + "basicBlockLambda.mt");

        // Functional interface tests
        addOutputVerificationTest("Runnable Interface",
                        passPath + "runnableInterface.mt");
        addOutputVerificationTest("Supplier Interface",
                        passPath + "supplierInterface.mt");
        addOutputVerificationTest("Consumer Interface",
                        passPath + "consumerInterface.mt");
        addOutputVerificationTest("Predicate Interface",
                        passPath + "predicateInterface.mt");
        addOutputVerificationTest("Interface as Parameter",
                        passPath + "interfaceAsParameter.mt");

        addOutputVerificationTest("lambda interface test",
                        passPath + "lambda_interface_test.mt");

        // Advanced lambda tests
        addOutputVerificationTest("Multi-Parameter Lambda",
                        passPath + "multiParameterLambda.mt");
        addOutputVerificationTest("Complex Block Lambda",
                        passPath + "complexBlockLambda.mt");

        // Closure capture tests
        addOutputVerificationTest("Closure Variable Capture",
                        passPath + "closureCapture.mt");
        addOutputVerificationTest("Nested Closure",
                        passPath + "nestedClosure.mt");
        addOutputVerificationTest("Closure Block Lambda",
                        passPath + "closureBlockLambda.mt");
        addOutputVerificationTest("Closure Capture Edge Cases",
                        passPath + "closureCaptureEdgeCases.mt");

        // Class integration tests
        addOutputVerificationTest("Lambda Instance Field Access",
                        passPath + "classInstanceFieldAccess.mt");
        addOutputVerificationTest("Lambda This Keyword Access",
                        passPath + "classThisKeyword.mt");
        addOutputVerificationTest("Lambda Static Field Access",
                        passPath + "classStaticAccess.mt");
        addOutputVerificationTest("Lambda Method Parameter Capture",
                        passPath + "classMethodParameters.mt");
        addOutputVerificationTest("Lambda Complex Class Integration",
                        passPath + "classComplexIntegration.mt");
        addOutputVerificationTest("Lambda Super Access",
                        passPath + "lambdaSuperAccess.mt");

        // Memory management and advanced tests
        addOutputVerificationTest("Lambda Interface Memory Management",
                        passPath + "test_lambda_interface_memory_mgmt.mt");

        // Lambda lifecycle edge case tests
        addOutputVerificationTest("Lambda Lifecycle Basic",
                        passPath + "lambdaLifecycleBasic.mt");
        addOutputVerificationTest("Lambda Lifecycle Scope",
                        passPath + "lambdaLifecycleScope.mt");
        addOutputVerificationTest("Lambda Lifecycle Stress",
                        passPath + "lambdaLifecycleStress.mt");
        addOutputVerificationTest("Lambda Lifecycle Expired",
                        passPath + "lambdaLifecycleExpired.mt");

        // === NEW EDGE CASE TESTS ===
        // Advanced lambda and control flow scenarios

        addOutputVerificationTest("Lambda With Break",
                        passPath + "lambdaWithBreak.mt");
        addOutputVerificationTest("Lambda Try Catch Finally",
                        passPath + "lambdaTryCatchFinally.mt");
        addOutputVerificationTest("Lambda With Throw",
                        passPath + "lambdaWithThrow.mt");

        // Error tests (expected to fail)
        addTestFromFile("Lambda Parameter Type Mismatch",
                        errorPath + "lambdaParameterTypeMismatch.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Lambda Return Type Mismatch",
                        errorPath + "lambdaReturnTypeMismatch.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Lambda Catch NonException",
                        errorPath + "lambdaCatchNonException.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Lambda Parameter Count Mismatch",
                        errorPath + "lambdaParameterCountMismatch.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Lambda to Non-Functional Interface",
                        errorPath + "lambdaToNonFunctionalInterface.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Lambda to Undefined Interface",
                        errorPath + "lambdaToUndefinedInterface.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Lambda Syntax Error",
                        errorPath + "lambdaSyntaxError.mt",
                        TestType::ERROR_EXPECTED);

        // === NEW EDGE CASE ERROR TESTS ===
        // Advanced lambda error scenarios

        addTestFromFile("Break In Lambda Error",
                        errorPath + "breakInLambdaError.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Continue In Lambda Error",
                        errorPath + "continueInLambdaError.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Lambda Super In Static Context Error",
                        errorPath + "lambdaSuperStaticContext.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Lambda Circular Reference Error",
                        errorPath + "lambdaCircularReference.mt",
                        TestType::ERROR_EXPECTED);

        // ====================================
        // Generics & Type Inference Tests
        // ====================================
        addOutputVerificationTest("Lambda Generic Type Inference",
                        passPath + "lambdaGenericTypeInference.mt");
        addOutputVerificationTest("Lambda Nested Generic Interface",
                        passPath + "lambdaNestedGenericInterface.mt");
        addOutputVerificationTest("Lambda Generic Method Inference",
                        passPath + "lambdaGenericMethodInference.mt");
        addOutputVerificationTest("Lambda Bounded Generics",
                        passPath + "lambdaBoundedGenerics.mt");
        addOutputVerificationTest("Lambda Generic Variance",
                        passPath + "lambdaGenericVariance.mt");
        addOutputVerificationTest("Lambda Generic Array Transform",
                        passPath + "lambdaGenericArrayTransform.mt");
        addOutputVerificationTest("Lambda Multiple Type Parameters",
                        passPath + "lambdaMultipleTypeParams.mt");
        addOutputVerificationTest("Lambda Generic Constraints",
                        passPath + "lambdaGenericConstraints.mt");

        // Generics error tests
        addTestFromFile("Lambda Raw Generic Type Error",
                        errorPath + "lambdaRawGenericType.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Lambda Generic Mismatch Error",
                        errorPath + "lambdaGenericMismatch.mt",
                        TestType::ERROR_EXPECTED);

        // ====================================
        // Advanced Closures Tests
        // ====================================
        addOutputVerificationTest("Lambda Double Closure",
                        passPath + "lambdaDoubleClosure.mt");
        addOutputVerificationTest("Lambda Recursive Closure",
                        passPath + "lambdaRecursiveClosure.mt");
        addOutputVerificationTest("Lambda Mutable Capture",
                        passPath + "lambdaMutableCapture.mt");
        addOutputVerificationTest("Lambda Nested Class Capture",
                        passPath + "lambdaNestedClassCapture.mt");
        addOutputVerificationTest("Lambda Capture Final",
                        passPath + "lambdaCaptureFinal.mt");
        addOutputVerificationTest("Lambda Closure Modification",
                        passPath + "lambdaClosureModification.mt");
        addOutputVerificationTest("Lambda Capture In Loop",
                        passPath + "lambdaCaptureInLoop.mt");

        // ====================================
        // Return Types Tests
        // ====================================
        addOutputVerificationTest("Lambda Implicit Void Return",
                        passPath + "lambdaImplicitVoidReturn.mt");
        addOutputVerificationTest("Lambda Multiple Return Paths",
                        passPath + "lambdaMultipleReturnPaths.mt");
        addOutputVerificationTest("Lambda Null Return",
                        passPath + "lambdaNullReturn.mt");
        addOutputVerificationTest("Lambda Subtype Return",
                        passPath + "lambdaSubtypeReturn.mt");
        addOutputVerificationTest("Lambda Array Return",
                        passPath + "lambdaArrayReturn.mt");

        // Return types error tests
        addTestFromFile("Lambda Missing Return Error",
                        errorPath + "lambdaMissingReturn.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Lambda Missing Return On One Path",
                        errorPath + "lambdaMissingReturnOnePath.mt",
                        TestType::ERROR_EXPECTED,
                        "Lambda for 'apply' must return a value of type 'int' on all code paths");
        addTestFromFile("Lambda Conflicting Returns Error",
                        errorPath + "lambdaConflictingReturns.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Lambda Closure Shadowing",
                        errorPath + "lambdaClosureShadowing.mt",
                        TestType::ERROR_EXPECTED);

        // ====================================
        // Exception Handling Tests
        // ====================================
        addOutputVerificationTest("Lambda Exception Compatibility",
                        passPath + "lambdaExceptionCompatibility.mt");
        addOutputVerificationTest("Lambda Finally With Return",
                        passPath + "lambdaFinallyWithReturn.mt");
        addOutputVerificationTest("Lambda Nested Try Catch",
                        passPath + "lambdaNestedTryCatch.mt");
        addOutputVerificationTest("Lambda Exception In Parameter",
                        passPath + "lambdaExceptionInParameter.mt");
        addOutputVerificationTest("Lambda Resource Cleanup",
                        passPath + "lambdaResourceCleanup.mt");

        // ====================================
        // Scope & Visibility Tests
        // ====================================
        addOutputVerificationTest("Lambda Private Member Access",
                        passPath + "lambdaPrivateMemberAccess.mt");
        addOutputVerificationTest("Lambda Protected Access",
                        passPath + "lambdaProtectedAccess.mt");
        addOutputVerificationTest("Lambda Anonymous Block Lambda",
                        passPath + "lambdaAnonymousBlockLambda.mt");
        addOutputVerificationTest("Lambda In Constructor",
                        passPath + "lambdaInConstructor.mt");
        addOutputVerificationTest("Lambda In Static Initializer",
                        passPath + "lambdaInStaticInitializer.mt");
        addOutputVerificationTest("Lambda Access Enclosing Private",
                        passPath + "lambdaAccessEnclosingPrivate.mt");

        // ====================================
        // Composition Tests
        // ====================================
        addOutputVerificationTest("Lambda Function Composition",
                        passPath + "lambdaFunctionComposition.mt");
        addOutputVerificationTest("Lambda Currying",
                        passPath + "lambdaCurrying.mt");
        addOutputVerificationTest("Lambda Pipeline",
                        passPath + "lambdaPipeline.mt");
        addOutputVerificationTest("Lambda Callback Chain",
                        passPath + "lambdaCallbackChain.mt");
        addOutputVerificationTest("Lambda Conditional Chain",
                        passPath + "lambdaConditionalChain.mt");

        // ====================================
        // Special Values Tests
        // ====================================
        addOutputVerificationTest("Lambda Capture Null",
                        passPath + "lambdaCaptureNull.mt");
        addOutputVerificationTest("Lambda Null Parameter",
                        passPath + "lambdaNullParameter.mt");
        addOutputVerificationTest("Lambda Null Lambda Variable",
                        passPath + "lambdaNullLambdaVariable.mt");
        addOutputVerificationTest("Lambda Zero Length Array",
                        passPath + "lambdaZeroLengthArray.mt");
        addOutputVerificationTest("Lambda Division By Zero",
                        passPath + "lambdaDivisionByZero.mt");
        addOutputVerificationTest("Lambda String Edge Cases",
                        passPath + "lambdaStringEdgeCases.mt");

        // ====================================
        // Performance Tests
        // ====================================
        addOutputVerificationTest("Lambda Deep Nesting",
                        passPath + "lambdaDeepNesting.mt");
        addOutputVerificationTest("Lambda Tight Loop Performance",
                        passPath + "lambdaTightLoopPerformance.mt");

        // ====================================
        // EDGE CASE TESTS - empty/zero/curry/this-capture
        // ====================================
        addOutputVerificationTest("Empty Lambda Body",
                        passPath + "emptyLambdaBody.mt");
        addOutputVerificationTest("Lambda Returning This",
                        passPath + "lambdaReturningThis.mt");
        addOutputVerificationTest("Lambda Zero Params",
                        passPath + "lambdaZeroParams.mt");
        addOutputVerificationTest("Nested Lambda Curry",
                        passPath + "nestedLambdaCurry.mt");

        // MYT-215: capturing a mutated variable in a lambda inside a loop is
        // rejected at compile time (Java-style "must be effectively final").
        addTestFromFile("Lambda Capture Mutable Loop Var Error (MYT-215)",
                        errorPath + "lambdaCaptureMutableLoopVar.mt",
                        TestType::ERROR_EXPECTED);

        // === MYT-609: a captured type-inferred local keeps its type ===
        addOutputVerificationTest("MYT-609 Captured Inferred Local Widens In A Lambda",
                        passPath + "myt609LambdaCapturedInferredLocal.mt");

        // === MYT-612: a variable declared in a loop is captured per iteration (Java's rule) ===
        addOutputVerificationTest("MYT-612 Per-Iteration Capture Of Loop Variables",
                        passPath + "myt612PerIterationCapture.mt");
        addOutputVerificationTest("MYT-612 Lambda Reads Back Its Reassigned Parameter",
                        passPath + "myt612LambdaParameterReassigned.mt");
        addTestFromFile("MYT-612 Loop Variable Assigned After The Lambda Captures It",
                        errorPath + "myt612CaptureReassignedAfterLambda.mt",
                        TestType::ERROR_EXPECTED,
                        "assigned after the lambda captures it");
        addTestFromFile("MYT-612 Loop Variable Assigned Inside The Capturing Lambda",
                        errorPath + "myt612CaptureAssignedInsideLambda.mt",
                        TestType::ERROR_EXPECTED,
                        "assigned after the lambda captures it");
        addTestFromFile("MYT-612 Loop Variable Assigned Again By An Inner Loop",
                        errorPath + "myt612CaptureInnerLoopReassign.mt",
                        TestType::ERROR_EXPECTED,
                        "assigned after the lambda captures it");
        addTestFromFile("MYT-612 Break In A Lambda Written Inside A Loop",
                        errorPath + "myt612BreakInsideLambdaInLoop.mt",
                        TestType::ERROR_EXPECTED,
                        "myt612BreakInsideLambdaInLoop.mt:9:23: Break outside of loop or switch");
        addTestFromFile("MYT-612 Continue In A Lambda Written Inside A Loop",
                        errorPath + "myt612ContinueInsideLambdaInLoop.mt",
                        TestType::ERROR_EXPECTED,
                        "myt612ContinueInsideLambdaInLoop.mt:7:23: Continue outside of loop");
        addTestFromFile("MYT-612 Field Store On A Captured Loop Value Object",
                        errorPath + "myt612PerIterationValueFieldWrite.mt",
                        TestType::ERROR_EXPECTED,
                        "assigned after the lambda captures it");
        // MYT-631: a call of a method that changes `this` stores to the variable too.
        addOutputVerificationTest("MYT-631 Changing Method Before The Capture, Reading Method After",
                        passPath + "myt631CaptureAfterMutatingCall.mt");
        addTestFromFile("MYT-631 Changing Method On A Captured Loop Value Object",
                        errorPath + "myt631CaptureChangedByCallAfterLambda.mt",
                        TestType::ERROR_EXPECTED,
                        "assigned after the lambda captures it");

        // === MYT-622: a lambda's store to a captured local is not lost ===
        // Creating a later lambda in the same function, and nested lambdas.
        addOutputVerificationTest("MYT-622 Captured Write Survives A Later Lambda",
                        passPath + "myt622CapturedWriteSurvivesLaterLambda.mt");
        // Readers that take locals from the operand stack (quickened loads,
        // OSR, array length, fused call sites) see the lambda's store.
        addOutputVerificationTest("MYT-622 Captured Write Seen By Direct Stack Readers",
                        passPath + "myt622CapturedWriteDirectReaders.mt");

        // === MYT-613: a lambda captures only the variables its body names ===
        addOutputVerificationTest("MYT-613 Lambda In A Function With 140 Locals",
                        passPath + "myt613LambdaCapturesOnlyReferenced.mt");
        addTestFromFile("MYT-613 Lambda Naming More Variables Than It Can Capture",
                        errorPath + "myt613LambdaTooManyCaptures.mt",
                        TestType::ERROR_EXPECTED,
                        "A lambda here captures too many variables (130)");

        // === MYT-723: Object's methods on a lambda do not run its body ===
        addOutputVerificationTest("MYT-723 Object Methods On A Lambda",
                        passPath + "myt723LambdaObjectMethods.mt");
        addMtcRoundTripTest("MYT-723 Object Methods On A Lambda (.mtc)",
                        passPath + "myt723LambdaObjectMethods.mt");

        addOutputVerificationTest("MYT-745 Lambda Calls Mixed With Object's Methods",
                        passPath + "myt745LambdaCallByName.mt");

        addOutputVerificationTest("MYT-724 Method.invoke Of An Object Method On A Lambda",
                        passPath + "myt724LambdaInvokeObjectMethod.mt");

        // === Object's methods do not count for a functional interface ===
        addOutputVerificationTest("Functional Interface Redeclaring Object's Methods",
                        passPath + "functionalInterfaceObjectMethods.mt");
        addMtcRoundTripTest("Functional Interface Redeclaring Object's Methods (.mtc)",
                        passPath + "functionalInterfaceObjectMethods.mt");
        addTestFromFile("Lambda For An Interface With equals(int) Too",
                        errorPath + "functionalInterfaceTwoOwnMethods.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign lambda to non-functional interface 'Two'");
        addTestFromFile("Lambda Is Checked Against The Interface's Own Method",
                        errorPath + "functionalInterfaceObjectMethodsArity.mt",
                        TestType::ERROR_EXPECTED,
                        "interface method 'run' expects 1 parameter(s)");

        // === print shows a lambda or an array as concatenation does ===
        addOutputVerificationTest("Print A Lambda And An Array",
                        passPath + "printLambdaAndArray.mt");

        // === A lambda's result is a return value ===
        addOutputVerificationTest("Lambda Result Is Converted",
                        passPath + "lambdaResultConverted.mt");
        addMtcRoundTripTest("Lambda Result Is Converted (.mtc)",
                        passPath + "lambdaResultConverted.mt");
        addTestFromFile("Lambda Result Of A Bound Type Parameter",
                        errorPath + "lambdaResultTypeParameter.mt",
                        TestType::ERROR_EXPECTED, "cannot assign Int to String");
        addTestFromFile("Lambda Result In An Argument",
                        errorPath + "lambdaResultInArgument.mt",
                        TestType::ERROR_EXPECTED, "expected string but got int");
        addTestFromFile("Lambda Result Null For A Non-Nullable Return",
                        errorPath + "lambdaResultNull.mt",
                        TestType::ERROR_EXPECTED, "non-nullable return type 'string'");
        addTestFromFile("Lambda Returns Nothing For A Value",
                        errorPath + "lambdaResultBareReturn.mt",
                        TestType::ERROR_EXPECTED, "expected string but got void");
        addTestFromFile("Async Lambda Result Of Another Type",
                        errorPath + "lambdaResultAsync.mt",
                        TestType::ERROR_EXPECTED, "expected Promise<Int> but got string");

        // === The body may be an assignment ===
        addOutputVerificationTest("Lambda Assignment Body", passPath + "lambdaAssignmentBody.mt");
        addMtcRoundTripTest("Lambda Assignment Body (.mtc)", passPath + "lambdaAssignmentBody.mt");
        addTestFromFile("Lambda Assignment Body: Its Value Is The Result",
                        errorPath + "lambdaAssignmentWrongResult.mt",
                        TestType::ERROR_EXPECTED, "Return type mismatch: expected string but got int");
        addTestFromFile("Lambda Assignment Body: The Stored Value Is Checked",
                        errorPath + "lambdaAssignmentWrongValue.mt",
                        TestType::ERROR_EXPECTED, "cannot assign string to int");
        addTestFromFile("Lambda Assignment Body: A Final Variable",
                        errorPath + "lambdaAssignmentFinal.mt",
                        TestType::ERROR_EXPECTED, "Cannot assign to final variable 'total'");
        addTestFromFile("Lambda Assignment Body: A Variable Of A Loop Around It",
                        errorPath + "lambdaAssignmentCaptured.mt",
                        TestType::ERROR_EXPECTED, "assigned after the lambda captures it");

        // === A final variable stays final in a lambda ===
        for (const auto& [fixture, message] : std::vector<std::pair<std::string, std::string>>{
                 {"lambdaAssignsFinalLocal", "Cannot reassign final local variable 'x'"},
                 {"lambdaCompoundFinalLocal", "Cannot reassign final local variable 'x'"},
                 {"lambdaIncrementsFinalLocal", "Cannot increment/decrement final local variable 'x'"},
                 {"nestedLambdaAssignsFinalLocal", "Cannot reassign final local variable 'x'"},
                 {"lambdaAssignsFinalField", "Cannot modify a field of final variable 'p'"}})
        {
            addTestFromFile("Final Variable In A Lambda: " + fixture, errorPath + fixture + ".mt",
                            TestType::ERROR_EXPECTED, message);
        }

        // === A lambda is a branch of `?:` ===
        addOutputVerificationTest("Lambda In A Conditional", passPath + "lambdaInConditional.mt");

        // === MYT-744: a lambda for a method that returns a Promise ===
        addOutputVerificationTest("MYT-744 Lambda Returns A Promise",
                        passPath + "lambdaReturnsPromise.mt");
        addMtcRoundTripTest("MYT-744 Lambda Returns A Promise (.mtc)",
                        passPath + "lambdaReturnsPromise.mt");
        addOutputVerificationTest("MYT-744 Methods An Async Lambda Fits",
                        passPath + "asyncLambdaTargets.mt");
        addTestFromFile("MYT-744 Value For A Promise",
                        errorPath + "lambdaPromiseValue.mt",
                        TestType::ERROR_EXPECTED,
                        "expected Promise<Int> but got Int. Return a Promise<Int>, or make the lambda async.");
        addTestFromFile("MYT-744 Primitive For A Promise",
                        errorPath + "lambdaPromisePrimitive.mt",
                        TestType::ERROR_EXPECTED,
                        "expected Promise<Int> but got int. Return a Promise<Int>, or make the lambda async.");
        addTestFromFile("MYT-744 Promise Of Another Type",
                        errorPath + "lambdaPromiseWrongInner.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot assign Promise<String> to Promise<Int>");
        addTestFromFile("MYT-744 Null For A Promise",
                        errorPath + "lambdaPromiseNull.mt",
                        TestType::ERROR_EXPECTED,
                        "non-nullable return type 'Promise<Int>'");
        addTestFromFile("MYT-744 Bare Return For A Promise",
                        errorPath + "lambdaPromiseBareReturn.mt",
                        TestType::ERROR_EXPECTED,
                        "expected Promise<Int> but got void");
        addTestFromFile("MYT-744 Block Without A Return For A Promise",
                        errorPath + "lambdaPromiseMissingReturn.mt",
                        TestType::ERROR_EXPECTED,
                        "must return a value of type 'Promise<void>'");
        addTestFromFile("MYT-744 Value For A Promise In An Argument",
                        errorPath + "lambdaPromiseInArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "expected Promise<Int> but got Int");
        addTestFromFile("MYT-744 Value For A Promise In A Field",
                        errorPath + "lambdaPromiseInField.mt",
                        TestType::ERROR_EXPECTED,
                        "expected Promise<Int> but got Int");
        addTestFromFile("MYT-744 Second Return For A Promise",
                        errorPath + "lambdaPromiseSecondReturn.mt",
                        TestType::ERROR_EXPECTED,
                        "expected Promise<Int> but got Int");
        addTestFromFile("MYT-744 Type Parameter Bound To A Promise",
                        errorPath + "lambdaPromiseTypeParameter.mt",
                        TestType::ERROR_EXPECTED,
                        "expected Promise<Int> but got Int");
        addTestFromFile("MYT-744 Promise Of A Type Parameter",
                        errorPath + "lambdaPromiseInGenericCode.mt",
                        TestType::ERROR_EXPECTED,
                        "expected Promise<V> but got V");
        addTestFromFile("MYT-744 Async Lambda For A Method Without Promise",
                        errorPath + "asyncLambdaForPlainMethod.mt",
                        TestType::ERROR_EXPECTED,
                        "An async lambda returns a Promise, but 'run' of 'Num' returns Int");
        addTestFromFile("MYT-744 Async Lambda For A Bound Type Parameter",
                        errorPath + "asyncLambdaForBoundParameter.mt",
                        TestType::ERROR_EXPECTED,
                        "An async lambda returns a Promise, but 'get' of 'Source' returns String");
        addTestFromFile("MYT-744 Async Block For Promise<void> Returns A Value",
                        errorPath + "asyncLambdaVoidReturnsValue.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot return a value from a lambda for a method with return type 'Promise<void>'");
        addTestFromFile("MYT-744 Block For A Void Method Returns A Value",
                        errorPath + "voidLambdaReturnsValue.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot return a value from a lambda for a method with return type 'void'");

        // === MYT-744: every place that takes a lambda checks its target ===
        addOutputVerificationTest("MYT-744 Places That Take A Lambda",
                        passPath + "lambdaTargetPlaces.mt");
        addMtcRoundTripTest("MYT-744 Places That Take A Lambda (.mtc)",
                        passPath + "lambdaTargetPlaces.mt");
        addTestFromFile("MYT-744 Lambda Parameter Count In An Argument",
                        errorPath + "lambdaCountInArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "Lambda parameter count mismatch for interface 'Num'. Lambda has 0 parameter(s) but interface method 'run' expects 1");
        addTestFromFile("MYT-744 Lambda Parameter Count In An Assignment",
                        errorPath + "lambdaCountInReassignment.mt",
                        TestType::ERROR_EXPECTED,
                        "Lambda parameter count mismatch for interface 'Num'. Lambda has 2 parameter(s)");
        addTestFromFile("MYT-744 Lambda Parameter Count In A Generic Call",
                        errorPath + "lambdaCountInGenericCall.mt",
                        TestType::ERROR_EXPECTED,
                        "Lambda parameter count mismatch for interface 'Fn<Zed>'. Lambda has 0 parameter(s)");
        addTestFromFile("MYT-744 Lambda Parameter Count In Generic Code",
                        errorPath + "lambdaCountInGenericReturn.mt",
                        TestType::ERROR_EXPECTED,
                        "Lambda parameter count mismatch for interface 'Fn<T>'. Lambda has 0 parameter(s)");
        addTestFromFile("MYT-744 Lambda For Two Methods In An Argument",
                        errorPath + "lambdaNotFunctionalInArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign lambda to non-functional interface 'Two'");
        addTestFromFile("MYT-744 Lambda For A Class",
                        errorPath + "lambdaForClass.mt",
                        TestType::ERROR_EXPECTED,
                        "A lambda needs a functional interface, but 'Zed' is a class");
        addTestFromFile("MYT-744 Lambda For A Promise",
                        errorPath + "lambdaForPromise.mt",
                        TestType::ERROR_EXPECTED,
                        "A lambda needs a functional interface, but 'Promise<Zed>' is a class");
        addTestFromFile("MYT-744 Lambda For An Array",
                        errorPath + "lambdaForArray.mt",
                        TestType::ERROR_EXPECTED,
                        "A lambda needs a functional interface, but 'Num[]' is an array");
        addTestFromFile("MYT-744 Lambda For A Type Parameter",
                        errorPath + "lambdaForTypeParameter.mt",
                        TestType::ERROR_EXPECTED,
                        "A lambda needs a functional interface, but 'T' is a type parameter");
        addTestFromFile("MYT-744 Lambda Parameters In A Generic Return",
                        errorPath + "lambdaInGenericReturn.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'nope' not found on type parameter 'T'");
        addTestFromFile("MYT-744 Lambda Parameters In A Generic Field",
                        errorPath + "lambdaInGenericField.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'nope' not found on type parameter 'T'");
        addInheritedMethodTests();
        addInterfaceTests();
    }

    void LambdaTestSuite::addInheritedMethodTests()
    {
        // === MYT-744: a method an interface inherits ===
        addOutputVerificationTest("MYT-744 Lambda For An Inherited Method",
                        passPath + "myt744InheritedMethod.mt");
        addMtcRoundTripTest("MYT-744 Lambda For An Inherited Method (.mtc)",
                        passPath + "myt744InheritedMethod.mt");
        addTestFromFile("MYT-744 One Method Of Its Own And An Inherited One",
                        errorPath + "myt744InheritedMethodAndOwn.mt",
                        TestType::ERROR_EXPECTED,
                        "Interface 'More' has 2 methods (inherited ones included)");
        addTestFromFile("MYT-744 Two Inherited Methods",
                        errorPath + "myt744InheritedMethodsOfTwo.mt",
                        TestType::ERROR_EXPECTED,
                        "Interface 'Both' has 2 methods (inherited ones included)");
        addTestFromFile("MYT-744 Parameter Count Of An Inherited Method",
                        errorPath + "myt744InheritedMethodCount.mt",
                        TestType::ERROR_EXPECTED,
                        "Lambda parameter count mismatch for interface 'Child'. Lambda has 0 parameter(s) but interface method 'run' expects 1");
        addTestFromFile("MYT-744 Result Type Of An Inherited Method",
                        errorPath + "myt744InheritedMethodResult.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot assign String to Int");
        addTestFromFile("MYT-744 Two Inherited Methods With Other Types",
                        errorPath + "myt744InheritedMethodTypes.mt",
                        TestType::ERROR_EXPECTED,
                        "Interface 'Both' has 2 methods (inherited ones included)");
        addTestFromFile("MYT-744 Null For The Stricter Of Two Inherited Methods",
                        errorPath + "myt744InheritedMethodNull.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot return nullable value from function with non-nullable return type 'Int'");
    }

    void LambdaTestSuite::addInterfaceTests()
    {
        // === MYT-752: a lambda for a parameter whose type parameter is bound ===
        addOutputVerificationTest("MYT-752 Lambda For A Bound Parameter",
                        passPath + "myt752LambdaForBoundParameter.mt");
        addMtcRoundTripTest("MYT-752 Lambda For A Bound Parameter (.mtc)",
                        passPath + "myt752LambdaForBoundParameter.mt");
        addTestFromFile("MYT-752 Lambda Parameter Is A Type Parameter",
                        errorPath + "myt752LambdaParameterIsT.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot assign T to Int (T is a type parameter of 'run' and may be any type)");

        // === MYT-744: a lambda knows its interface at run time ===
        addOutputVerificationTest("MYT-744 The Interface Of A Lambda",
                        passPath + "myt744LambdaInterface.mt");
        addMtcRoundTripTest("MYT-744 The Interface Of A Lambda (.mtc)",
                        passPath + "myt744LambdaInterface.mt");
        addOutputVerificationTest("MYT-754 Lambdas Created By Compiled Code", passPath + "jitLambdaCreation.mt");
        addMtcRoundTripTest("MYT-754 Lambdas Created By Compiled Code (.mtc)", passPath + "jitLambdaCreation.mt");
        addTestFromFile("MYT-744 Cast To Another Interface",
                        errorPath + "myt744LambdaCastWrongInterface.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot cast a lambda for Num to Printer");

        // === MYT-753: a cast and async in front of a lambda without parentheses ===
        addOutputVerificationTest("MYT-753 Cast And Async Before A Lambda", passPath + "myt753CastLambda.mt");
        addMtcRoundTripTest("MYT-753 Cast And Async Before A Lambda (.mtc)", passPath + "myt753CastLambda.mt");
        addTestFromFile("MYT-753 Async Without A Lambda", errorPath + "myt753AsyncWithoutLambda.mt",
                        TestType::ERROR_EXPECTED, "'async' belongs in front of a lambda");
    }
}
