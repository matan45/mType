#include "NullSafetyTestSuite.hpp"
#include <string>
#include <utility>
#include <vector>

namespace tests::testSuite
{
    using namespace testFramework;

    void NullSafetyTestSuite::setupTests()
    {
        // === NULLABLE TYPE BASICS ===
        addOutputVerificationTest("Nullable Type Basic",
                        passPath + "nullableTypeBasic.mt");

        // === SMART CAST (NULL NARROWING) ===
        addOutputVerificationTest("Smart Cast Basic",
                        passPath + "smartCastBasic.mt");

        // === NULLABLE FUNCTION PARAMS & RETURN TYPES ===
        addOutputVerificationTest("Nullable Function Params",
                        passPath + "nullableFunctionParams.mt");

        // === NULLABLE VALUE OBJECTS ===
        addOutputVerificationTest("Nullable Value Object",
                        passPath + "nullableValueObject.mt");

        // === JIT NULL CHECK ELIMINATION ===
        addOutputVerificationTest("JIT Null Check Elimination",
                        passPath + "jitNullCheckElimination.mt");

        // === NULL SAFE PARAM AND RETURN ===
        addOutputVerificationTest("Null Safe Param and Return",
                        passPath + "nullSafeParamAndReturn.mt");

        // === GUARD CLAUSE NARROWING ===
        addOutputVerificationTest("Guard Clause Narrowing",
                        passPath + "guardClauseNarrowing.mt");
        addOutputVerificationTest("Short-Circuit && Null Guard",
                        passPath + "shortCircuitAndNullGuard.mt");
        addOutputVerificationTest("Short-Circuit || Null Guard",
                        passPath + "shortCircuitOrNullGuard.mt");
        addOutputVerificationTest("Compound If Condition Narrowing",
                        passPath + "compoundIfConditionNarrowing.mt");
        addOutputVerificationTest("Compound Guard Clause Narrowing",
                        passPath + "compoundGuardClauseNarrowing.mt");

        // === ERROR TESTS ===
        addTestFromFile("Null to Non-Nullable Assignment",
                        errorPath + "nullToNonNullable_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Nullable Primitive Type",
                        errorPath + "nullablePrimitiveType_error.mt",
                        TestType::ERROR_EXPECTED);

        // === COMPILE-TIME NULL SAFETY ENFORCEMENT ===
        addTestFromFile("Member Access on Nullable Receiver",
                        errorPath + "memberAccessOnNullable_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Method Call on Nullable Receiver",
                        errorPath + "methodCallOnNullable_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Member Assignment on Nullable Receiver",
                        errorPath + "memberAssignOnNullable_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Chained Access Through Nullable Field",
                        errorPath + "chainedAccessThroughNullable_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Null Arg to Non-Null Parameter",
                        errorPath + "nullArgToNonNullParam_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Nullable Arg to Non-Null Parameter",
                        errorPath + "nullableArgToNonNullParam_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Null Arg to Non-Null Constructor Parameter",
                        errorPath + "nullArgToNonNullCtorParam_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Return Null from Non-Null Function",
                        errorPath + "returnNullFromNonNull_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Nullable Parameter Not Narrowed",
                        errorPath + "nullableParamNotNarrowed_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Guard Clause Without Exit Not Narrowed",
                        errorPath + "guardClauseNoExit_error.mt",
                        TestType::ERROR_EXPECTED);

        // === NARROWING EDGE CASES ===
        addOutputVerificationTest("Else-Branch Method Dispatch",
                        passPath + "elseBranchMethodDispatch.mt");
        addOutputVerificationTest("Throw Guard Narrowing",
                        passPath + "throwGuardNarrowing.mt");
        addOutputVerificationTest("While Loop Narrowing",
                        passPath + "whileLoopNarrowing.mt");
        addOutputVerificationTest("Nested Narrowing",
                        passPath + "nestedNarrowing.mt");
        addTestFromFile("Narrowing Scoped to If Block",
                        errorPath + "narrowingScopedToIfBlock_error.mt",
                        TestType::ERROR_EXPECTED);

        // === LOOP EXIT GUARD NARROWING (MYT-381) ===
        addOutputVerificationTest("Continue Guard Narrowing",
                        passPath + "continueGuardNarrowing.mt");
        addOutputVerificationTest("Break Guard Narrowing",
                        passPath + "breakGuardNarrowing.mt");
        addOutputVerificationTest("Do-While Guard Narrowing",
                        passPath + "doWhileGuardNarrowing.mt");
        // MYT-384: break in a loop nested inside a switch case binds to the
        // loop, so the break-guard narrows for the rest of the loop body.
        addOutputVerificationTest("Break Guard Loop Inside Switch",
                        passPath + "breakGuardLoopInsideSwitch.mt");
        addTestFromFile("Narrowing Not Leaked Past Loop",
                        errorPath + "narrowingNotLeakedPastLoop_error.mt",
                        TestType::ERROR_EXPECTED,
                        "nullable receiver");
        addTestFromFile("Break Guard Inside Switch Not Narrowed",
                        errorPath + "breakGuardInsideSwitch_error.mt",
                        TestType::ERROR_EXPECTED,
                        "nullable receiver");

        // === FIELDS AND CHAINED ACCESS ===
        addOutputVerificationTest("Nullable Field Assign and Get",
                        passPath + "nullableFieldAssignAndGet.mt");
        addOutputVerificationTest("Local Copy of Field Narrowed",
                        passPath + "localCopyOfFieldNarrowed.mt");
        addOutputVerificationTest("Nullable Field Defaults to Null",
                        passPath + "nullableFieldDefaultsToNull.mt");
        // === ARRAYS WITH NULLABLE ELEMENTS ===
        addOutputVerificationTest("Object Array Defaults Null",
                        passPath + "objectArrayDefaultsNull.mt");
        addOutputVerificationTest("Array Iterate With Null Check",
                        passPath + "arrayIterateWithNullCheck.mt");
        addOutputVerificationTest("Local Copy From Array Narrowed",
                        passPath + "localCopyFromArrayNarrowed.mt");
        addOutputVerificationTest("Array Element Null Then Reassign",
                        passPath + "arrayElementNullThenReassign.mt");

        // === INTERFACES, INHERITANCE, OBJECT ===
        addOutputVerificationTest("Nullable Interface Receiver",
                        passPath + "nullableInterfaceReceiver.mt");
        addOutputVerificationTest("Nullable Inherited Receiver",
                        passPath + "nullableInheritedReceiver.mt");
        addOutputVerificationTest("Nullable Object Receiver",
                        passPath + "nullableObjectReceiver.mt");
        addTestFromFile("Nullable Interface Unchecked",
                        errorPath + "nullableInterfaceUnchecked_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Nullable Super Unchecked",
                        errorPath + "nullableSuperUnchecked_error.mt",
                        TestType::ERROR_EXPECTED);

        // === SAFE NAVIGATION OPERATOR (?.) — MYT-374 ===
        addOutputVerificationTest("Safe Nav Field Access",
                        passPath + "safeNavFieldAccess.mt");
        addOutputVerificationTest("Safe Nav Method With Args",
                        passPath + "safeNavMethodWithArgs.mt");
        addOutputVerificationTest("Safe Nav Generic Receiver",
                        passPath + "safeNavGenericReceiver.mt");
        addOutputVerificationTest("Safe Nav Polymorphic Dispatch",
                        passPath + "safeNavPolymorphicDispatch.mt");
        addOutputVerificationTest("Safe Nav Inherited / Super Delegation",
                        passPath + "safeNavInheritedSuper.mt");
        // MYT-374 review finding 1: ?. must short-circuit on array element access.
        addOutputVerificationTest("Safe Nav Array Element Field",
                        passPath + "safeNavArrayElementField.mt");
        addOutputVerificationTest("Safe Nav In Return Position",
                        passPath + "safeNavReturn.mt");
        // MYT-374 review finding 2: safe-navigation assignment target.
        addOutputVerificationTest("Safe Nav Assignment",
                        passPath + "safeNavAssign.mt");
        addOutputVerificationTest("Safe Nav Index-Target Assignment",
                        passPath + "safeNavIndexAssign.mt");
        addTestFromFile("Safe Nav Compound Assignment Rejected",
                        errorPath + "safeNavCompoundAssign_error.mt",
                        TestType::ERROR_EXPECTED,
                        "compound-assignment");
        // Safe-nav result is nullable: feeding it to a non-null parameter, or
        // continuing the chain with a plain '.', must be rejected.
        addTestFromFile("Safe Nav Result To Non-Null Param",
                        errorPath + "safeNavResultToNonNullParam_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Safe Nav Unsafe Continuation",
                        errorPath + "safeNavUnsafeContinuation_error.mt",
                        TestType::ERROR_EXPECTED,
                        "nullable receiver");

        // === MYT-608: declared `?` on fields and method results; field-path narrowing ===
        addOutputVerificationTest("MYT-608 Field Path Narrowing",
                        passPath + "myt608FieldPathNarrowing.mt");
        addOutputVerificationTest("MYT-608 Nullable Reads Via Local Copy Or Safe Navigation",
                        passPath + "myt608NullableReadsCopyOrSafe.mt");
        addTestFromFile("MYT-608 Nullable Field Dereference Rejected",
                        errorPath + "myt608NullableFieldDeref.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'value' on nullable receiver");
        addTestFromFile("MYT-608 Nullable Bare Field Method Call Rejected",
                        errorPath + "myt608NullableBareFieldMethodCall.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot call method 'get' on nullable receiver");
        addTestFromFile("MYT-608 Nullable Return Of A Later Method Rejected",
                        errorPath + "myt608NullableMethodReturnDeclaredLater.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'value' on nullable receiver");
        addTestFromFile("MYT-608 Field Narrowing Ends At A Store",
                        errorPath + "myt608FieldNarrowingInvalidatedByStore.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'value' on nullable receiver");
        addTestFromFile("MYT-608 Field Narrowing Ends At A Loop Store",
                        errorPath + "myt608FieldNarrowingInvalidatedInLoop.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'value' on nullable receiver");
        addTestFromFile("MYT-608 Field Narrowing Does Not Reach A Lambda",
                        errorPath + "myt608LambdaNoOuterFieldNarrowing.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'value' on nullable receiver");
        addTestFromFile("MYT-608 Local Narrowing Ends At A Store",
                        errorPath + "myt608LocalNarrowingInvalidatedByStore.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'value' on nullable receiver");

        // === MYT-611: an outer null check reaches a lambda only for a variable that cannot change before it runs ===
        addOutputVerificationTest("MYT-611 Lambda Keeps Narrowing Of A Stable Capture",
                        passPath + "myt611LambdaNarrowStableCapture.mt");
        addOutputVerificationTest("MYT-611 Lambda's Own Null Check Holds",
                        passPath + "myt611LambdaNarrowOwnCheck.mt");
        addTestFromFile("MYT-611 Lambda Narrowing: Assigned After The Lambda",
                        errorPath + "myt611LambdaNarrowAssignedAfter.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'value' on nullable receiver");
        // MYT-612: a variable declared in the loop is captured per iteration,
        // so the null check holds inside the lambda (an error in MYT-611).
        addOutputVerificationTest("MYT-611 Lambda Narrowing: Declared In An Enclosing Loop",
                        passPath + "myt611LambdaNarrowDeclaredInLoop.mt");
        addTestFromFile("MYT-611 Lambda Narrowing: Reassigned In An Enclosing Loop",
                        errorPath + "myt611LambdaNarrowReassignedInLoop.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'value' on nullable receiver");
        addTestFromFile("MYT-611 Lambda Narrowing: Assigned In Another Lambda",
                        errorPath + "myt611LambdaNarrowAssignedInOtherLambda.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'value' on nullable receiver");
        addTestFromFile("MYT-611 Lambda Narrowing: Global Assigned In A Function",
                        errorPath + "myt611LambdaNarrowGlobalAssignedInFunction.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'value' on nullable receiver");
        // MYT-611 tripwire, fixed by MYT-612: outer code after calling a
        // lambda that assigns the narrowed variable is a compile error now.
        addTestFromFile("MYT-611 Tripwire: Outer Code Narrowing Survives A Lambda Call",
                        errorPath + "myt611LambdaChangingClosureOuterCode.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'value' on nullable receiver");

        // === MYT-612: the `?` of loop variables is kept; ++ checks its receiver ===
        addTestFromFile("MYT-612 Nullable For-Each Variable Needs A Null Check",
                        errorPath + "myt612ForEachNullableElement.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'value' on nullable receiver");
        addTestFromFile("MYT-612 Lambda Over A Nullable For-Each Variable",
                        errorPath + "myt612ForEachNullableLambda.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'value' on nullable receiver");
        addTestFromFile("MYT-612 Nullable For-Init Variable Needs A Null Check",
                        errorPath + "myt612ForInitNullable.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'value' on nullable receiver");
        addTestFromFile("MYT-612 Field Increment On A Nullable Receiver",
                        errorPath + "myt612NullableFieldIncrement.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign field 'value' on nullable receiver");
        addOutputVerificationTest("MYT-612 Nullable Loop Variables Narrow After A Check",
                        passPath + "myt612ForEachNullableChecked.mt");

        // === MYT-612: a variable a nested callable assigns never narrows (Kotlin's rule) ===
        addTestFromFile("MYT-612 Global Assigned By A Function Does Not Narrow",
                        errorPath + "myt612NamedFunctionAssignsGlobal.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'value' on nullable receiver");
        addTestFromFile("MYT-612 Global Does Not Narrow Across A Call In A Function",
                        errorPath + "myt612GlobalNarrowAcrossCall.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'value' on nullable receiver");
        addTestFromFile("MYT-612 Local Assigned By A Lambda Does Not Narrow",
                        errorPath + "myt612LambdaAssignsLocalNoNarrowing.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'value' on nullable receiver");
        addOutputVerificationTest("MYT-612 Copy To A Local Narrows",
                        passPath + "myt612NarrowingCopyToLocal.mt");

        // === MYT-616: a null operand of a primitive-box intrinsic is a located NullPointerException ===
        addOutputVerificationTest("MYT-616 Null Operand Of A Box Intrinsic Is A NullPointerException",
                        passPath + "myt616NullIntrinsicOperand.mt");
        addTestFromFile("MYT-616 getValue() On A Null Int Names The Call",
                        errorPath + "myt616NullIntGetValueUncaught.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot call method 'getValue' on null object");

        // === MYT-624: a nullable value cannot go into a slot declared without `?` ===
        const std::string nullableToNonNullable = "Cannot assign nullable value to non-nullable type 'Int'";
        addTestFromFile("MYT-624 Nullable Variable To A Non-Nullable Declaration",
                        errorPath + "myt624NullableVariableToNonNullable.mt",
                        TestType::ERROR_EXPECTED, nullableToNonNullable);
        addTestFromFile("MYT-624 Nullable Function Result To A Non-Nullable Declaration",
                        errorPath + "myt624NullableCallToNonNullable.mt",
                        TestType::ERROR_EXPECTED, nullableToNonNullable);
        addTestFromFile("MYT-624 Nullable Method Result To A Non-Nullable Declaration",
                        errorPath + "myt624NullableMethodResultToNonNullable.mt",
                        TestType::ERROR_EXPECTED, nullableToNonNullable);
        addTestFromFile("MYT-624 Nullable Field To A Non-Nullable Declaration",
                        errorPath + "myt624NullableFieldToNonNullable.mt",
                        TestType::ERROR_EXPECTED, nullableToNonNullable);
        addTestFromFile("MYT-624 Nullable Value Reassigned To A Non-Nullable Variable",
                        errorPath + "myt624NullableReassignment.mt",
                        TestType::ERROR_EXPECTED, nullableToNonNullable);
        addTestFromFile("MYT-624 Nullable Value Stored Into A Non-Nullable Field",
                        errorPath + "myt624NullableFieldStore.mt",
                        TestType::ERROR_EXPECTED, nullableToNonNullable);
        addTestFromFile("MYT-624 Nullable Box To A Primitive",
                        errorPath + "myt624NullableToPrimitive.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign nullable value to non-nullable type 'int'. Add a null check first.");
        addOutputVerificationTest("MYT-624 Narrowed, Nullable-Target And Type-Parameter Assignments Compile",
                        passPath + "myt624NullableAssignmentsAllowed.mt");

        // === MYT-615: nulls through interface receivers ===
        addTestFromFile("MYT-615 Nullable Argument To A Non-Nullable Interface Parameter",
                        errorPath + "myt615NullableArgToInterfaceParameter.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot pass nullable value to non-nullable parameter 1 of 'check'");
        addOutputVerificationTest("MYT-615 Nullable Interface Parameters And Null Receivers",
                        passPath + "myt615NullThroughInterface.mt");

        // === A cast keeps null and drops the `?` ===
        addOutputVerificationTest("Cast Null, Then A Field",
                        passPath + "castNullThenField.mt");
        addMtcRoundTripTest("Cast Null, Then A Field (.mtc)",
                        passPath + "castNullThenField.mt");

        // === Every null dereference is a NullPointerException a catch takes ===
        addOutputVerificationTest("Null Dereferences Are Caught",
                        passPath + "nullDereferenceCaught.mt");
        addMtcRoundTripTest("Null Dereferences Are Caught (.mtc)",
                        passPath + "nullDereferenceCaught.mt");
        addOutputVerificationTest("Null Dereferences In Compiled Functions",
                        passPath + "nullDereferenceHotFunctions.mt");
        addTestFromFile("Value Of An Assignment Of Null",
                        errorPath + "assignmentValueNull.mt",
                        TestType::ERROR_EXPECTED, "Cannot assign nullable value to non-nullable type 'Note'");
        addOutputVerificationTest("Awaiting Null Is Caught",
                        passPath + "nullAwaitCaught.mt");
        addTestFromFile("Uncaught Null Element Field Has A Location",
                        errorPath + "nullElementField.mt",
                        TestType::ERROR_EXPECTED, "nullElementField.mt:4:12: Runtime error: Element 0 of the 'P[]' was never set");
        addTestFromFile("Uncaught Null Array Length Has A Location",
                        errorPath + "nullArrayLength.mt",
                        TestType::ERROR_EXPECTED, "nullArrayLength.mt:4:11: Runtime error: Cannot get the length of a null array");
        addTestFromFile("Uncaught Null Array Element Has A Location",
                        errorPath + "nullArrayElement.mt",
                        TestType::ERROR_EXPECTED, "nullArrayElement.mt:4:10: Runtime error: Cannot access an element of a null array");

        // === A null box in `==` and `!=` equals only null ===
        addOutputVerificationTest("Null Boxes In == And !=", passPath + "nullBoxEquality.mt");
        addMtcRoundTripTest("Null Boxes In == And != (.mtc)", passPath + "nullBoxEquality.mt");
        addOutputVerificationTest("Null Boxes In == And != In Compiled Code",
                        passPath + "nullBoxEqualityHotLoops.mt");
        addOutputVerificationTest("Safe Navigation In Compiled Code",
                        passPath + "safeNavigationHotLoops.mt");

        // === The other operators need an operand that is not null ===
        addOutputVerificationTest("Operators On Boxes That Were Checked",
                        passPath + "nullableOperandChecked.mt");
        for (const auto& [fixture, op] : std::vector<std::pair<std::string, std::string>>{
                 {"nullableOperandLess", "<"}, {"nullableOperandRight", ">="}, {"nullableOperandAdd", "+"},
                 {"nullableOperandCompound", "+"}, {"nullableOperandConcat", "+"}, {"nullableOperandTextPlusInt", "+"},
                 {"nullableOperandTextCompound", "+"}, {"nullableOperandFieldCompound", "+"},
                 {"nullableOperandObject", "+"}, {"nullableOperandIntPlusObject", "+"}})
        {
            addTestFromFile("Operator On A Nullable Value: " + fixture, errorPath + fixture + ".mt",
                            TestType::ERROR_EXPECTED, "Cannot apply '" + op + "' to a nullable operand. Add a null check");
        }
        addTestFromFile("Operator On The Literal null", errorPath + "nullableOperandNull.mt",
                        TestType::ERROR_EXPECTED, "cannot apply '+' to Point and null");

        // === MYT-749: what is known about null follows the ways through the code ===
        for (const std::string fixture : {"narrowAfterAssignInIf", "narrowBothBranches", "narrowElseReturns",
                                          "narrowLoopExit", "narrowBreak", "narrowSwitch", "narrowMatch",
                                          "narrowTryCatchFinally", "narrowFieldPath", "narrowAssignInCondition",
                                          "narrowShadowed", "narrowHotLoop", "nullToTypeParameterConstructor"})
        {
            addOutputVerificationTest("Null Flow: " + fixture, passPath + fixture + ".mt");
        }
        addMtcRoundTripTest("Null Flow: narrowTryCatchFinally (.mtc)", passPath + "narrowTryCatchFinally.mt");
        for (const std::string fixture : {"guardInNestedIf", "guardInElse", "guardInTry", "guardInCase",
                                          "guardInMatchArm", "guardInForEach", "narrowLostInLoop",
                                          "narrowLostInOneBranch", "narrowLostAfterCatch", "narrowLostBySafeStore",
                                          "narrowMapGetMiss"})
        {
            addTestFromFile("Null Flow Error: " + fixture, errorPath + fixture + ".mt",
                            TestType::ERROR_EXPECTED, "Cannot access field 'v' on nullable receiver");
        }
        addTestFromFile("Null Flow Error: nullToBoundConstructor", errorPath + "nullToBoundConstructor.mt",
                        TestType::ERROR_EXPECTED, "Cannot pass nullable value to non-nullable constructor parameter 1");
        setupEvaluationOrderTests();
    }

