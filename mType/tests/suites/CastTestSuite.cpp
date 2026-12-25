#include "CastTestSuite.hpp"

namespace tests::testSuite
{
    using namespace testFramework;

    void CastTestSuite::setupTests()
    {
        // === PRIMITIVE CASTING TESTS (11 tests) ===
        addOutputVerificationTest("Int to Float Cast",
                        passPath + "intToFloatCast.mt");
        addOutputVerificationTest("Float to Int Cast",
                        passPath + "floatToIntCast.mt");
        addOutputVerificationTest("Int to Bool Cast",
                        passPath + "intToBoolCast.mt");
        addOutputVerificationTest("Bool to Int Cast",
                        passPath + "boolToIntCast.mt");
        addOutputVerificationTest("Int to String Cast",
                        passPath + "intToStringCast.mt");
        addOutputVerificationTest("Float to String Cast",
                        passPath + "floatToStringCast.mt");
        addOutputVerificationTest("Bool to String Cast",
                        passPath + "boolToStringCast.mt");
        addOutputVerificationTest("String to Bool Cast",
                        passPath + "stringToBoolCast.mt");
        addOutputVerificationTest("Chained Primitive Casts",
                        passPath + "chainedPrimitiveCasts.mt");
        addOutputVerificationTest("Same Type Cast",
                        passPath + "sameTypeCast.mt");
        addOutputVerificationTest("Primitive Cast in Expression",
                        passPath + "primitiveCastInExpression.mt");

        // === OBJECT CASTING TESTS (13 tests) ===
        addOutputVerificationTest("Upcast to Parent Class",
                        passPath + "upcastToParent.mt");
        addOutputVerificationTest("Downcast to Child Class",
                        passPath + "downcastToChild.mt");
        addOutputVerificationTest("Cast to Sibling Class",
                        passPath + "castToSibling.mt");
        addOutputVerificationTest("Multi-level Inheritance Cast",
                        passPath + "multiLevelCast.mt");
        addOutputVerificationTest("Cast with Method Override",
                        passPath + "castWithOverride.mt");
        addOutputVerificationTest("Cast and Access Members",
                        passPath + "castAndAccessMembers.mt");
        addOutputVerificationTest("Cast in Assignment",
                        passPath + "castInAssignment.mt");
        addOutputVerificationTest("Cast in Method Call",
                        passPath + "castInMethodCall.mt");
        addOutputVerificationTest("Cast Return Value",
                        passPath + "castReturnValue.mt");
        addOutputVerificationTest("Polymorphic Cast",
                        passPath + "polymorphicCast.mt");
        addOutputVerificationTest("Same Class Cast",
                        passPath + "sameClassCast.mt");
        addOutputVerificationTest("Deep Inheritance Cast",
                        passPath + "deepInheritanceCast.mt");
        addOutputVerificationTest("Cast with Constructor",
                        passPath + "castWithConstructor.mt");

        // === INTERFACE CASTING TESTS (7 tests) ===
        addOutputVerificationTest("Cast to Interface",
                        passPath + "castToInterface.mt");
        addOutputVerificationTest("Interface to Class Cast",
                        passPath + "interfaceToClassCast.mt");
        addOutputVerificationTest("Multiple Interfaces Cast",
                        passPath + "multipleInterfacesCast.mt");
        addOutputVerificationTest("Interface Inheritance Cast",
                        passPath + "interfaceInheritanceCast.mt");
        addOutputVerificationTest("Cast Interface Method Call",
                        passPath + "castInterfaceMethodCall.mt");
        addOutputVerificationTest("Class Implements Multiple Cast",
                        passPath + "classImplementsMultipleCast.mt");
        addOutputVerificationTest("Interface to Wrong Class Cast",
                        passPath + "interfaceToWrongClassCast.mt");

        // === GENERIC CASTING TESTS (7 tests) ===
        addOutputVerificationTest("Generic Class Cast",
                        passPath + "genericClassCast.mt");
        addOutputVerificationTest("Generic Type Parameter Cast",
                        passPath + "genericTypeParameterCast.mt");
        addOutputVerificationTest("Nested Generic Cast",
                        passPath + "nestedGenericCast.mt");
        addOutputVerificationTest("Generic Array Cast",
                        passPath + "genericArrayCast.mt");
        addOutputVerificationTest("Generic Inheritance Cast",
                        passPath + "genericInheritanceCast.mt");
        addOutputVerificationTest("Generic Interface Cast",
                        passPath + "genericInterfaceCast.mt");
        // MYT-367: parameterized-interface cast now works via shared
        // matchInterfaceWalk that substitutes receiver bindings before
        // comparison (was raw-string-equal-only before the fix).
        addOutputVerificationTest("Generic Interface Cast Parameterized",
                        passPath + "genericInterfaceCastParameterized.mt");
        addOutputVerificationTest("Generic Interface Cast Multi-Arg",
                        passPath + "genericInterfaceCastMultiArg.mt");
        addOutputVerificationTest("Generic Interface Cast Inherited",
                        passPath + "genericInterfaceCastInherited.mt");
        addOutputVerificationTest("Generic Interface Cast Nested",
                        passPath + "genericInterfaceCastNested.mt");
        // REMOVED - genericWildcardCast.mt (mType doesn't support wildcard `?` in type syntax)

        // === COLLECTION CASTING TESTS (4 tests) ===
        addOutputVerificationTest("Array Element Cast",
                        passPath + "arrayElementCast.mt");
        // MYT-611: generic classes are invariant and class-target casts check
        // type arguments, so these two covariant casts (ArrayList<Dog> to
        // ArrayList<Animal>) moved from pass/ to error/.
        addTestFromFile("List Generic Cast Is Invariant",
                        errorPath + "listGenericCast.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot cast ArrayList<Dog> to ArrayList<Animal>");
        addTestFromFile("Map Generic Cast Is Invariant",
                        errorPath + "mapGenericCast.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot cast HashMap<Int, Dog> to HashMap<Int, Animal>");
        addOutputVerificationTest("Collection with Interface Cast",
                        passPath + "collectionInterfaceCast.mt");

        // === NULL HANDLING TESTS (5 tests) ===
        addOutputVerificationTest("Null to Object Cast",
                        passPath + "nullToObjectCast.mt");
        addOutputVerificationTest("Null to Interface Cast",
                        passPath + "nullToInterfaceCast.mt");
        addOutputVerificationTest("Null Cast Assignment",
                        passPath + "nullCastAssignment.mt");
        addOutputVerificationTest("Null Cast in Conditional",
                        passPath + "nullCastInConditional.mt");
        addTestFromFile("Null to Primitive Cast Error",
                        errorPath + "nullToPrimitiveCast.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot cast null to int");

        // === isClassOf TESTS (9 tests) ===
        addOutputVerificationTest("isClassOf Primitive Types",
                        passPath + "isClassOfPrimitive.mt");
        addOutputVerificationTest("isClassOf Parent Class",
                        passPath + "isClassOfParent.mt");
        addOutputVerificationTest("isClassOf Child Class",
                        passPath + "isClassOfChild.mt");
        addOutputVerificationTest("isClassOf Interface",
                        passPath + "isClassOfInterface.mt");
        addOutputVerificationTest("isClassOf Multiple Interfaces",
                        passPath + "isClassOfMultipleInterfaces.mt");
        addOutputVerificationTest("isClassOf Null Value",
                        passPath + "isClassOfNull.mt");
        addOutputVerificationTest("isClassOf in Conditional",
                        passPath + "isClassOfConditional.mt");
        addOutputVerificationTest("isClassOf with Generic",
                        passPath + "isClassOfGeneric.mt");
        addOutputVerificationTest("isClassOf Deep Hierarchy",
                        passPath + "isClassOfDeepHierarchy.mt");

        // === MYT-41: PARAMETERIZED isClassOf TESTS ===
        // Verify that isClassOf discriminates between different type arguments
        // on the same base class (Box<Int> vs Box<String>) and preserves the
        // existing type-erased raw-base fallback for backward compatibility.
        addOutputVerificationTest("isClassOf Generic Exact",
                        passPath + "isClassOfGenericExact.mt");
        addOutputVerificationTest("isClassOf Generic Raw Fallback",
                        passPath + "isClassOfGenericRawFallback.mt");
        addOutputVerificationTest("isClassOf Generic Nested",
                        passPath + "isClassOfGenericNested.mt");
        addOutputVerificationTest("isClassOf Generic Multi Param",
                        passPath + "isClassOfGenericMultiParam.mt");
        addOutputVerificationTest("isClassOf Generic Invariance",
                        passPath + "isClassOfGenericInvariance.mt");
        addOutputVerificationTest("isClassOf Generic Upcast",
                        passPath + "isClassOfGenericUpcast.mt");

        // === MYT-44: PARAMETERIZED INTERFACE isClassOf TESTS ===
        // Verify that parameterized interface targets discriminate by type
        // arguments (not just base interface name) and that the rebind-on-
        // recursion step correctly handles interface-on-interface inheritance
        // when parameter letters differ across the chain.
        addOutputVerificationTest("isClassOf Interface Param",
                        passPath + "isClassOfInterfaceParam.mt");
        addOutputVerificationTest("isClassOf Interface Param Raw Fallback",
                        passPath + "isClassOfInterfaceParamRawFallback.mt");
        addOutputVerificationTest("isClassOf Interface Param Invariance",
                        passPath + "isClassOfInterfaceParamInvariance.mt");
        addOutputVerificationTest("isClassOf Interface Param Constant Binding",
                        passPath + "isClassOfInterfaceParamConstantBinding.mt");
        addOutputVerificationTest("isClassOf Interface Param Inherited",
                        passPath + "isClassOfInterfaceParamInherited.mt");
        addOutputVerificationTest("isClassOf Interface Param Nested",
                        passPath + "isClassOfInterfaceParamNested.mt");

        // === MYT-41: TYPE-PARAMETER isClassOf TESTS ===
        // `obj isClassOf T` inside a generic method resolves T via the
        // receiver's runtime bindings before delegating to the normal
        // instanceof check.
        addOutputVerificationTest("isClassOf Type Param",
                        passPath + "isClassOfTypeParam.mt");
        addOutputVerificationTest("isClassOf Type Param Negative",
                        passPath + "isClassOfTypeParamNegative.mt");
        addOutputVerificationTest("isClassOf Type Param With Primitive",
                        passPath + "isClassOfTypeParamWithPrimitive.mt");

        // === INTEGRATION TESTS (5 tests) ===
        addOutputVerificationTest("Safe Downcast Pattern",
                        passPath + "safeDowncastPattern.mt");
        addOutputVerificationTest("Type Checking Before Cast",
                        passPath + "typeCheckBeforeCast.mt");
        addOutputVerificationTest("Polymorphic Collection Cast",
                        passPath + "polymorphicCollectionCast.mt");
        addOutputVerificationTest("Complex Type Hierarchy Cast",
                        passPath + "complexHierarchyCast.mt");
        // REMOVED - castWithNamespace.mt (mType doesn't support namespace keyword)

        // === ERROR TESTS ===
        addTestFromFile("Invalid Primitive to Object Cast",
                        errorPath + "primitiveToObjectCast.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Invalid Object to Primitive Cast",
                        errorPath + "objectToPrimitiveCast.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot cast MyClass to int");
        addTestFromFile("Incompatible Class Cast",
                        errorPath + "incompatibleClassCast.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Invalid Interface Cast",
                        errorPath + "invalidInterfaceCast.mt",
                        TestType::ERROR_EXPECTED);
        // MYT-611: this and the three fixtures pinned below used syntax mType
        // does not have (bare `import "x"`, `as`, `fn`, `let`), failed at
        // parse time and so passed without reaching a cast. Rewritten and
        // pinned to the cast error.
        addTestFromFile("Generic Type Mismatch Cast",
                        errorPath + "genericTypeMismatchCast.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot cast Box<Int> to Box<String>");
        // MYT-367: parameterized-interface cast with mismatched type arg
        // must still throw — guards the substitution fix against becoming
        // over-permissive.
        addTestFromFile("Generic Interface Cast Mismatch",
                        errorPath + "genericInterfaceCastMismatch.mt",
                        TestType::ERROR_EXPECTED);

        // === MYT-41: isClassOf ERROR TESTS ===
        // Note: a runtime "unbound type parameter" test is not included —
        // the compiler guard (see ExpressionCompiler::compileInstanceOf)
        // only emits INSTANCEOF_TYPEPARAM when the RHS name matches a
        // declared generic parameter of an enclosing class, and any
        // normally-constructed instance of such a class has its bindings
        // populated at `new Foo<T>(...)` time. The defensive error in
        // TypeExecutor::isInstanceOfBoundType is still there, but it isn't
        // reachable through ordinary mType source, so there's no user-facing
        // test for it.
        addTestFromFile("isClassOf Malformed Parameterized",
                        errorPath + "isClassOfMalformedParameterized.mt",
                        TestType::ERROR_EXPECTED);
        // MYT-228: method-level / free-function generic T is now reified at
        // runtime via per-frame typeArgBindings staged by BIND_TYPE_ARGS.
        // The MYT-218 compile-error stopgap is gone — these calls succeed.
        addOutputVerificationTest("isClassOf Method Type Param",
                        passPath + "isClassOfMethodTypeParam.mt");
        addOutputVerificationTest("isClassOf Method Type Param Inferred",
                        passPath + "isClassOfInferredTypeParam.mt");
        addOutputVerificationTest("isClassOf Method Type Param Forwarded",
                        passPath + "typeParamForwarded.mt");
        addOutputVerificationTest("isClassOf Method Type Param Forwarded Deep",
                        passPath + "typeParamForwardedDeep.mt");
        addOutputVerificationTest("isClassOf Method Type Param Forwarded From Class",
                        passPath + "typeParamForwardedFromClass.mt");
        addOutputVerificationTest("isClassOf Method Type Param Inside Generic Class",
                        passPath + "typeParamMethodInsideGenericClass.mt");
        addOutputVerificationTest("isClassOf Method Type Param Plain Class",
                        passPath + "genericMethodOnPlainClass.mt");
        addOutputVerificationTest("Cast Method Type Param",
                        passPath + "castMethodTypeParam.mt");
        addOutputVerificationTest("Cast Method Type Param Hierarchy",
                        passPath + "castMethodTypeParamHierarchy.mt");
        addOutputVerificationTest("Method Type Param Hot Loop (JIT warmup)",
                        passPath + "methodTypeParamHotLoop.mt");

        // === MYT-220: NULL CAST SAFETY ===
        // (T?) cast syntax is unsupported; (T)null cannot be assigned to a
        // non-nullable target; (T)null assigned to a T? target is allowed.
        addTestFromFile("Nullable Cast Syntax Rejected",
                        errorPath + "nullableCastSyntax_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Cast Null To NonNullable Rejected",
                        errorPath + "castNullToNonNullable_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Cast Null To NonNullable Argument Rejected",
                        errorPath + "castNullToNonNullableArg_error.mt",
                        TestType::ERROR_EXPECTED);
        addOutputVerificationTest("Cast Null To Nullable Allowed",
                        passPath + "castNullToNullable_pass.mt");
        addOutputVerificationTest("Paren Ternary Not Misparsed As Cast",
                        passPath + "parenTernaryNotCast_pass.mt");
        // MYT-605: `(name)` is a cast only when an operand follows the `)`.
        addOutputVerificationTest("MYT-605 Parenthesized Name Is Not A Cast",
                        passPath + "myt605ParenIdentNotCast.mt");
        addOutputVerificationTest("MYT-605 Real Casts Still Parse",
                        passPath + "myt605RealCastsStillParse.mt");

        // ====================================
        // NEW EDGE CASE TESTS (70 tests)
        // ====================================

        // === PRIMITIVE EDGE CASES ===
        addOutputVerificationTest("Cast Primitive Overflow",
                        passPath + "castPrimitiveOverflow_pass.mt");
        addOutputVerificationTest("Cast Primitive Underflow",
                        passPath + "castPrimitiveUnderflow_pass.mt");
        // REMOVED - castNaNToInt_pass.mt (mType doesn't support NaN - division by zero throws error)
        // REMOVED - castInfinityToInt_pass.mt (mType doesn't support Infinity)
        addOutputVerificationTest("Cast Negative Zero",
                        passPath + "castNegativeZero_pass.mt");
        addTestFromFile("Cast String to Int Invalid",
                        errorPath + "castStringToIntInvalid_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Cast String to Float Invalid",
                        errorPath + "castStringToFloatInvalid_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Cast Empty String to Numeric",
                        errorPath + "castEmptyStringToNumeric_error.mt",
                        TestType::ERROR_EXPECTED);

        // === NULLABLE TYPE CASTING (7 tests) ===
        addTestFromFile("Cast Nullable Int to Non-Null",
                        errorPath + "castNullableIntToNonNull_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Cast Nullable Object to Primitive",
                        errorPath + "castNullableObjectToPrimitive_error.mt",
                        TestType::ERROR_EXPECTED);
        addOutputVerificationTest("Cast Nullable Generic",
                        passPath + "castNullableGeneric_pass.mt");
        addOutputVerificationTest("Cast Chained Null Propagation",
                        passPath + "castChainedNullPropagation_pass.mt");
        addOutputVerificationTest("Cast Null in Complex Expression",
                        passPath + "castNullInComplexExpr_pass.mt");
        addOutputVerificationTest("Cast Null in Ternary",
                        passPath + "castNullInTernary_pass.mt");
        addOutputVerificationTest("Cast Null Coalescing",
                        passPath + "castNullCoalescing_pass.mt");

        // === ARRAY EDGE CASES (9 tests) ===
        addTestFromFile("Cast Array Covariance",
                        errorPath + "castArrayCovariance_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Cast Array Parent to Child",
                        errorPath + "castArrayParentToChild_error.mt",
                        TestType::ERROR_EXPECTED);
        addOutputVerificationTest("Cast Array Interface to Implementation",
                        passPath + "castArrayInterfaceToImpl_pass.mt");
        addOutputVerificationTest("Cast Array With Null Elements",
                        passPath + "castArrayWithNullElements_pass.mt");
        addOutputVerificationTest("Cast Sparse Array",
                        passPath + "castSparseArray_pass.mt");
        addTestFromFile("Cast Generic Array Types",
                        errorPath + "castGenericArrayTypes_error.mt",
                        TestType::ERROR_EXPECTED);

        // === GENERIC TYPE CASTING ===
        // MYT-630: fixtures that used syntax mType does not have (variance and
        // wildcard types, `&` bounds, raw types, `as`) were deleted; the
        // ideas are covered by the variance*/erasure* generics fixtures and
        // the invariance errors below.
        addOutputVerificationTest("Cast To A Type Of The Generic Function's Own Parameter",
                        passPath + "castGenericMethodInference_pass.mt");
        addTestFromFile("Cast Bounded Generics Lower",
                        errorPath + "castBoundedGenericsLower_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot cast Container<Animal> to Container<Dog>");
        addTestFromFile("Cast Invariant Generic",
                        errorPath + "castInvariantGeneric_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot cast Container<Dog> to Container<Animal>");
        addOutputVerificationTest("Cast Nested Generic Double",
                        passPath + "castNestedGenericDouble_pass.mt");
        addOutputVerificationTest("Cast Nested Generic Triple",
                        passPath + "castNestedGenericTriple_pass.mt");

        // === INTERFACE CASTING ===
        addOutputVerificationTest("Cast Diamond Problem",
                        passPath + "castDiamondProblem_pass.mt");
        addOutputVerificationTest("Cast Multiple Interface Same Method",
                        passPath + "castMultipleInterfaceSameMethod_pass.mt");
        addOutputVerificationTest("Cast Interface Default Method",
                        passPath + "castInterfaceDefaultMethod_pass.mt");
        addOutputVerificationTest("Cast Marker Interface",
                        passPath + "castMarkerInterface_pass.mt");
        addOutputVerificationTest("Cast Empty Interface",
                        passPath + "castEmptyInterface_pass.mt");
        addTestFromFile("Cast Interface Cross Partial",
                        errorPath + "castInterfaceCrossPartial_error.mt",
                        TestType::ERROR_EXPECTED);

        // === CLASS HIERARCHY CASTING (10 tests) ===
        addOutputVerificationTest("Cast Abstract Class",
                        passPath + "castAbstractClass_pass.mt");
        addOutputVerificationTest("Cast Abstract to Concrete",
                        passPath + "castAbstractToConcrete_pass.mt");
        addOutputVerificationTest("Cast Abstract Generic",
                        passPath + "castAbstractGeneric_pass.mt");
        addOutputVerificationTest("Cast Final Class",
                        passPath + "castFinalClass_pass.mt");
        addOutputVerificationTest("Cast Runtime Type Check",
                        passPath + "castRuntimeTypeCheck_pass.mt");
        addTestFromFile("Cast Sibling Runtime",
                        errorPath + "castSiblingRuntime_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot cast ChildA to ChildB");
        addOutputVerificationTest("Cast Deep Hierarchy Upcast",
                        passPath + "castDeepHierarchyUpcast_pass.mt");
        addOutputVerificationTest("Cast Deep Hierarchy Downcast",
                        passPath + "castDeepHierarchyDowncast_pass.mt");
        addOutputVerificationTest("Cast Constructor Chaining",
                        passPath + "castConstructorChaining_pass.mt");
        addOutputVerificationTest("Cast Covariant Return",
                        passPath + "castCovariantReturn_pass.mt");

        // === COMPLEX EXPRESSION CASTING (7 tests) ===
        addOutputVerificationTest("Cast in If Condition",
                        passPath + "castInIfCondition_pass.mt");
        addOutputVerificationTest("Cast in While Condition",
                        passPath + "castInWhileCondition_pass.mt");
        addOutputVerificationTest("Cast in For Loop",
                        passPath + "castInForLoop_pass.mt");
        addOutputVerificationTest("Cast in Switch Expression",
                        passPath + "castInSwitchExpr_pass.mt");
        addOutputVerificationTest("Cast in Binary Operator",
                        passPath + "castInBinaryOperator_pass.mt");
        addOutputVerificationTest("Cast with InstanceOf",
                        passPath + "castWithInstanceOf_pass.mt");
        addOutputVerificationTest("Cast in Lambda Body",
                        passPath + "castInLambdaBody_pass.mt");

        // === NAMESPACE & IMPORT CASTING ===
        // Note: Namespace tests removed - mType doesn't support namespace keyword
        // The following tests were deleted as they use unsupported features:
        // - castFullyQualifiedType_pass.mt (namespace syntax)
        // - castNamespaceCollision_pass.mt (namespace syntax)
        // - castImportedType_pass.mt (namespace syntax)
        // - castCrossModule_pass.mt (namespace syntax)

        // === MEMORY & PERFORMANCE (3 tests) ===
        addOutputVerificationTest("Cast Large Object Graph",
                        passPath + "castLargeObjectGraph_pass.mt");
        addOutputVerificationTest("Cast Circular References",
                        passPath + "castCircularReferences_pass.mt");
        addOutputVerificationTest("Cast Many Objects",
                        passPath + "castManyObjects_pass.mt");

        // === ERROR HANDLING (3 tests) ===
        addTestFromFile("Cast Error Message",
                        errorPath + "castErrorMessage_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Cast Runtime Validation",
                        errorPath + "castRuntimeValidation_error.mt",
                        TestType::ERROR_EXPECTED);
        addOutputVerificationTest("Cast in Try Catch",
                        passPath + "castInTryCatch_pass.mt");

        // === EDGE CASE TESTS - identity / null / ternary-in-interpolation / unrelated ===
        addOutputVerificationTest("Cast Self No Op",
                        passPath + "castSelfNoOp.mt");
        addOutputVerificationTest("Cast Null To Reference",
                        passPath + "castNullToReference.mt");
        addOutputVerificationTest("Cast Inside Ternary Inside Interpolation",
                        passPath + "castInsideTernaryInsideInterpolation.mt");

        addTestFromFile("Downcast Unrelated Types Error",
                        errorPath + "downcastUnrelatedTypes.mt",
                        TestType::ERROR_EXPECTED);

        // === MYT-600: type parameters bound to array types at run time ===
        addOutputVerificationTest("MYT-600 IsClassOf T With Array Type Arg",
                        passPath + "myt600IsClassOfArrayTypeParam.mt");
        addOutputVerificationTest("MYT-600 IsClassOf T With Array Type Arg HotLoop",
                        passPath + "myt600IsClassOfArrayTypeParamHotLoop.mt");
        addOutputVerificationTest("MYT-600 Cast To T With Array Type Arg",
                        passPath + "myt600CastArrayTypeParam.mt");
        addTestFromFile("MYT-600 Cast To T With Wrong Array Type Arg",
                        errorPath + "myt600CastArrayTypeParamMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot cast Num[] to Tag[]");

        // === MYT-601: type parameters in JIT-compiled generic callees ===
        // MYT-608: a cast error now carries its message (these fixtures load no
        // exception classes, so it is a plain runtime error). Before MYT-601
        // they either finished or failed with "Invalid binary operation".
        addOutputVerificationTest("MYT-601 IsClassOf T In Free Generic Function HotLoop",
                        passPath + "myt601IsClassOfFreeFnTypeParamHotLoop.mt");
        addOutputVerificationTest("MYT-601 Cast To T In Free Generic Function HotLoop",
                        passPath + "myt601CastFreeFnTypeParamHotLoop.mt");
        addOutputVerificationTest("MYT-601 Generic And Type-Param Callees Not Inlined",
                        passPath + "myt601JitInlinedGenericCallee.mt");
        addOutputVerificationTest("MYT-601 Failed Cast To T In JIT Code Is Catchable",
                        passPath + "myt601JitCastTypeParamCaught.mt");
        addTestFromFile("MYT-601 Failed Cast To T In JIT Code Throws",
                        errorPath + "myt601CastFreeFnTypeParamMismatchHotLoop.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot cast Tag to Num");
        addTestFromFile("MYT-601 Failed Cast Stops Compiled Caller Function",
                        errorPath + "myt601CastFailsInsideCompiledCaller.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot cast Tag to Num");
        addTestFromFile("MYT-601 Failed Class-Level T Cast Stops Compiled Caller",
                        errorPath + "myt601CastFailsInsideCompiledMethodCaller.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot cast Tag to Num");

        // === MYT-606: array literals carry their element type ===
        addOutputVerificationTest("MYT-606 Literal Array Casts Back And Answers isClassOf T",
                        passPath + "myt606LiteralCastBack.mt");

        // === MYT-608: cast failures are ClassCastException instances ===
        addOutputVerificationTest("MYT-608 Failed Cast Is A Catchable ClassCastException",
                        passPath + "myt608CastErrorIsClassCastException.mt");
        addTestFromFile("MYT-608 Uncaught Cast Error Shows Its Message",
                        errorPath + "myt608UncaughtCastShowsMessage.mt",
                        TestType::ERROR_EXPECTED,
                        "ClassCastException: Cannot cast Cat to Dog");

        // === MYT-608 / MYT-610: JIT casts and isClassOf are the interpreter's ===
        addOutputVerificationTest("MYT-610 Compiled isClassOf And Cast Against Interfaces",
                        passPath + "myt610InstanceofInterfaceHotJit.mt");
        addOutputVerificationTest("MYT-608 Compiled Failing Cast Is Caught",
                        passPath + "myt608JitCastFailCaughtHotLoop.mt");
        addTestFromFile("MYT-608 Compiled Failing Cast Stops The Script",
                        errorPath + "myt608JitCastObjectMismatchHotLoop.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot cast Cat to Dog");
        addOutputVerificationTest("MYT-608 Compiled Primitive Casts Convert",
                        passPath + "myt608JitPrimitiveCastsHotLoop.mt");

        // === MYT-610: a parenthesized name is a cast only around a whole type ===
        addOutputVerificationTest("MYT-610 Uppercase Parenthesized Expressions Are Not Casts",
                        passPath + "myt610ParenUppercaseNotCast.mt");
        addOutputVerificationTest("MYT-610 Generic, Array And Primitive Casts Still Parse",
                        passPath + "myt610RealCastsStillParse.mt");
        addTestFromFile("MYT-610 Cast With Unclosed Bracket Reports The Bad Type",
                        errorPath + "myt610CastUnclosedBracket.mt",
                        TestType::ERROR_EXPECTED,
                        "Expected token type");

        // === MYT-611: a cast fails when the object provably is not the target ===
        addTestFromFile("MYT-611 Cast Parent Instance To Child",
                        errorPath + "myt611CastParentToChild.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot cast Parent to Child");
        addOutputVerificationTest("MYT-611 JIT Cast Parent Instance To Child Caught",
                        passPath + "myt611CastParentToChildCaughtHotLoop.mt");
        addTestFromFile("MYT-611 Cast Checks Type Arguments",
                        errorPath + "myt611CastGenericArgMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot cast Box<Tag> to Box<Num>");
        addOutputVerificationTest("MYT-611 JIT Cast Checks Type Arguments",
                        passPath + "myt611CastGenericArgMismatchCaughtHotLoop.mt");
        addOutputVerificationTest("MYT-611 Parameterized Cast Through Supertypes",
                        passPath + "myt611CastGenericViaSupertype.mt");
        addOutputVerificationTest("MYT-611 Unknown Type Arguments Fall Back To The Class",
                        passPath + "myt611CastUnknownTypeArguments.mt");

        // === MYT-611: a cast to a primitive unwraps a box held in an Object ===
        addOutputVerificationTest("MYT-611 Cast Object Box To Primitive",
                        passPath + "myt611CastObjectBoxToPrimitive.mt");
        addOutputVerificationTest("MYT-611 JIT Cast Object Int Box To Int",
                        passPath + "myt611CastObjectIntBoxToIntHotLoop.mt");
        addTestFromFile("MYT-611 Cast Non-Box Object To Int",
                        errorPath + "myt611CastNonBoxObjectToInt.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot cast Dog to int");
        addTestFromFile("MYT-611 Cast Float Box To Int",
                        errorPath + "myt611CastFloatBoxToInt.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot cast Float to int");

        // === (string) null fails like the other primitives ===
        addOutputVerificationTest("Cast Null To string Throws, Hot",
                        passPath + "castNullToStringThrows.mt");
        addTestFromFile("Cast Null To string",
                        errorPath + "castNullToString.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot cast null to string");

        // === MYT-741: a cast reads its type parameters like isClassOf ===
        addOutputVerificationTest("MYT-741 Cast With Open Type Arguments",
                        passPath + "castOpenArguments.mt");
        addMtcRoundTripTest("MYT-741 Cast With Open Type Arguments (.mtc)",
                        passPath + "castOpenArguments.mt");
        addOutputVerificationTest("MYT-741 Cast With Open Type Arguments, Hot",
                        passPath + "castOpenArgumentsHotLoop.mt");
        addOutputVerificationTest("MYT-741 Cast To A Parameter Named Like A Class",
                        passPath + "castParameterNamedLikeClass.mt");
        addOutputVerificationTest("MYT-741 Cast To A Promise Type Argument",
                        passPath + "castPromiseArgument.mt");
        addOutputVerificationTest("MYT-741 Cast To An Unbound Parameter",
                        passPath + "castUnboundParameter.mt");
        addOutputVerificationTest("MYT-752 Cast To An Unbound Parameter Named Like A Class",
                        passPath + "castUnboundNamedLikeClass.mt");
        addMtcRoundTripTest("MYT-752 Cast To An Unbound Parameter Named Like A Class (.mtc)",
                        passPath + "castUnboundNamedLikeClass.mt");
        addOutputVerificationTest("MYT-741 Cast To The Parameter Of The Running Code",
                        passPath + "castParameterOfRunningCode.mt");
        addOutputVerificationTest("MYT-741 Cast To An Array Is An Array",
                        passPath + "castToArrayStaticType.mt");
        addTestFromFile("MYT-741 Cast Mismatch In A Written Argument",
                        errorPath + "castOpenArgumentMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot cast Pair<Apple, Apple> to Pair<Pear, Apple>");
        addTestFromFile("MYT-741 Cast Mismatch In An Open Array",
                        errorPath + "castOpenArrayMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot cast Apple[] to Pear[]");

        // === (Int) null is null, as (Pet) null ===
        addOutputVerificationTest("Cast Null To A Box Class",
                        passPath + "castNullToBoxClass.mt");
        addMtcRoundTripTest("Cast Null To A Box Class (.mtc)",
                        passPath + "castNullToBoxClass.mt");

        // === A box class is a class like any other ===
        addOutputVerificationTest("Cast Of A Box To Another Box Class",
                        passPath + "castBoxToOtherBox.mt");
        addMtcRoundTripTest("Cast Of A Box To Another Box Class (.mtc)",
                        passPath + "castBoxToOtherBox.mt");

        // === isClassOf before the `?` of a conditional ===
        addOutputVerificationTest("isClassOf In A Conditional Expression",
                        passPath + "isClassOfInTernary.mt");
        addMtcRoundTripTest("isClassOf In A Conditional Expression (.mtc)",
                        passPath + "isClassOfInTernary.mt");
        addTestFromFile("isClassOf A Nullable Primitive",
                        errorPath + "isClassOfNullablePrimitive.mt",
                        TestType::ERROR_EXPECTED,
                        "Primitive types cannot be nullable");

        // === MYT-744: a cast names the interface of a lambda ===
        addOutputVerificationTest("MYT-744 Cast Of A Lambda",
                        passPath + "castLambda.mt");
        addMtcRoundTripTest("MYT-744 Cast Of A Lambda (.mtc)",
                        passPath + "castLambda.mt");
        addTestFromFile("MYT-744 Cast Of A Lambda To A Class",
                        errorPath + "castLambdaToClass.mt",
                        TestType::ERROR_EXPECTED,
                        "A lambda needs a functional interface, but 'Zed' is a class");
        addTestFromFile("MYT-744 Cast Of A Lambda To A Primitive",
                        errorPath + "castLambdaToPrimitive.mt",
                        TestType::ERROR_EXPECTED,
                        "A lambda needs a functional interface, but 'int' is a primitive type");
        addTestFromFile("MYT-744 Cast Of A Lambda With Another Parameter Count",
                        errorPath + "castLambdaParameterCount.mt",
                        TestType::ERROR_EXPECTED,
                        "Lambda parameter count mismatch for interface 'Num'");
    }
}
