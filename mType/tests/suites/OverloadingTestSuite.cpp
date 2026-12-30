#include "OverloadingTestSuite.hpp"

namespace tests::testSuite
{
    using namespace testFramework;

    void OverloadingTestSuite::setupTests()
    {
        // === BASIC OVERLOADING TESTS ===
        // Tests for fundamental overload resolution features

        addOutputVerificationTest("Basic Function Overload",
                        passPath + "basicFunctionOverload.mt");
        addOutputVerificationTest("Basic Method Overload",
                        passPath + "basicMethodOverload.mt");
        addOutputVerificationTest("Static Method Overload",
                        passPath + "staticMethodOverload.mt");
        addOutputVerificationTest("Constructor Overload",
                        passPath + "constructorOverload.mt");

        // === GENERIC OVERLOADING TESTS ===
        // Tests for overloading with generic type parameters

        addOutputVerificationTest("Generic Function Overload",
                        passPath + "genericFunctionOverload.mt");
        addOutputVerificationTest("Generic Method Overload",
                        passPath + "genericMethodOverload.mt");

        // === INTEGRATION TESTS ===
        // Comprehensive tests combining multiple overloading scenarios

        addOutputVerificationTest("Integration Test",
                        passPath + "integrationTest.mt");

        // === ADVANCED TESTS ===
        // Complex nested generics and edge case scenarios

        addOutputVerificationTest("Nested Generics Overload",
                        passPath + "nestedGenericsOverload.mt");
        addOutputVerificationTest("Edge Cases Overload",
                        passPath + "edgeCasesOverload.mt");
        addOutputVerificationTest("Complex Overload Scenarios",
                        passPath + "complexOverloadScenarios.mt");

        // === EDGE CASE TESTS ===
        // Tests targeting conversion priority boundaries and tricky resolution scenarios

        addOutputVerificationTest("Deep Inheritance Distance",
                        passPath + "deepInheritanceDistance.mt");
        addOutputVerificationTest("Widening vs AutoBoxing",
                        passPath + "wideningVsAutoBoxing.mt");
        addOutputVerificationTest("Three Way Conversion Priority",
                        passPath + "threeWayConversionPriority.mt");
        addOutputVerificationTest("Interface vs Class Overload",
                        passPath + "interfaceVsClassOverload.mt");
        addOutputVerificationTest("Constructor Overload Widening",
                        passPath + "constructorOverloadWidening.mt");
        addOutputVerificationTest("Zero vs One Param",
                        passPath + "zeroVsOneParam.mt");
        addOutputVerificationTest("Single Widening Fallback",
                        passPath + "singleWideningFallback.mt");
        addOutputVerificationTest("Generic vs Concrete Preference",
                        passPath + "genericVsConcretePreference.mt");
        addOutputVerificationTest("Multi Param Mixed Conversions",
                        passPath + "multiParamMixedConversions.mt");
        addOutputVerificationTest("Null With Primitive Overload",
                        passPath + "nullWithPrimitiveOverload.mt");

        // === CROSS-FEATURE EDGE CASES ===
        addOutputVerificationTest("Overload Generic + Nullable",
                        passPath + "overloadGenericNullable.mt");

        // === ERROR TESTS ===
        // Tests for overload resolution error scenarios.
        // Substring matchers pin which error fires - without them a regression that
        // swaps "ambiguous" for "no matching overload" (or any other throw) would
        // pass silently.

        addTestFromFile("Ambiguous Call",
                    errorPath + "ambiguousCall.mt",
                    TestType::ERROR_EXPECTED,
                    "ambiguous call to");
        addTestFromFile("No Matching Overload",
                    errorPath + "noMatchingOverload.mt",
                    TestType::ERROR_EXPECTED,
                    "no matching overload for call to");
        addTestFromFile("Null Ambiguity Two Classes",
                    errorPath + "nullAmbiguityTwoClasses.mt",
                    TestType::ERROR_EXPECTED,
                    "ambiguous call to");

        // Duplicate signatures: those of a class are found by the parser
        // (MT-E0005), those of functions at registration (MT-E0004).
        addTestFromFile("Duplicate Method Signature",
                    errorPath + "duplicateMethodSignature.mt",
                    TestType::ERROR_EXPECTED,
                    "Duplicate instance method declaration");
        addTestFromFile("Duplicate Static Method Signature",
                    errorPath + "duplicateStaticMethodSignature.mt",
                    TestType::ERROR_EXPECTED,
                    "Duplicate static method declaration");
        addTestFromFile("Function Declared Twice",
                    errorPath + "functionDeclaredTwice.mt",
                    TestType::ERROR_EXPECTED,
                    "Duplicate function signature: 'size(int)'");
        addTestFromFile("Function With Another Number Of Type Parameters",
                    errorPath + "functionTypeParameterCount.mt",
                    TestType::ERROR_EXPECTED,
                    "Duplicate function signature: 'show(A)'");
        addTestFromFile("Return Type Only Overload",
                    errorPath + "returnTypeOnlyOverload.mt",
                    TestType::ERROR_EXPECTED,
                    "Duplicate instance method declaration");

        // Overload resolution errors at call sites.
        addTestFromFile("Null Ambiguity Inheritance",
                    errorPath + "nullAmbiguityInheritance.mt",
                    TestType::ERROR_EXPECTED,
                    "ambiguous call to");
        addTestFromFile("Constructor No Matching Overload",
                    errorPath + "constructorNoMatchingOverload.mt",
                    TestType::ERROR_EXPECTED,
                    "no matching overload for call to");
        addTestFromFile("Diamond Interface Ambiguous",
                    errorPath + "diamondInterfaceAmbiguous.mt",
                    TestType::ERROR_EXPECTED,
                    "ambiguous call to");

        // === EDGE CASE TESTS - static vs instance same name / generic vs concrete / Int-Float ambig ===
        addOutputVerificationTest("Overload Static And Instance Same Name",
                        passPath + "overloadStaticAndInstanceSameName.mt");
        addOutputVerificationTest("Overload Generic Vs Concrete",
                        passPath + "overloadGenericVsConcrete.mt");

        addOutputVerificationTest("Overload Ambiguous Int Float",
                        passPath + "overloadAmbiguousIntFloat.mt");
        addOutputVerificationTest("Static Overload Return Type Recovery",
                        passPath + "staticOverloadReturnsVoid.mt");
        addOutputVerificationTest("Static Overload Chained Member Access",
                        passPath + "overloadStaticChainedMemberAccess.mt");
        addOutputVerificationTest("Static Overload Assigned To Var",
                        passPath + "overloadStaticAssignedToVar.mt");
        addOutputVerificationTest("Static Overload In Arithmetic",
                        passPath + "overloadStaticInArithmetic.mt");
        addOutputVerificationTest("Static Overload Nested As Arg",
                        passPath + "overloadStaticNestedAsArg.mt");

        // === MYT-602: overloaded calls are checked against the picked overload ===
        addTestFromFile("MYT-602 Overloaded Function Argument Mismatch",
                        errorPath + "myt602OverloadedFnArgMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Function 'f' parameter 1 expects Bx<Num> but got Bx<Tag>");
        addOutputVerificationTest("MYT-602 Explicit Array Type Argument Picks Overload",
                        passPath + "myt602ExplicitArrayTypeArgOverload.mt");

        // === MYT-610: method arguments widen int -> float; exact still wins ===
        addOutputVerificationTest("MYT-610 Exact Overload Beats Int To Float Widening",
                        passPath + "myt610ExactBeatsWidening.mt");
        addTestFromFile("MYT-610 Int Array For Float Array Parameter Rejected",
                        errorPath + "myt610IntArrayForFloatArrayParam.mt",
                        TestType::ERROR_EXPECTED,
                        "expects float[] but got int[]");

        // === MYT-608: type parameters by declaration, not by name length ===
        addOutputVerificationTest("MYT-608 Two-Letter Classes Are Not Type Parameters",
                        passPath + "myt608TwoLetterClassNotGeneric.mt");
        addOutputVerificationTest("MYT-608 Single-Letter Classes Are Not Type Parameters",
                        passPath + "myt608SingleLetterClassNotGeneric.mt");
        addOutputVerificationTest("MYT-608 Subclass Argument Resolves Overload By Inheritance",
                        passPath + "myt608SubclassArgOverload.mt");
        addTestFromFile("MYT-608 Long Class Name Argument Mismatch Names The Parameter",
                        errorPath + "myt608LongClassArgMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Function 'f' parameter 1 expects Boxy<Num> but got Boxy<Tag>");

        // === MYT-724: every object converts to an Object parameter, last ===
        addOutputVerificationTest("MYT-724 Object Overload Takes What No Other Does",
                        passPath + "myt724ObjectOverload.mt");
        // === MYT-721: one constructor rule for new, super(...) and this(...) ===
        addOutputVerificationTest("MYT-721 Most Specific Constructor Runs",
                        passPath + "myt721ConstructorChoice.mt");
        addOutputVerificationTest("MYT-721 Most Specific Constructor Runs In A Hot Loop",
                        passPath + "myt721ConstructorChoiceHot.mt");
        addOutputVerificationTest("MYT-721 super(...), this(...) And super.m(...) Pick The Overload",
                        passPath + "myt721SuperAndThis.mt");
        addOutputVerificationTest("MYT-721 Overloaded Free Function Called Inside A Class",
                        passPath + "myt721FreeFunctionInClass.mt");
        addOutputVerificationTest("MYT-721 Box Argument Unboxed For An Overload",
                        passPath + "myt721BoxArgumentToOverload.mt");
        addTestFromFile("MYT-721 Ambiguous Constructor Call",
                        errorPath + "myt721AmbiguousConstructor.mt",
                        TestType::ERROR_EXPECTED,
                        "ambiguous call to 'Pick'");
        addTestFromFile("A Primitive Argument Is No Object For An Overload",
                        errorPath + "primitiveIsNoObjectArgument.mt",
                        TestType::ERROR_EXPECTED, "no matching overload for call to 'f'");
        addTestFromFile("MYT-721 No Constructor Accepts The Argument",
                        errorPath + "myt721NoMatchingConstructor.mt",
                        TestType::ERROR_EXPECTED,
                        "no matching overload for call to 'Pick'");
        addTestFromFile("MYT-721 super(...) Argument Checked",
                        errorPath + "myt721SuperConstructorWrongArg.mt",
                        TestType::ERROR_EXPECTED,
                        "Constructor parameter 1 expects int but got string");
        addTestFromFile("MYT-721 super(...) Argument Count Checked",
                        errorPath + "myt721SuperConstructorWrongCount.mt",
                        TestType::ERROR_EXPECTED,
                        "constructor of class 'Base' with 2 argument(s)");
        addTestFromFile("MYT-721 this(...) Argument Checked",
                        errorPath + "myt721ThisConstructorWrongArg.mt",
                        TestType::ERROR_EXPECTED,
                        "Constructor parameter 1 expects int but got string");
        addTestFromFile("MYT-721 super.m(...) Argument Checked",
                        errorPath + "myt721SuperMethodWrongArg.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'twice' parameter 1 expects int but got string");
        addTestFromFile("MYT-721 Own Method Argument Checked Without this",
                        errorPath + "myt721OwnMethodWrongArg.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'twice' parameter 1 expects int but got string");

        // The chosen constructor and overload survive the .mtc form.
        addMtcRoundTripTest("MYT-721 Most Specific Constructor Runs (.mtc)", passPath + "myt721ConstructorChoice.mt");
        addMtcRoundTripTest("MYT-721 super(...), this(...) And super.m(...) (.mtc)", passPath + "myt721SuperAndThis.mt");

        addOutputVerificationTest("MYT-721 Free Overloads With Different Return Types",
                        passPath + "myt721FreeOverloadReturnTypes.mt");
        addMtcRoundTripTest("MYT-721 Free Overloads With Different Return Types (.mtc)",
                        passPath + "myt721FreeOverloadReturnTypes.mt");

        // An argument reaches a parameter through parent classes and interfaces.
        addOutputVerificationTest("Argument Through Parent Interfaces",
                        passPath + "argumentThroughParentInterfaces.mt");
        addMtcRoundTripTest("Argument Through Parent Interfaces MTC",
                        passPath + "argumentThroughParentInterfaces.mt");
        addTestFromFile("Argument With Other Type Arguments",
                        errorPath + "argumentOtherTypeArguments.mt",
                        TestType::ERROR_EXPECTED,
                        "no matching overload for call to 'take'");

        addOutputVerificationTest("JIT Call Of Another Overload",
                        passPath + "jitCallOfOtherOverload.mt");

        addOutputVerificationTest("Primitive Argument For A Nullable Box",
                        passPath + "primitiveForNullableBox.mt");

        // === MYT-744: lambdas and generic functions choose their overload ===
        addOutputVerificationTest("MYT-744 Lambda Chooses An Overload",
                        passPath + "lambdaOverloads.mt");
        addMtcRoundTripTest("MYT-744 Lambda Chooses An Overload (.mtc)",
                        passPath + "lambdaOverloads.mt");
        addOutputVerificationTest("MYT-744 Choice Among Generic Functions",
                        passPath + "genericFunctionChoice.mt");
        addMtcRoundTripTest("MYT-744 Choice Among Generic Functions (.mtc)",
                        passPath + "genericFunctionChoice.mt");
        addTestFromFile("MYT-744 Lambda Fits Two Overloads",
                        errorPath + "lambdaOverloadAmbiguous.mt",
                        TestType::ERROR_EXPECTED,
                        "ambiguous call to 'go'");
        addTestFromFile("MYT-744 Lambda Fits Two Constructors",
                        errorPath + "lambdaConstructorAmbiguous.mt",
                        TestType::ERROR_EXPECTED,
                        "ambiguous call to 'Runner'");
        addTestFromFile("MYT-744 Lambda Fits No Constructor",
                        errorPath + "lambdaOverloadNone.mt",
                        TestType::ERROR_EXPECTED,
                        "no matching overload for call to 'Runner'");
        addTestFromFile("MYT-744 Explicit Type Argument Of An Overload",
                        errorPath + "genericOverloadTypeArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "Function 'show' parameter 1 expects Box<Box<Int>> but got Box<Int>");

        addOutputVerificationTest("Overloaded Method Result Types",
                        passPath + "overloadResultTypes.mt");
        addMtcRoundTripTest("Overloaded Method Result Types (.mtc)",
                        passPath + "overloadResultTypes.mt");
        addTestFromFile("Overloaded Method Nullable Result",
                        errorPath + "overloadResultNullable.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign nullable");

        // === ARRAY ARGUMENTS ===
        // A literal is built as the array type it is passed to; a variable has its type.
        for (const std::string fixture : {
                 "arrayLiteralOverloads", "arrayVariableOverloads", "genericElementArrayOverloads"})
        {
            addOutputVerificationTest(fixture, passPath + fixture + ".mt");
            addMtcRoundTripTest(fixture + " (.mtc)", passPath + fixture + ".mt");
        }
        addTestFromFile("Array Literal Fits No Overload",
                        errorPath + "arrayLiteralFitsNone.mt",
                        TestType::ERROR_EXPECTED,
                        "no matching overload for call to 'Canvas::draw'");
        addTestFromFile("Empty Array Literal Fits Two Overloads",
                        errorPath + "emptyArrayLiteralAmbiguous.mt",
                        TestType::ERROR_EXPECTED,
                        "ambiguous call to 'count'");
        addTestFromFile("Array Variable Fits No Overload",
                        errorPath + "arrayVariableFitsNone.mt",
                        TestType::ERROR_EXPECTED,
                        "no matching overload for call to 'kind'");

        // === NULLABLE TYPE PARAMETERS ===
        addOutputVerificationTest("Overloads With A Nullable Type Parameter",
                        passPath + "nullableTypeParameterOverloads.mt");
        addMtcRoundTripTest("Overloads With A Nullable Type Parameter (.mtc)",
                        passPath + "nullableTypeParameterOverloads.mt");

        // === MYT-750: THE METHOD A CALL IS COMPILED FOR ===
        for (const std::string fixture : {"ownTypeParameterBesideParents", "nullableArgumentChoosesOverload",
                                          "boxArgumentPrefersTypeParameter", "isClassOfArgument",
                                          "boundedArgumentFitsOverload", "ownEqualsBesideParents",
                                          "typeParameterOfCaller", "accessibleOverloads",
                                          "equalsObjectBesideOwnType", "staticOverloadOfTheCall",
                                          "privateOverloadOfGenericParent", "classNamedLikeTypeParameter",
                                          "overloadsTakingTheOwnClass", "nestedNullableOverloads",
                                          "typeParameterForNullableOne", "staticHidesNullableTwin",
                                          "staticOverloadsAlongChain", "boundsChooseOverload",
                                          "boundsChooseConstructor", "diamondChoosesConstructor",
                                          "targetChoosesOverload", "diamondNullOverloads"})
        {
            addOutputVerificationTest("MYT-750 " + fixture, passPath + fixture + ".mt");
            addMtcRoundTripTest("MYT-750 " + fixture + " (.mtc)", passPath + fixture + ".mt");
        }
        addTestFromFile("MYT-750 nullableDuplicateMethod", errorPath + "nullableDuplicateMethod.mt",
                        TestType::ERROR_EXPECTED, "'f(A)' has already been declared in class 'K'");
        addTestFromFile("MYT-749 nullableElementDuplicateMethod", errorPath + "nullableElementDuplicateMethod.mt",
                        TestType::ERROR_EXPECTED, "'f(A[])' has already been declared in class 'K'");
        addTestFromFile("MYT-749 nullableElementDuplicateFunction", errorPath + "nullableElementDuplicateFunction.mt",
                        TestType::ERROR_EXPECTED, "'f(A[][])' has already been declared");
        addTestFromFile("MYT-749 nullableDuplicateConstructor", errorPath + "nullableDuplicateConstructor.mt",
                        TestType::ERROR_EXPECTED, "'constructor(A)' has already been declared in class 'K'");
        addOutputVerificationTest("MYT-749 nullableTypeArgumentOverloads",
                        passPath + "nullableTypeArgumentOverloads.mt");
        addMtcRoundTripTest("MYT-749 nullableTypeArgumentOverloads (.mtc)",
                        passPath + "nullableTypeArgumentOverloads.mt");
        for (const auto& [fixture, message] : {
                 std::pair<std::string, std::string>{"nullableArgumentFitsNoOverload",
                     "argument 1 may be null, and no overload takes null there"},
                 {"nullableConstructorArgument", "argument 2 may be null, and no overload takes null there"},
                 {"privateOverloadOnly", "Cannot access private method 'open' of class 'Safe'"},
                 {"privateConstructorOverloadOnly", "Cannot access private constructor"},
                 {"ambiguousWithNarrowerThird", "2. put(Object,Apple,Apple)"},
                 {"ambiguousWithNarrowerFirst", "2. Bag::put(Apple,Object,Object)"},
                 {"ambiguousConstructorWithNarrowerThird", "ambiguous call to 'Bag'"},
                 {"unqualifiedStaticWrongCount", "Method 'Counter::next' expects 1 parameter(s) but got 0"},
                 {"staticHidesNullableTwin", "Cannot pass nullable value to non-nullable parameter 1 of 'Child::two'"},
                 {"staticTypeParameterTwins", "ambiguous call to 'Pair::f'"},
                 {"boundsLeaveNoFunction", "with arguments (int, int): Type argument 'Int' of 'f(T,int)' "
                     "does not satisfy 'T extends Animal'; Type argument 'Int' of 'f(T,float)' does not satisfy "
                     "'T extends Named'"},
                 {"boundsLeaveNoMethod", "no matching overload for call to 'K::m' with arguments (int, int): "
                     "Type argument 'Int' of 'm(T,int)' does not satisfy 'T extends Animal'"},
                 {"boundsLeaveNoConstructor", "no matching overload for call to 'Pair' with arguments (Rock, int): "
                     "Type argument 'Rock' of 'Pair(T,int)' does not satisfy 'T extends Animal'"},
                 {"diamondFitsNoConstructor", "no matching overload for call to 'K' with arguments (Rock, int): "
                     "Type parameter 'T' inferred as 'Rock' from arguments but expected type suggests 'Dog'."},
                 {"boundOfOnlyOverload", "Type argument 'Int' of method 'm' does not satisfy 'T extends Animal'"},
                 {"boundOfStaticTypeArgument",
                     "Type argument 'Rock' of function 'K::s' does not satisfy 'T extends Animal'"},
                 {"halfOfNullablePair", "must implement all abstract methods: read(Crate<Part>)"}})
        {
            addTestFromFile("MYT-750 " + fixture, errorPath + fixture + ".mt", TestType::ERROR_EXPECTED, message);
        }
    }
}
