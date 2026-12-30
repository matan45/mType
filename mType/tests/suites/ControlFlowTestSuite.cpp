#include "ControlFlowTestSuite.hpp"
#include <string>
#include <utility>
#include <vector>

namespace tests::testSuite
{
    using namespace testFramework;

    // A condition is a bool or a Bool. Every other type used to compile, and to be true.
    void ControlFlowTestSuite::registerConditionTests()
    {
        addOutputVerificationTest("Conditions Of Type Bool And bool", passPath + "boolConditions.mt");
        addMtcRoundTripTest("Conditions Of Type Bool And bool (.mtc)", passPath + "boolConditions.mt");
        const std::pair<const char*, const char*> refused[] = {
            {"conditionObject", "conditionObject.mt:9:7: The condition of 'if' must be a bool, not Node. "
                                "Use '!= null' to ask whether it is null."},
            {"conditionPromise", "The condition of 'if' must be a bool, not Promise<Bool>. "
                                 "Use 'await' to get its value."},
            {"conditionInt", "The condition of 'while' must be a bool, not int."},
            {"conditionString", "The condition of '?:' must be a bool, not string."},
            {"conditionDoWhile", "The condition of 'do ... while' must be a bool, not Page."},
            {"conditionFor", "The condition of 'for' must be a bool, not int."},
            {"conditionTypeParameter", "The condition of 'if' must be a bool, not T."},
            {"conditionNullableBool", "The condition of 'if' may be null. Add a null check, or compare it with 'true'."},
            {"notPromise", "The operand of '!' must be a bool, not Promise<Bool>. Use 'await' to get its value."},
            {"andOperandObject", "An operand of '&&' must be a bool, not Door."},
            {"andOperandNullableBool", "Cannot apply '&&' to a nullable operand. Add a null check"},
            {"orOperandNullableBool", "Cannot apply '||' to a nullable operand. Add a null check"},
            {"notNullableBool", "Cannot apply '!' to a nullable operand. Add a null check"},
            {"conditionNull", "The condition of 'if' must be a bool, not null."},
            {"conditionWhileNull", "The condition of 'while' must be a bool, not null."},
            {"conditionTernaryNull", "The condition of '?:' must be a bool, not null."},
            {"notNull", "The operand of '!' must be a bool, not null."},
            {"andOperandNull", "cannot apply '&&' to Bool and null"},
            {"andOperandNullLeft", "cannot apply '&&' to null and Bool"},
            {"orOperandNull", "cannot apply '||' to Bool and null"},
        };
        for (const auto& [fixture, message] : refused)
        {
            addTestFromFile(std::string("Condition That Is No bool: ") + fixture,
                            errorPath + fixture + ".mt", TestType::ERROR_EXPECTED, message);
        }
    }