    // MYT-749: every part of an expression and every label is checked with what
    // is known where it runs.
    void NullSafetyTestSuite::setupEvaluationOrderTests()
    {
        for (const std::string fixture : {"orderOfParts", "orderOfLabels", "overloadByNullState",
                                          "safeCallProvesReceiver", "storedValueIsNotNull", "forUpdateAfterGuard",
                                          "staticFieldFacts", "nestedCallsUnderChecks", "fieldClearedByCall"})
        {
            addOutputVerificationTest("Null Flow: " + fixture, passPath + fixture + ".mt");
            addMtcRoundTripTest("Null Flow: " + fixture + " (.mtc)", passPath + fixture + ".mt");
        }
        const std::string argument = "Cannot pass nullable value to non-nullable parameter ";
        const std::string field = "Cannot access field 'v' on nullable receiver";
        for (const auto& [fixture, message] : std::vector<std::pair<std::string, std::string>>{
                 {"orderFunction", argument + "2 of 'need'"},
                 {"orderMethod", argument + "2 of 'need'"},
                 {"orderInterface", argument + "2 of 'need'"},
                 {"orderReceiver", argument + "1 of 'need'"},
                 {"orderConditional", argument + "2 of 'need'"},
                 {"orderIndex", argument + "1 of 'first'"},
                 {"orderConstructor", "Cannot pass nullable value to non-nullable constructor parameter 2"},
                 {"orderLiteral", "Cannot store a value that may be null in an element of 'Node[]'"},
                 {"orderCompound", field},
                 {"switchLaterLabel", field},
                 {"switchLabelToDefault", field},
                 {"matchLabelToLaterArm", field},
                 {"matchLabelSetsSubject", field},
                 {"safeCallSetsReceiver", field},
                 {"typeParameterMayBeNull", "Cannot call method 'toString' on nullable receiver"},
                 {"forUpdateContinue", "Cannot access field 'next' on nullable receiver"},
                 {"forUpdateAssigned", "Cannot access field 'next' on nullable receiver"},
                 {"staticFieldLost", field},
                 {"staticFieldLostInSubclass", field},
                 {"staticFieldUnchecked", field},
                 {"staticFieldOfSubclassUnchecked", field},
             })
        {
            addTestFromFile("Null Flow Error: " + fixture, errorPath + fixture + ".mt", TestType::ERROR_EXPECTED,
                            message);
        }
    }
}
