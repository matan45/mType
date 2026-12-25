#include "NumericsTestSuite.hpp"

namespace tests::testSuite
{
    using namespace testFramework;

    void NumericsTestSuite::setupTests()
    {
        // === INT64 BOUNDARIES AND WRAP SEMANTICS ===
        addOutputVerificationTest("Int32 Boundary Literals",
                        passPath + "int32BoundaryLiterals.mt");
        addOutputVerificationTest("Int64 Wrap Add/Sub/Mul",
                        passPath + "int64WrapArithmetic.mt");
        // INT64_MIN / -1 and % -1 use Java-style wrapping semantics.
        addOutputVerificationTest("Int64 Min Mod Minus One",
                        passPath + "int64MinModMinusOne.mt");

        // === MODULO SIGN SEMANTICS ===
        addOutputVerificationTest("Negative Modulo Operands (truncated)",
                        passPath + "negativeModuloOperands.mt");

        // === SHIFTS ===
        addOutputVerificationTest("Shift Boundary Amounts (0 and 63, arithmetic >>)",
                        passPath + "shiftBoundaryAmounts.mt");
        // Hot-loop variant so the JIT pass compiles the shift helpers; the
        // --no-jit pass exercises the interpreter on the same fixture.
        addOutputVerificationTest("Shift Chain Hot Loop",
                        passPath + "shiftChainHotLoop.mt");

        // === BITWISE OPERATORS ===
        addOutputVerificationTest("Bitwise And/Or/Xor Boundary Values",
                        passPath + "bitwiseAndOrXorBoundaries.mt");
        addOutputVerificationTest("Bitwise Not Chain",
                        passPath + "bitwiseNotChain.mt");
        addOutputVerificationTest("Bitwise Result In Condition",
                        passPath + "bitwiseInCondition.mt");

        // === FLOAT SPECIAL VALUES ===
        // NaN/inf are produced via overflow (exponent literals are
        // unsupported); fixtures print boolean discriminators, never raw
        // NaN/inf text, so they are immune to print-formatting changes.
        addOutputVerificationTest("Float NaN Comparison Semantics",
                        passPath + "floatNanComparisons.mt");
        addOutputVerificationTest("Float Overflow Saturates To Inf",
                        passPath + "floatOverflowToInf.mt");

        // === ERROR PATHS ===
        // Runtime arithmetic errors. These pin the executor message text
        // ("Division by zero" etc.) because the MT-E5005 code is shared by
        // all runtime errors and would not discriminate.
        addTestFromFile("Div By Zero (runtime, non-constant)",
                        errorPath + "divByZeroRuntime_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Division by zero");
        addTestFromFile("Modulo By Zero (runtime, non-constant)",
                        errorPath + "moduloByZeroRuntime_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Modulo by zero");
        // BY DESIGN: mType floats do not produce IEEE infinity from division;
        // float x/0.0 is the same runtime error as the int case. (Overflow
        // does saturate to inf — see Float Overflow Saturates To Inf above.)
        addTestFromFile("Float Div By Zero (runtime)",
                        errorPath + "floatDivByZeroRuntime_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Division by zero");
        addTestFromFile("Shift Amount Above 63 Rejected",
                        errorPath + "shiftAmountTooLarge_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Shift amount");
        addTestFromFile("Negative Shift Amount Rejected",
                        errorPath + "shiftAmountNegative_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Shift amount");
        // BY DESIGN pin: VM runtime errors (MT-E5005 family) are a separate
        // channel from script-thrown Exceptions — a script-level try/catch
        // does NOT intercept them. If this test starts failing because the
        // catch fires, that is a deliberate language change, not a regression
        // in the test.
        addTestFromFile("VM Runtime Error Not Catchable By Script",
                        errorPath + "divByZeroNotCatchable_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Division by zero");
        addTestFromFile("Int Literal Beyond Int64 Range Rejected",
                        errorPath + "intLiteralOutOfRange_error.mt",
                        TestType::ERROR_EXPECTED,
                        "out of range");

        // === CANARIES (MYT-385: INT LITERALS TRUNCATED TO 32 BITS) ===
        // ExpressionParser.cpp:863 narrows Token::intValue through
        // static_cast<int>, so any literal above INT32_MAX wraps (INT64_MAX
        // prints as -1). Lexer/Token/IntegerNode/constant pool are all
        // int64-clean; the single cast is the bug. These pin the CORRECT
        // output and stay failing until MYT-385 lands — do not delete or
        // weaken them (memory: feedback_keep_failing_canary_tests).
        addOutputVerificationTest("CANARY Int64 Max Literal",
                        passPath + "int64MaxLiteral.mt");
        addOutputVerificationTest("CANARY Int Literal Above Int32 Max",
                        passPath + "intLiteralAboveInt32Max.mt");

        // === CANARIES (MYT-386: CONSTANT COMPARISON ALWAYS TAKES THEN-BRANCH) ===
        // ConstantFoldingPattern::applyComparison emits PUSH_BOOL whose
        // operand is a constant-pool index, but handlePushBool reads the
        // operand as the inline boolean — a nonzero pool index makes every
        // folded constant comparison read as true, so `if (1 == 2)` executes
        // its body and `while (1 == 2)` loops. Ternary, bool-variable
        // conditions and string comparisons are unaffected. These pin the
        // CORRECT branch selection and stay failing until MYT-386 lands.
        addOutputVerificationTest("CANARY Constant Comparison Branch Selection",
                        passPath + "constantComparisonBranch.mt");
        addOutputVerificationTest("CANARY Dead Branch Constant Condition",
                        passPath + "deadBranchConstantCondition.mt");

        // === INT64 DIVISION EDGE CASES ===
        // The historical MYT-387 crash repro is kept unregistered for
        // reference at errorPath + "int64MinDivMinusOne_crash.mt"; active
        // coverage is the two pass fixtures below.
        addOutputVerificationTest("Int64 Min Div Minus One",
                        passPath + "int64MinDivMinusOne.mt");
        addOutputVerificationTest("Int64 Min Div/Mod Minus One Hot",
                        passPath + "int64MinDivModMinusOneHot.mt");

        // === MYT-606: int into float slots, mixed int/float comparisons ===
        addOutputVerificationTest("MYT-606 Int Stored Into Float Local Is A Float",
                        passPath + "myt606FloatLocalFromInt.mt");
        addOutputVerificationTest("MYT-606 Int Stored Into Float Field Is A Float",
                        passPath + "myt606FloatFieldFromInt.mt");
        addOutputVerificationTest("MYT-606 Int Returned, Passed Or Indexed As Float",
                        passPath + "myt606FloatReturnArgsIndex.mt");
        addOutputVerificationTest("MYT-606 Int Into Float Slots Hot",
                        passPath + "myt606FloatFromIntHotLoop.mt");
        addOutputVerificationTest("MYT-606 Float Slot Set From Int Prints As Float",
                        passPath + "myt606FloatSlotPrintsAsFloat.mt");
        addOutputVerificationTest("MYT-606 Int Args To super/this/In-Class Calls Are Floats",
                        passPath + "myt606FloatArgsSuperThisInClass.mt");
        addOutputVerificationTest("MYT-606 Mixed Int/Float Comparisons",
                        passPath + "myt606MixedComparisons.mt");
        addOutputVerificationTest("MYT-606 Mixed Int/Float Comparisons Hot",
                        passPath + "myt606MixedComparisonsHotLoop.mt");

        // === MYT-610: JIT float comparisons with NaN follow IEEE 754 ===
        addOutputVerificationTest("MYT-610 NaN Comparisons In Compiled Code",
                        passPath + "myt610NanComparisonsHotFn.mt");

        // === MYT-608: JIT arithmetic faults are the interpreter's errors ===
        addTestFromFile("MYT-608 JIT Integer Division By Zero",
                        errorPath + "myt608JitDivByZeroHotFn.mt",
                        TestType::ERROR_EXPECTED,
                        "Division by zero");

        // === MYT-610: int arguments to float method parameters widen ===
        addOutputVerificationTest("MYT-610 Method Int Argument To Float Parameter",
                        passPath + "myt610MethodIntArgToFloatParam.mt");

        // === MYT-609: inferred locals widen at compile time; no implicit narrowing ===
        addOutputVerificationTest("MYT-609 Inferred Local Widening In JIT Code",
                        passPath + "myt609InferredLocalWideningHotLoop.mt");
        addTestFromFile("MYT-609 Compound Int Plus Float Rejected",
                        errorPath + "myt609CompoundIntPlusFloat.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign float to int");

        // === MYT-609: typed arithmetic on boxed operands in JIT code; MYT-608 float div by zero ===
        addOutputVerificationTest("MYT-609 JIT Float Field Times Int Hot Loop",
                        passPath + "myt609JitFloatFieldPlusIntHotLoop.mt");
        addOutputVerificationTest("MYT-609 JIT Int Field Arithmetic Hot Loop",
                        passPath + "myt609JitIntFieldArithHotLoop.mt");
        addTestFromFile("MYT-608 JIT Float Division By Zero",
                        errorPath + "myt608JitFloatDivByZeroHotLoop.mt",
                        TestType::ERROR_EXPECTED,
                        "Division by zero");

        // === MYT-609: generic arithmetic is one core in both tiers; no int/float mixing at run time ===
        addOutputVerificationTest("MYT-609 JIT Quickened Generic Add On Boxes",
                        passPath + "myt609JitQuickenedGenericAddBoxes.mt");
        addTestFromFile("MYT-609 Untyped Int Plus Float Rejected",
                        errorPath + "myt609StrictMixedArithmetic.mt",
                        TestType::ERROR_EXPECTED,
                        "ADD requires operands of the same numeric type");
        addTestFromFile("MYT-609 JIT Untyped Int Plus Float Rejected",
                        errorPath + "myt609JitStrictMixedBoxes.mt",
                        TestType::ERROR_EXPECTED,
                        "ADD requires operands of the same numeric type");
        addOutputVerificationTest("MYT-609 JIT Generic Op Result As Array Index",
                        passPath + "myt609JitGenericOpBoxedIndex.mt");
        addOutputVerificationTest("MYT-609 JIT String Box Concatenation",
                        passPath + "myt609JitStringBoxConcat.mt");
        addOutputVerificationTest("MYT-609 JIT Float Box Field Receiver",
                        passPath + "myt609JitFloatBoxFieldReceiver.mt");

        // === MYT-611: a popped slot's cached register never reaches the next value pushed there ===
        addOutputVerificationTest("MYT-611 JIT Float Assigned In If",
                        passPath + "myt611JitFloatAssignInIf.mt");
        addOutputVerificationTest("MYT-611 JIT Float Assigned First In Loop Body",
                        passPath + "myt611JitFloatAssignFirstInLoopBody.mt");
        addOutputVerificationTest("MYT-611 JIT Float Assigned After Branch In Compiled Function",
                        passPath + "myt611JitFloatAssignInWhileFn.mt");
        addOutputVerificationTest("MYT-611 JIT Float Assigned In If, Boxed Frame",
                        passPath + "myt611JitFloatAssignBoxedFrame.mt");
        addOutputVerificationTest("MYT-611 JIT Branch On Inlined Predicate With Two Returns",
                        passPath + "myt611JitInlinedPredicateTwoReturns.mt");
        addTestFromFile("MYT-611 JIT Float Set To Zero In If Then Divided",
                        errorPath + "myt611JitFloatAssignThenDivide.mt",
                        TestType::ERROR_EXPECTED,
                        "Division by zero");

        // === MYT-611: NEG, INC and DEC on a float stay float in JIT code ===
        addOutputVerificationTest("MYT-611 JIT Float Negate",
                        passPath + "myt611JitFloatNegate.mt");
        addOutputVerificationTest("MYT-611 JIT Float Increment And Decrement",
                        passPath + "myt611JitFloatIncDec.mt");
        addOutputVerificationTest("MYT-611 JIT Negate Float And Int Fields",
                        passPath + "myt611JitFloatFieldNegate.mt");

        // === MYT-611: a generic `+` concatenates and formats alike in both tiers ===
        addOutputVerificationTest("MYT-611 JIT String Plus Object",
                        passPath + "myt611JitConcatObject.mt");
        addOutputVerificationTest("JIT Concatenation Of Null",
                        passPath + "jitConcatNull.mt");
        addOutputVerificationTest("MYT-611 JIT Object Plus Object",
                        passPath + "myt611JitConcatObjectObject.mt");
        addOutputVerificationTest("MYT-611 JIT String Plus Array",
                        passPath + "myt611JitConcatArray.mt");
        addOutputVerificationTest("MYT-611 JIT String Plus Value Object",
                        passPath + "myt611JitConcatValueObject.mt");

        // === MYT-611: `==`, `!=` and ordering are one rule in both tiers ===
        addOutputVerificationTest("MYT-611 JIT Object Identity Equality",
                        passPath + "myt611JitObjectIdentityEquals.mt");
        addOutputVerificationTest("MYT-611 JIT Value Object And Box Equality",
                        passPath + "myt611JitValueObjectEquals.mt");
        addOutputVerificationTest("MYT-611 JIT Field Compared With Literal Or Local",
                        passPath + "myt611JitFieldCompareLiteral.mt");
        addTestFromFile("MYT-611 JIT Ordering Of Non-Numeric Objects",
                        errorPath + "myt611JitOrderNonNumericObjects.mt",
                        TestType::ERROR_EXPECTED,
                        "LT requires numeric operands");

        // === MYT-611: what the interpreter quickened is an observation, not a type, in JIT code ===
        addOutputVerificationTest("MYT-611 JIT Quickened Object Local Keeps A String",
                        passPath + "myt611JitQuickenedLocalKeepsString.mt");
        addTestFromFile("MYT-611 JIT Quickened Object Local Rejects Float Plus Int",
                        errorPath + "myt611JitQuickenedLocalFloatRejected.mt",
                        TestType::ERROR_EXPECTED,
                        "ADD requires operands of the same numeric type");

        // === MYT-611: a method call on a primitive receiver boxes it in JIT code ===
        addOutputVerificationTest("MYT-611 JIT Method Call On A Primitive Receiver",
                        passPath + "myt611JitMethodOnPrimitiveReceiver.mt");

        // === MYT-633: postfix yields the old value, prefix the new one ===
        // Postfix yielded the new value; `a[i]++` stored nothing; `C::s++`
        // read as a value left none (IncrementCompiler).
        addOutputVerificationTest("MYT-633 Postfix Yields The Old Value On Every Operand",
                        passPath + "myt633PostfixYieldsOldValue.mt");
        addOutputVerificationTest("MYT-633 Postfix And Prefix Values In Hot Loops",
                        passPath + "myt633PostfixInHotLoops.mt");
        addTestFromFile("MYT-633 Increment Of A Call Result",
                        errorPath + "myt633IncrementOfCallResult.mt",
                        TestType::ERROR_EXPECTED,
                        "The operand of '++' must be a variable, a field or an array element");

        // === The result of a box's method called on a primitive is typed ===
        addOutputVerificationTest("Box Method Result On A Primitive",
                        passPath + "boxMethodResultOnPrimitive.mt");
        addTestFromFile("Box Method Result On A Primitive, Mismatch",
                        errorPath + "boxMethodResultOnPrimitiveMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Invalid operation: cannot apply '<' to string and int");

        // === MYT-755: `%` on floats; a constant division by zero is an error ===
        addOutputVerificationTest("MYT-755 Float Modulo", passPath + "myt755FloatModulo.mt");
        addMtcRoundTripTest("MYT-755 Float Modulo (.mtc)", passPath + "myt755FloatModulo.mt");
        addTestFromFile("MYT-755 Float Modulo By Zero", errorPath + "myt755FloatModuloByZero.mt",
                        TestType::ERROR_EXPECTED, "myt755FloatModuloByZero.mt:1:51: Runtime error: Modulo by zero");
        addTestFromFile("MYT-755 Constant Division By Zero", errorPath + "myt755ConstantDivisionByZero.mt",
                        TestType::ERROR_EXPECTED, "Division by zero");
        addTestFromFile("MYT-755 Constant Modulo By Zero", errorPath + "myt755ConstantModuloByZero.mt",
                        TestType::ERROR_EXPECTED, "Modulo by zero");
        addTestFromFile("MYT-755 Constant Float Division By Zero", errorPath + "myt755ConstantFloatDivisionByZero.mt",
                        TestType::ERROR_EXPECTED, "Division by zero");
    }
}