    void ControlFlowTestSuite::setupTests()
    {
        // Function-related tests
        addOutputVerificationTest("Type Script Style Functions",
                        passPath + "typeScriptStyleFunctions.mt");
        addOutputVerificationTest("switchBreakAfterReturnVoid",
                        passPath + "switchBreakAfterReturnVoid.mt");
        addOutputVerificationTest("Complex Functions with New Syntax",
                        passPath + "complexFunctionsNewSyntax.mt");
        addOutputVerificationTest("Void Functions",
                        passPath + "voidFunctions.mt");
        // MYT-112: bare `return;` accepted in constructors and remains
        // accepted in void functions/methods.
        addOutputVerificationTest("Void Early Return (regression guard)",
                        passPath + "voidEarlyReturn_pass.mt");
        addOutputVerificationTest("Void Return In Constructor",
                        passPath + "voidReturnInCtor_pass.mt");
        addOutputVerificationTest("Mixed Parameter Types",
                        passPath + "mixedParameterTypes.mt");
        addOutputVerificationTest("Nested Function Calls",
                        passPath + "nestedFunctionCalls.mt");
        addOutputVerificationTest("Recursion with New Syntax",
                        passPath + "recursionNewSyntax.mt");

        // Control flow tests
        addOutputVerificationTest("Break Statement",
                        passPath + "breakStatement.mt");
        addOutputVerificationTest("Continue Statement",
                        passPath + "continueStatement.mt");
        addOutputVerificationTest("Nested Loops with Break Continue",
                        passPath + "nestedLoopsWithBreakContinue.mt");
        // MYT-630 (item 3): output-checked; its .expected (a 5-space margin
        // and a lost "Test 1: ") never matched, unseen while unchecked.
        addOutputVerificationTest("Nested Loop Break Continue Limits",
                        passPath + "nestedLoopBreakContinueLimits.mt");

        // MYT-382: break binds to the innermost loop, not an enclosing switch.
        addOutputVerificationTest("Break in Loop Inside Switch",
                        passPath + "breakInLoopInsideSwitch.mt");
        addOutputVerificationTest("Break in While/Foreach Inside Switch",
                        passPath + "breakInWhileForeachInsideSwitch.mt");
        addOutputVerificationTest("Break in Do-While Inside Switch",
                        passPath + "breakInDoWhileInsideSwitch.mt");
        addOutputVerificationTest("Break in Loop in Try-Finally Inside Switch",
                        passPath + "breakInLoopInTryFinallyInsideSwitch.mt");
        // continue inside a try must still run the finally on every
        // iteration (break-in-try and continue-in-catch are covered above;
        // continue-in-try was the missing combination).
        addOutputVerificationTest("Continue in Try with Finally",
                        passPath + "continueInTryWithFinally.mt");

        // MYT-383: continue in a do-while jumps to the condition.
        addOutputVerificationTest("Continue in Do-While",
                        passPath + "continueInDoWhile.mt");
        addOutputVerificationTest("Continue in Do-While with Scoped Objects",
                        passPath + "continueInDoWhileScopedObjects.mt");

        // Final variables tests
        addOutputVerificationTest("Final Variables",
                        passPath + "finalVariables.mt");
        addOutputVerificationTest("Final in Loops",
                        passPath + "finalInLoops.mt");
        addOutputVerificationTest("Final in Functions",
                        passPath + "finalInFunctions.mt");

        // Switch-case tests
        addOutputVerificationTest("Switch Case with Default",
                        passPath + "switchCaseDefault.mt");
        addOutputVerificationTest("Switch Extreme Cases",
                        passPath + "switchExtremeCases.mt");
        addOutputVerificationTest("Switch with Break Statements",
                        passPath + "switchWithBreak.mt");
        addOutputVerificationTest("Switch Nested in Loops",
                        passPath + "switchNestedInLoops.mt");
        addOutputVerificationTest("Switch with Complex Expressions",
                        passPath + "switchComplexExpressions.mt");
        addOutputVerificationTest("Switch Edge Case Values",
                        passPath + "switchEdgeCaseValues.mt");

        // Match statement (pattern matching) tests
        addOutputVerificationTest("Match Value Pattern",
                        passPath + "matchValuePattern_pass.mt");
        addOutputVerificationTest("Match Type Pattern",
                        passPath + "matchTypePattern_pass.mt");
        addOutputVerificationTest("Match Null Pattern",
                        passPath + "matchNullPattern_pass.mt");
        addOutputVerificationTest("Match Default Case",
                        passPath + "matchDefaultCase_pass.mt");
        addOutputVerificationTest("Match Block Body",
                        passPath + "matchBlockBody_pass.mt");
        addOutputVerificationTest("Match Nested",
                        passPath + "matchNested_pass.mt");
        addOutputVerificationTest("Match Type Inheritance",
                        passPath + "matchTypeInheritance_pass.mt");

        // Ternary operator tests
        addOutputVerificationTest("Ternary Operator Basic",
                        passPath + "ternaryOperatorBasic.mt");
        addOutputVerificationTest("Ternary Operator Nested",
                        passPath + "ternaryOperatorNested.mt");
        addOutputVerificationTest("Ternary Operator Nesting Limits",
                        passPath + "ternaryOperatorNestingLimits.mt");

        // MYT-374: safe-navigation operator (?.) tests
        addOutputVerificationTest("Safe Navigation Field Access",
                        passPath + "safeNavField_pass.mt");
        addOutputVerificationTest("Safe Navigation Method Call",
                        passPath + "safeNavMethod_pass.mt");
        addOutputVerificationTest("Safe Navigation Null Short Circuit",
                        passPath + "safeNavNullShortCircuit_pass.mt");
        addOutputVerificationTest("Safe Navigation Chain Short Circuit",
                        passPath + "safeNavChain_pass.mt");
        addOutputVerificationTest("Safe Navigation On Non-Nullable",
                        passPath + "safeNavOnNonNullable_pass.mt");

        // Boolean expression tests
        addOutputVerificationTest("Complex Boolean Expressions",
                        passPath + "complexBooleanExpressions.mt");

        // Compound assignment tests
        addOutputVerificationTest("Compound Assignment Operators",
                        passPath + "compoundAssignmentOperators.mt");

        // Spaced operator tests
        addOutputVerificationTest("Spaced Operators",
                        passPath + "spacedOperators.mt");

        // Arithmetic edge case tests
        addOutputVerificationTest("Modulo with Negative Operands",
                        passPath + "moduloNegativeOperands.mt");

        // Recursion edge case tests
        addOutputVerificationTest("Mutual Recursion",
                        passPath + "mutualRecursion.mt");

        // === NEW EDGE CASE TESTS ===
        // Advanced control flow scenarios

        addOutputVerificationTest("Nested Lambda Return",
                        passPath + "nestedLambdaReturn.mt");
        addOutputVerificationTest("Finally Overrides Return",
                        passPath + "finallyOverridesReturn.mt");

        // ====================================
        // ADDITIONAL TESTS - Files that exist but weren't registered
        // ====================================

        // === ASYNC TESTS (6 tests) ===
        addOutputVerificationTest("Async Basic Await",
                        passPath + "asyncBasicAwait_pass.mt");
        addOutputVerificationTest("Async In Loop",
                        passPath + "asyncInLoop_pass.mt");
        addOutputVerificationTest("Async Nested Await",
                        passPath + "asyncNestedAwait_pass.mt");
        addOutputVerificationTest("Async Parallel",
                        passPath + "asyncParallel_pass.mt");
        addOutputVerificationTest("Async Promise Chain",
                        passPath + "asyncPromiseChain_pass.mt");
        addOutputVerificationTest("Async Exception Handling",
                        passPath + "asyncExceptionHandling_pass.mt");

        // === CONDITIONAL TESTS (7 tests) ===
        addOutputVerificationTest("Conditional Dangling Else",
                        passPath + "conditionalDanglingElse_pass.mt");
        addOutputVerificationTest("Conditional Deep Else If",
                        passPath + "conditionalDeepElseIf_pass.mt");
        addOutputVerificationTest("Conditional Empty Blocks",
                        passPath + "conditionalEmptyBlocks_pass.mt");
        addOutputVerificationTest("Conditional In Switch",
                        passPath + "conditionalInSwitch_pass.mt");
        addOutputVerificationTest("Conditional Nested Complex",
                        passPath + "conditionalNestedComplex_pass.mt");
        addOutputVerificationTest("Conditional No Else",
                        passPath + "conditionalNoElse_pass.mt");
        addOutputVerificationTest("Conditional Redundant Checks",
                        passPath + "conditionalRedundantChecks_pass.mt");
        addOutputVerificationTest("Conditional Short Circuit Division",
                        passPath + "conditionalShortCircuitDiv_pass.mt");
        // MYT-271: braceless `if (!fn()) <stmt>;` with native-calling callee.
        addOutputVerificationTest("Braceless If Native Underflow",
                        passPath + "bracelessIfNativeUnderflow_pass.mt");
        // MYT-271 extended: braceless if-then/else, while, do-while, for bodies.
        addOutputVerificationTest("Braceless Control Flow Bodies",
                        passPath + "bracelessControlFlowBodies_pass.mt");

        // === EDGE TESTS (5 tests) ===
        addOutputVerificationTest("Edge Empty Function",
                        passPath + "edgeEmptyFunction_pass.mt");
        addOutputVerificationTest("Edge Max Nesting Depth",
                        passPath + "edgeMaxNestingDepth_pass.mt");
        addOutputVerificationTest("Edge Mixed Indentation",
                        passPath + "edgeMixedIndentation_pass.mt");
        addOutputVerificationTest("Edge Single Statement Blocks",
                        passPath + "edgeSingleStatementBlocks_pass.mt");
        addOutputVerificationTest("Edge Stack Depth Limit",
                        passPath + "edgeStackDepthLimit_pass.mt");

        // === EXCEPTION TESTS (15 tests) ===
        addOutputVerificationTest("Exception Break In Try",
                        passPath + "exceptionBreakInTry_pass.mt");
        addOutputVerificationTest("Exception Catch No Var",
                        passPath + "exceptionCatchNoVar_pass.mt");
        addOutputVerificationTest("Exception Continue In Catch",
                        passPath + "exceptionContinueInCatch_pass.mt");
        addOutputVerificationTest("Exception In Loop",
                        passPath + "exceptionInLoop_pass.mt");
        addOutputVerificationTest("Exception Nested Finally",
                        passPath + "exceptionNestedFinally_pass.mt");
        addOutputVerificationTest("Exception Nested Try Catch",
                        passPath + "exceptionNestedTryCatch_pass.mt");
        addOutputVerificationTest("Exception Propagation",
                        passPath + "exceptionPropagation_pass.mt");
        addOutputVerificationTest("Exception Resource Cleanup",
                        passPath + "exceptionResourceCleanup_pass.mt");
        addOutputVerificationTest("Exception Rethrow",
                        passPath + "exceptionRethrow_pass.mt");
        addOutputVerificationTest("Exception Return In Finally",
                        passPath + "exceptionReturnInFinally_pass.mt");
        addOutputVerificationTest("Exception Try Catch Multiple",
                        passPath + "exceptionTryCatchMultiple_pass.mt");
        addOutputVerificationTest("Exception Try Finally",
                        passPath + "exceptionTryFinally_pass.mt");

        // === LOOP TESTS (9 tests) ===
        addOutputVerificationTest("Loop Counter Overflow",
                        passPath + "loopCounterOverflow_pass.mt");
        addOutputVerificationTest("Loop For Each",
                        passPath + "loopForEach_pass.mt");
        addOutputVerificationTest("Loop Labeled Break",
                        passPath + "loopLabeledBreak_pass.mt");
        addOutputVerificationTest("Loop Labeled Continue",
                        passPath + "loopLabeledContinue_pass.mt");
        addOutputVerificationTest("Loop Multiple Exit Conditions",
                        passPath + "loopMultipleExitConditions_pass.mt");
        addOutputVerificationTest("Loop Nested Complex",
                        passPath + "loopNestedComplex_pass.mt");
        addOutputVerificationTest("Loop Reverse Iteration",
                        passPath + "loopReverseIteration_pass.mt");
        addOutputVerificationTest("Loop Side Effect Condition",
                        passPath + "loopSideEffectCondition_pass.mt");
        addOutputVerificationTest("Loop Zero Iterations",
                        passPath + "loopZeroIterations_pass.mt");

        // === MODERN TESTS (5 tests) ===
        addOutputVerificationTest("Modern Early Return",
                        passPath + "modernEarlyReturn_pass.mt");
        addOutputVerificationTest("Modern Guard Clauses",
                        passPath + "modernGuardClauses_pass.mt");
        addOutputVerificationTest("Modern Null Coalescing",
                        passPath + "modernNullCoalescing_pass.mt");
        addOutputVerificationTest("Modern Null Safe Navigation",
                        passPath + "modernNullSafeNavigation_pass.mt");
        addOutputVerificationTest("Modern Ternary Chains",
                        passPath + "modernTernaryChains_pass.mt");

        // === RECURSION TESTS (10 tests) ===
        addOutputVerificationTest("Recursion Indirect Through",
                        passPath + "recursionIndirectThrough_pass.mt");
        addOutputVerificationTest("Recursion Lambda Self",
                        passPath + "recursionLambdaSelf_pass.mt");
        addOutputVerificationTest("Recursion Memoization",
                        passPath + "recursionMemoization_pass.mt");
        addOutputVerificationTest("Recursion Multiple Base Cases",
                        passPath + "recursionMultipleBaseCases_pass.mt");
        addOutputVerificationTest("Recursion Tail Optimization",
                        passPath + "recursionTailOptimization_pass.mt");
        addOutputVerificationTest("Recursion Self Direct Call",
                        passPath + "recursionSelfDirectCall_pass.mt");

        // === RETURN TESTS (5 tests) ===
        addOutputVerificationTest("Return Chained Calls",
                        passPath + "returnChainedCalls_pass.mt");
        addOutputVerificationTest("Return Complex Expression",
                        passPath + "returnComplexExpression_pass.mt");
        addOutputVerificationTest("Return Conditional",
                        passPath + "returnConditional_pass.mt");
        addOutputVerificationTest("Return In Nested Blocks",
                        passPath + "returnInNestedBlocks_pass.mt");
        addOutputVerificationTest("Return Multiple Paths",
                        passPath + "returnMultiplePaths_pass.mt");

        // === SWITCH TESTS (7 tests) ===
        addOutputVerificationTest("Switch Fall Through",
                        passPath + "switchFallThrough_pass.mt");
        addOutputVerificationTest("Switch In Loop",
                        passPath + "switchInLoop_pass.mt");
        addOutputVerificationTest("Switch Many Cases",
                        passPath + "switchManyCases_pass.mt");
        addOutputVerificationTest("Switch No Default",
                        passPath + "switchNoDefault_pass.mt");
        addOutputVerificationTest("Switch Only Default",
                        passPath + "switchOnlyDefault_pass.mt");
        addOutputVerificationTest("Switch String Values",
                        passPath + "switchStringValues_pass.mt");

        // ====================================
        // NEW EDGE CASE TESTS (70 tests)
        // COMMENTED OUT - Test files were not created
        // ====================================

        /*
        // === LOOP EDGE CASES (10 tests) ===
        addOutputVerificationTest("Loop Infinite While",
                        passPath + "loopInfiniteWhile_pass.mt");
        addOutputVerificationTest("Loop Zero Iterations",
                        passPath + "loopZeroIterations_pass.mt");
        addOutputVerificationTest("Loop Labeled Break",
                        passPath + "loopLabeledBreak_pass.mt");
        addOutputVerificationTest("Loop Labeled Continue",
                        passPath + "loopLabeledContinue_pass.mt");
        addOutputVerificationTest("Loop Nested Labeled",
                        passPath + "loopNestedLabeled_pass.mt");
        addOutputVerificationTest("Loop Break in Finally",
                        passPath + "loopBreakInFinally_pass.mt");
        addOutputVerificationTest("Loop Continue Lambda",
                        passPath + "loopContinueLambda_pass.mt");
        addOutputVerificationTest("Loop Iterator Concurrent Modification",
                        passPath + "loopIteratorConcurrentMod_pass.mt");
        addOutputVerificationTest("Loop Empty Body",
                        passPath + "loopEmptyBody_pass.mt");
        addOutputVerificationTest("Loop Max Iterations Stress",
                        passPath + "loopMaxIterationsStress_pass.mt");

        // === CONDITIONAL EDGE CASES (8 tests) ===
        addOutputVerificationTest("Conditional Deep Else If",
                        passPath + "conditionalDeepElseIf_pass.mt");
        addOutputVerificationTest("Conditional Empty Blocks",
                        passPath + "conditionalEmptyBlocks_pass.mt");
        addOutputVerificationTest("Conditional Short Circuit And",
                        passPath + "conditionalShortCircuitAnd_pass.mt");
        addOutputVerificationTest("Conditional Short Circuit Or",
                        passPath + "conditionalShortCircuitOr_pass.mt");
        addOutputVerificationTest("Conditional Nested Max Depth",
                        passPath + "conditionalNestedMaxDepth_pass.mt");
        addOutputVerificationTest("Conditional All Branches Return",
                        passPath + "conditionalAllBranchesReturn_pass.mt");
        addOutputVerificationTest("Conditional Boolean Expression Complex",
                        passPath + "conditionalBoolExprComplex_pass.mt");
        addOutputVerificationTest("Conditional Side Effects",
                        passPath + "conditionalSideEffects_pass.mt");

        // === SWITCH EDGE CASES (8 tests) ===
        addOutputVerificationTest("Switch String Values",
                        passPath + "switchStringValues_pass.mt");
        addOutputVerificationTest("Switch Many Cases",
                        passPath + "switchManyCases_pass.mt");
        addOutputVerificationTest("Switch Fall Through Multiple",
                        passPath + "switchFallThroughMultiple_pass.mt");
        addOutputVerificationTest("Switch Nested Deep",
                        passPath + "switchNestedDeep_pass.mt");
        addOutputVerificationTest("Switch No Default",
                        passPath + "switchNoDefault_pass.mt");
        addOutputVerificationTest("Switch Empty Case",
                        passPath + "switchEmptyCase_pass.mt");
        addOutputVerificationTest("Switch Return Each Case",
                        passPath + "switchReturnEachCase_pass.mt");
        addOutputVerificationTest("Switch Expression Result",
                        passPath + "switchExpressionResult_pass.mt");

        // === RETURN STATEMENT EDGE CASES (6 tests) ===
        addOutputVerificationTest("Return Multiple Paths",
                        passPath + "returnMultiplePaths_pass.mt");
        addOutputVerificationTest("Return Deeply Nested",
                        passPath + "returnDeeplyNested_pass.mt");
        addOutputVerificationTest("Return In Finally",
                        passPath + "returnInFinally_pass.mt");
        addOutputVerificationTest("Return In Loop",
                        passPath + "returnInLoop_pass.mt");
        addOutputVerificationTest("Return Ternary Expression",
                        passPath + "returnTernaryExpr_pass.mt");
        addOutputVerificationTest("Return Lambda Implicit",
                        passPath + "returnLambdaImplicit_pass.mt");

        // === RECURSION EDGE CASES (6 tests) ===
        addOutputVerificationTest("Recursion Tail Optimizable",
                        passPath + "recursionTailOptimizable_pass.mt");
        addOutputVerificationTest("Recursion Deep Stack",
                        passPath + "recursionDeepStack_pass.mt");
        addOutputVerificationTest("Recursion Mutual Three Functions",
                        passPath + "recursionMutualThree_pass.mt");
        addOutputVerificationTest("Recursion Indirect",
                        passPath + "recursionIndirect_pass.mt");
        addOutputVerificationTest("Recursion With Memoization",
                        passPath + "recursionWithMemoization_pass.mt");
        addOutputVerificationTest("Recursion Lambda Recursive",
                        passPath + "recursionLambdaRecursive_pass.mt");

        // === ASYNC & CONCURRENCY (6 tests) ===
        addOutputVerificationTest("Async Await Basic",
                        passPath + "asyncAwaitBasic_pass.mt");
        addOutputVerificationTest("Async Chain Promises",
                        passPath + "asyncChainPromises_pass.mt");
        addOutputVerificationTest("Async Multiple Awaits",
                        passPath + "asyncMultipleAwaits_pass.mt");
        addOutputVerificationTest("Async Parallel Execution",
                        passPath + "asyncParallelExecution_pass.mt");
        addOutputVerificationTest("Async Exception Handling",
                        passPath + "asyncExceptionHandling_pass.mt");
        addOutputVerificationTest("Async Race Condition Test",
                        passPath + "asyncRaceCondition_pass.mt");

        // === EDGE CONDITIONS (5 tests) ===
        addOutputVerificationTest("Edge Empty Function",
                        passPath + "edgeEmptyFunction_pass.mt");
        addOutputVerificationTest("Edge Max Nesting Depth",
                        passPath + "edgeMaxNestingDepth_pass.mt");
        addOutputVerificationTest("Edge Single Statement Blocks",
                        passPath + "edgeSingleStatementBlocks_pass.mt");
        addOutputVerificationTest("Edge All Control Flow Combined",
                        passPath + "edgeAllControlFlowCombined_pass.mt");
        addOutputVerificationTest("Edge Stack Depth Limit",
                        passPath + "edgeStackDepthLimit_pass.mt");

        // === MODERN FEATURES (5 tests) ===
        addOutputVerificationTest("Modern Null Coalescing Chain",
                        passPath + "modernNullCoalescingChain_pass.mt");
        addOutputVerificationTest("Modern Optional Chaining",
                        passPath + "modernOptionalChaining_pass.mt");
        addOutputVerificationTest("Modern Guard Clauses",
                        passPath + "modernGuardClauses_pass.mt");
        addOutputVerificationTest("Modern Pattern Matching",
                        passPath + "modernPatternMatching_pass.mt");
        addOutputVerificationTest("Modern Ternary Chain",
                        passPath + "modernTernaryChain_pass.mt");

        // === ERROR CASES (4 tests) ===
        addTestFromFile("Error Break Outside Loop",
                        errorPath + "errorBreakOutsideLoop_error.mt",
                        TestType::ERROR_EXPECTED,
                        "errorBreakOutsideLoop_error.mt:9:5: Break outside of loop or switch");
        addTestFromFile("Error Continue Outside Loop",
                        errorPath + "errorContinueOutsideLoop_error.mt",
                        TestType::ERROR_EXPECTED,
                        "errorContinueOutsideLoop_error.mt:9:5: Continue outside of loop");
        addTestFromFile("Error Return Outside Function",
                        errorPath + "errorReturnOutsideFunction_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Error Unreachable Code",
                        errorPath + "errorUnreachableCode_error.mt",
                        TestType::ERROR_EXPECTED);
        */

        // === CROSS-FEATURE EDGE CASES ===
        addOutputVerificationTest("Match Inside Async Function",
                        passPath + "matchInsideAsync_pass.mt");
        addOutputVerificationTest("Switch On Interpolated String",
                        passPath + "switchOnInterpolatedString_pass.mt");

        // Error tests (expected to fail)
        addTestFromFile("Final Variable Reassignment Error",
                        errorPath + "finalVariableReassignment.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Static Function Parameters Error",
                        errorPath + "staticFunctionParameters.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Final Function Parameters Error",
                        errorPath + "finalFunctionParameters.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Static For Loop Variable Error",
                        errorPath + "staticForLoopVariable.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Final For Loop Variable Error",
                        errorPath + "finalForLoopVariable.mt",
                        TestType::ERROR_EXPECTED);

        // === PREVIOUSLY-UNREGISTERED ERROR FIXTURES (recursion / ctor) ===
        addTestFromFile("Return Value From Constructor",
                        errorPath + "returnInConstructor_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Deep Recursion Stack Overflow",
                        errorPath + "recursionDeepStack_error.mt",
                        TestType::ERROR_EXPECTED);
        // Removed - loopInfiniteDetection_error.mt (has a break, completes normally).
        // Removed - errorInvalidSwitchType / switchFloatValues (mType accepts a
        // switch on an object and float cases, so they are not ERROR_EXPECTED cases).

        // === EDGE CASE TESTS - finally semantics / nesting / masking ===
        addOutputVerificationTest("Final Return Overrides Try Return",
                        passPath + "finalReturnOverridesTryReturn.mt");
        addOutputVerificationTest("Throw Inside Catch Replaces Original",
                        passPath + "throwInsideCatchReplacesOriginal.mt");
        addOutputVerificationTest("Finally Masks Try Exception",
                        passPath + "finallyMasksTryException.mt");
        addOutputVerificationTest("Deeply Nested Blocks",
                        passPath + "deeplyNestedBlocks.mt");

        // === MYT-612: a case label has the switch expression's type ===
        addTestFromFile("MYT-612 Int Case Labels On A Bool Switch",
                        errorPath + "myt612SwitchBoolCaseInt.mt",
                        TestType::ERROR_EXPECTED,
                        "myt612SwitchBoolCaseInt.mt:6:10: Switch case value of type int cannot match a switch on bool");
        addTestFromFile("MYT-612 String Case Label On An Int Switch",
                        errorPath + "myt612SwitchIntCaseString.mt",
                        TestType::ERROR_EXPECTED,
                        "myt612SwitchIntCaseString.mt:7:10: Switch case value of type string cannot match a switch on int");

        // === MYT-572: JIT short-circuit merge with a boxed right operand ===
        // `count < max && this.flag` returned the stale boxed slot on the jump
        // path after tier-up (JitCompiler_Joins.cpp). Found through
        // LimitingIterator.hasNext.
        addOutputVerificationTest("MYT-572 Short-Circuit With Boxed Right Operand HotLoop",
                                  passPath + "shortCircuitBoxedOperandHot.mt");

        // === Joins in compiled code (JitCompiler_Joins.cpp) ===
        // After an unconditional jump the JIT went on with the operand stack
        // of the other path, so `a + (c ? x : y)` read the wrong slot once
        // the function was compiled.
        addOutputVerificationTest("JIT Joins: Ternary In Every Operand Position",
                                  passPath + "jitJoinTernaryPositions.mt");
        addOutputVerificationTest("JIT Joins: Arms Of Different Representations",
                                  passPath + "jitJoinMixedTypes.mt");
        addOutputVerificationTest("JIT Joins: Before And Inside Hot Loops",
                                  passPath + "jitJoinHotLoops.mt");
        addOutputVerificationTest("JIT Joins: Inlined Callees, Calls And Exceptions In Arms",
                                  passPath + "jitJoinInlinedCalleesAndExceptions.mt");
        addOutputVerificationTest("JIT Joins: Match, Switch, Short-Circuit And Null Tests",
                                  passPath + "jitJoinStatements.mt");
        addOutputVerificationTest("JIT Joins: Async Functions And Lambdas",
                                  passPath + "jitJoinAsyncAndLambdas.mt");

        addOutputVerificationTest("Statements Leave No Value On The Stack",
                                  passPath + "unusedValuesInHotLoops.mt");

        // An exception from a function that an interpreted callee of compiled
        // code calls skipped that callee's own catch.
        addOutputVerificationTest("JIT Calls Keep The Inner Catch",
                                  passPath + "jitCallsKeepInnerCatch.mt");

        addCompiledCodeTests();
        addUnreachableCodeTests();

        // === MYT-637: deep recursion under the JIT stays on the native stack ===
        // The JIT bounded its native recursion by a frame count (256), not by
        // bytes; ~4 KB frames overflowed a 1 MB stack from depth ~250 and the
        // process died with 0xC00000FD. Both run in both tiers.
        addOutputVerificationTest("MYT-637 Recursion 900 Deep With A Hot Loop At The Bottom",
                                  passPath + "myt637DeepRecursionHotLoopAtBottom.mt");
        addOutputVerificationTest("MYT-637 Recursion 400 Deep With A Stream Pipeline At The Bottom",
                                  passPath + "myt637DeepRecursionStreamPipeline.mt");
        // The JIT's direct self-call checks the stack bytes too: a
        // self-recursion with large frames below a deep boxed one.
        addOutputVerificationTest("MYT-637 Self-Recursion Below A Deep Recursion",
                                  passPath + "myt637BoxedThenSelfDirectRecursion.mt");

        // === MYT-667: nesting past the parser's depth limit is an error ===
        // It killed the process (and the language server) with 0xC00000FD.
        const std::string depthError = "Parser recursion depth exceeded maximum of 1024";
        addOutputVerificationTest("MYT-667 Deep Nesting Below The Parser Limit",
                                  passPath + "parserDepthBelowLimit.mt");
        addTestFromFile("MYT-667 Too Many Nested Parentheses",
                        errorPath + "parserDepthNestedParentheses.mt", TestType::ERROR_EXPECTED, depthError);
        addTestFromFile("MYT-667 Too Many Nested Calls",
                        errorPath + "parserDepthNestedCalls.mt", TestType::ERROR_EXPECTED, depthError);
        addTestFromFile("MYT-667 Too Many Nested Statements",
                        errorPath + "parserDepthNestedStatements.mt", TestType::ERROR_EXPECTED, depthError);
        addTestFromFile("MYT-667 Too Many Else-Ifs",
                        errorPath + "parserDepthElseIfChain.mt", TestType::ERROR_EXPECTED, depthError);

        // === `a - -1` and `a + ++b` are two operators ===
        addOutputVerificationTest("Sign After + And -",
                        passPath + "signAfterAdditiveOperator.mt");

        // === A function returns a value on every path, as a method does ===
        addOutputVerificationTest("Return On All Paths",
                        passPath + "returnOnAllPaths.mt");
        addTestFromFile("Function Missing Return",
                        errorPath + "functionMissingReturn.mt",
                        TestType::ERROR_EXPECTED,
                        "Function 'f' must return a value of type 'int' on all code paths");
        addTestFromFile("Function Missing Return On One Path",
                        errorPath + "functionMissingReturnOnePath.mt",
                        TestType::ERROR_EXPECTED,
                        "Function 'f' must return a value of type 'string' on all code paths");

        addMtcRoundTripTest("Return On All Paths (.mtc)",
                        passPath + "returnOnAllPaths.mt");

        // Long chains: 256 operators was the most the optimizer took, and
        // longer ones killed the process where it did not look.
        const std::string chainError = "Code is chained or nested too deeply";
        addOutputVerificationTest("MYT-667 Chains Of 300 Operators And Calls", passPath + "longChains.mt");
        addTestFromFile("MYT-667 Operator Chain Past The Limit",
                        errorPath + "operatorChainTooLong.mt", TestType::ERROR_EXPECTED,
                        "operatorChainTooLong.mt:804:5: " + chainError);
        addTestFromFile("MYT-667 Call Chain Past The Limit",
                        errorPath + "callChainTooLong.mt", TestType::ERROR_EXPECTED,
                        "callChainTooLong.mt:407:6: " + chainError);
        addTestFromFile("MYT-667 Statement Nesting Past The Limit",
                        errorPath + "statementNestingTooDeep.mt", TestType::ERROR_EXPECTED,
                        "statementNestingTooDeep.mt:37:1: " + chainError);
        addTestFromFile("MYT-667 Type Nested Past The Limit",
                        errorPath + "typeNestedTooDeeply.mt", TestType::ERROR_EXPECTED,
                        "at most 255 array dimensions");
        addTestFromFile("MYT-667 Error Location Inside A Long Chain",
                        errorPath + "longChainErrorLocation.mt", TestType::ERROR_EXPECTED,
                        "longChainErrorLocation.mt:155:");
        addChainCompileTimeTests();

        // === switch and match compare as `==` does ===
        addOutputVerificationTest("Switch On A Box", passPath + "switchOnBox.mt");
        addMtcRoundTripTest("Switch On A Box (.mtc)", passPath + "switchOnBox.mt");
        addOutputVerificationTest("Match On A Box", passPath + "matchOnBox.mt");
        addMtcRoundTripTest("Match On A Box (.mtc)", passPath + "matchOnBox.mt");
        addOutputVerificationTest("Switch And Match On A Box In Hot Loops", passPath + "switchOnBoxHotLoops.mt");
        addTestFromFile("Switch On An Int Object With A String Label",
                        errorPath + "switchIntBoxCaseString.mt", TestType::ERROR_EXPECTED,
                        "switchIntBoxCaseString.mt:7:10: Switch case value of type string cannot match a switch on Int");
        addTestFromFile("Switch On A String Object With An Int Label",
                        errorPath + "switchStringBoxCaseInt.mt", TestType::ERROR_EXPECTED,
                        "Switch case value of type int cannot match a switch on String");
        addTestFromFile("Switch On An Object With An Int Label",
                        errorPath + "switchObjectCaseInt.mt", TestType::ERROR_EXPECTED,
                        "Switch case value of type int cannot match a switch on Object");
        addTestFromFile("Switch On A Type Parameter With A String Label",
                        errorPath + "switchTypeParameterCaseString.mt", TestType::ERROR_EXPECTED,
                        "Switch case value of type string cannot match a switch on T");
        addTestFromFile("Switch On A Class With A Label Of Another Class",
                        errorPath + "switchUnrelatedClasses.mt", TestType::ERROR_EXPECTED,
                        "Switch case value of type Cat cannot match a switch on Dog");
        addTestFromFile("Match On An Int With A String Pattern",
                        errorPath + "matchIntCaseString.mt", TestType::ERROR_EXPECTED,
                        "matchIntCaseString.mt:5:10: Match case value of type string cannot match a match on int");
        addTestFromFile("Match On A Bool Object With An Int Pattern",
                        errorPath + "matchBoolBoxCaseInt.mt", TestType::ERROR_EXPECTED,
                        "Match case value of type int cannot match a match on Bool");

        // === The body of a switch is a scope of its own ===
        addOutputVerificationTest("String Switch Scope", passPath + "stringSwitchScope.mt");
        addMtcRoundTripTest("String Switch Scope (.mtc)", passPath + "stringSwitchScope.mt");
        addTestFromFile("Variable Of A String Switch After It", errorPath + "stringSwitchVariableAfter.mt",
                        TestType::ERROR_EXPECTED, "Variable 'n' is not defined");

        // === MYT-753: a type pattern takes every type that isClassOf takes ===
        for (const std::string fixture : {"matchPatternTypeArguments", "myt753TypePatterns"})
        {
            addOutputVerificationTest(fixture, passPath + fixture + ".mt");
            addMtcRoundTripTest(fixture + " (.mtc)", passPath + fixture + ".mt");
        }
        addTestFromFile("MYT-753 Nullable Type Pattern", errorPath + "myt753NullableTypePattern.mt",
                        TestType::ERROR_EXPECTED, "A type pattern cannot be nullable");
        addTestFromFile("MYT-753 Type Pattern Without A Name", errorPath + "myt753TypePatternWithoutName.mt",
                        TestType::ERROR_EXPECTED, "A type pattern names the value it finds");

        // A case without a break runs into the next one, also for the check that every path returns.
        addOutputVerificationTest("Switch Whose Every Path Returns",
                        passPath + "switchEveryPathReturns.mt");
        addMtcRoundTripTest("Switch Whose Every Path Returns (.mtc)",
                        passPath + "switchEveryPathReturns.mt");
        addTestFromFile("Switch That A Break Leaves Before The Return",
                        errorPath + "switchBreakSkipsReturn.mt", TestType::ERROR_EXPECTED,
                        "must return a value of type 'string' on all code paths");
        addTestFromFile("Switch Whose Last Case Does Not Return",
                        errorPath + "switchLastCaseFallsOut.mt", TestType::ERROR_EXPECTED,
                        "must return a value of type 'string' on all code paths");

        addDuplicateCaseTests();
        addCaseVariableTests();
        addFinalGlobalTests();
        registerConditionTests();
    }

    void ControlFlowTestSuite::addCaseVariableTests()
    {
        addOutputVerificationTest("Variables Of The Cases", passPath + "caseVariables.mt");
        addMtcRoundTripTest("Variables Of The Cases (.mtc)", passPath + "caseVariables.mt");
        addOutputVerificationTest("Blocks Are Scopes", passPath + "blockScopes.mt");
        addMtcRoundTripTest("Blocks Are Scopes (.mtc)", passPath + "blockScopes.mt");
        addTestFromFile("Variable Of A Block After It", errorPath + "blockVariableAfter.mt",
                        TestType::ERROR_EXPECTED, "Variable 'n' is not defined");
        const auto otherCase = [](const std::string& name, const std::string& type) {
            return "Variable '" + name + "' of type '" + type +
                   "' is read before it is assigned: another case of the switch declares it";
        };
        for (const auto& [fixture, message] : std::vector<std::pair<std::string, std::string>>{
                 {"caseVariableUnassigned", otherCase("n", "int")},
                 {"caseVariableFallThrough", otherCase("n", "int")},
                 {"caseVariableStringSwitch", otherCase("s", "string")},
                 {"caseVariableNullable", otherCase("a", "A")},
                 {"caseVariableSomePaths", otherCase("n", "int")},
                 {"caseVariableIncrement", otherCase("n", "int")},
                 {"caseVariableInLambda", otherCase("n", "int")},
                 {"caseVariableInferred", "Variable 'n' is not defined"},
                 {"caseVariableMatch", "Variable 'n' is not defined"}})
        {
            addTestFromFile("Variable Of Another Case: " + fixture, errorPath + fixture + ".mt",
                            TestType::ERROR_EXPECTED, message);
        }
    }

    // Refused when it is compiled: none of the functions is called.
    void ControlFlowTestSuite::addFinalGlobalTests()
    {
        for (const auto& [fixture, message] : std::vector<std::pair<std::string, std::string>>{
                 {"finalGlobalReassignedUnreached", "Cannot assign to final variable 'limit'"},
                 {"finalGlobalIncrementUnreached", "Cannot assign to final variable 'limit'"},
                 {"finalGlobalValueField", "Cannot modify a field of final variable 'p'"},
                 {"finalGlobalValueCall", "Cannot call 'bump' on final variable 'p'"}})
        {
            addTestFromFile("Final Global: " + fixture, errorPath + fixture + ".mt",
                            TestType::ERROR_EXPECTED, message);
        }
    }

    void ControlFlowTestSuite::addDuplicateCaseTests()
    {
        const std::string passPath = "mType/tests/testFiles/controlFlow/pass/";
        const std::string errorPath = "mType/tests/testFiles/controlFlow/error/";

        addOutputVerificationTest("Case Labels That Are No Duplicates", passPath + "caseLabelsNotDuplicates.mt");
        const auto addDuplicate = [&](const std::string& name, const std::string& file, const std::string& error) {
            addTestFromFile(name, errorPath + file, TestType::ERROR_EXPECTED, file + error);
        };
        const std::string label = "Duplicate case label: the case on ";
        addDuplicate("Switch With A Duplicate Int Label", "switchDuplicateInt.mt",
                     ":6:10: " + label + "line 4, column 10 has the same value");
        addDuplicate("Switch With A Duplicate String Label", "switchDuplicateString.mt",
                     ":5:14: " + label + "line 3, column 14 has the same value");
        addDuplicate("Switch With A Duplicate Negative Label", "switchDuplicateNegative.mt",
                     ":5:10: " + label + "line 3, column 10 has the same value");
        addDuplicate("Switch With Equal Int And Float Labels", "switchDuplicateIntAndFloat.mt",
                     ":5:10: " + label + "line 4, column 10 has the same value");
        addDuplicate("Switch With A Duplicate Null Label", "switchDuplicateNull.mt",
                     ":4:10: " + label + "line 3, column 10 has the same value");
        addDuplicate("Switch With A Second Default", "switchDuplicateDefault.mt",
                     ":4:5: Duplicate 'default': the first one is on line 2, column 5");
        addDuplicate("Match With A Duplicate Int Pattern", "matchDuplicateInt.mt",
                     ":3:10: " + label + "line 2, column 10 has the same value");
        addDuplicate("Match With A Duplicate Null Pattern", "matchDuplicateNull.mt",
                     ":5:5: " + label + "line 3, column 5 has the same value");
        addDuplicate("Match With A Second Default", "matchDuplicateDefault.mt",
                     ":6:13: Duplicate 'default': the first one is on line 5, column 13");

        // === MYT-748: a type pattern names a type that exists ===
        for (const std::string fixture : {"myt748UnknownTypePattern", "myt748UnknownElementTypePattern"})
        {
            addTestFromFile(fixture, errorPath + fixture + ".mt", TestType::ERROR_EXPECTED,
                            "Undefined type 'Missing'. Did you forget to import it?");
        }
        addTestFromFile("A Type Pattern With Elements That May Be Null", errorPath + "caseNullableElements.mt",
                        TestType::ERROR_EXPECTED, "Write 'case Int[]'");
    }
}
