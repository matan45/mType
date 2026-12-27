#include "ArrayTestSuite.hpp"
#include <string>
#include <utility>
#include <vector>

namespace tests::testSuite
{
    using namespace testFramework;

    void ArrayTestSuite::setupTests()
    {
        // Add pass tests
        addOutputVerificationTest("Basic Array Declaration",
                                  passPath + "basicArrayDeclaration.mt");

        addOutputVerificationTest("Multi-dimensional Arrays",
                                  passPath + "multidimensionalArrays.mt");

        addOutputVerificationTest("Array as Parameter",
                                  passPath + "arrayAsParameter.mt");

        addOutputVerificationTest("Array as Data Member",
                                  passPath + "arrayAsDataMember.mt");

        addOutputVerificationTest("Generic Arrays",
                                  passPath + "genericArrays.mt");

        // Add new comprehensive tests
        addOutputVerificationTest("Array Pooling and Memory Management",
                                  passPath + "arrayPoolingAndMemory.mt");

        addOutputVerificationTest("Performance Characteristics",
                                  passPath + "performanceCharacteristics.mt");

        addOutputVerificationTest("Collection Interoperability",
                                  passPath + "collectionInteroperability.mt");

        addOutputVerificationTest("Multi-dimensional Edge Cases",
                                  passPath + "multiDimensionalEdgeCases.mt");

        addOutputVerificationTest("LinkedList Comprehensive",
                                  passPath + "linkedListComprehensive.mt");

        // Add array literal tests
        addOutputVerificationTest("Array Literals Basic",
                                  passPath + "arrayLiteralsBasic.mt");

        addOutputVerificationTest("Array Literals with Objects",
                                  passPath + "arrayLiteralsObjects.mt");

        addOutputVerificationTest("Array Literals Multi-dimensional",
                                  passPath + "arrayLiteralsMultiDimensional.mt");

        addOutputVerificationTest("Array Literals 4D",
                                  passPath + "arrayLiterals4D.mt");

        addOutputVerificationTest("N-Dimensional Arrays",
                                  passPath + "nDimensionalArrays.mt");

        addOutputVerificationTest("Compound Index Assignment",
                                  passPath + "compoundIndexAssignment.mt");

        // Phase 6: large arrays (the names say SoA: object arrays of 16 or more
        // were stored by field until MYT-655; every size is plain storage now)
        addOutputVerificationTest("SIMD Primitive Arrays (int/float/bool) - 1D, 2D, 3D",
                                  passPath + "simdPrimitiveArrays.mt");

        addOutputVerificationTest("SIMD String Arrays (StringPool) - 1D, 2D, 3D",
                                  passPath + "simdStringArrays.mt");

        addOutputVerificationTest("SoA Object Arrays (Structure-of-Arrays) - 1D, 2D, 3D",
                                  passPath + "soaObjectArrays.mt");

        addOutputVerificationTest("Object Array Element Alias Write",
                                  passPath + "arrayElementAliasWrite.mt");

        addOutputVerificationTest("Generic Arrays with SIMD/SoA Optimization",
                                  passPath + "genericArraysOptimized.mt");

        addOutputVerificationTest("Comprehensive Optimization Verification",
                                  passPath + "optimizationVerification.mt");

        // Phase 7: SIMD-Accelerated Array Operations
        addOutputVerificationTest("SIMD Array Operations (Arithmetic, Reduction, Utility)",
                                  passPath + "arrayOperationsSIMD.mt");

        addOutputVerificationTest("Array Operations Comprehensive (Edge Cases, Chains, Mixed)",
                                  passPath + "arrayOperationsComprehensive.mt");

        // Phase 4: Box Type Arrays with SIMD/SoA Optimization
        addOutputVerificationTest("Int[] Box Arrays with SIMD",
                                  passPath + "intBoxSIMD.mt");

        addOutputVerificationTest("Int[] SoA Storage with SIMD (100 elements)",
                                  passPath + "intBoxSoASIMD.mt");

        addOutputVerificationTest("Float[] Box Arrays with SIMD",
                                  passPath + "floatBoxSIMD.mt");

        // === NULL & SPECIAL VALUES TESTS ===
        // Tests for null elements, special float values, boundary conditions, and defaults

        addOutputVerificationTest("Array Null Element Assignment",
                                  passPath + "arrayNullElementAssignment.mt");
        addOutputVerificationTest("Array Null in SIMD",
                                  passPath + "arrayNullInSIMD.mt");
        addOutputVerificationTest("Array Float Special Values",
                                  passPath + "arrayFloatSpecialValues.mt");
        addOutputVerificationTest("Array Integer Boundaries",
                                  passPath + "arrayIntegerBoundaries.mt");
        addOutputVerificationTest("Array Zero Length",
                                  passPath + "arrayZeroLength.mt");
        addOutputVerificationTest("Array Single Element",
                                  passPath + "arraySingleElement.mt");
        addOutputVerificationTest("Array Default Values",
                                  passPath + "arrayDefaultValues.mt");

        // === ARRAY OPERATIONS TESTS ===
        // Tests for array manipulation operations

        addOutputVerificationTest("Array Deep Copy",
                                  passPath + "arrayDeepCopy.mt");
        addOutputVerificationTest("Array Slicing",
                                  passPath + "arraySlicing.mt");
        addOutputVerificationTest("Array Concatenation",
                                  passPath + "arrayConcatenation.mt");
        addOutputVerificationTest("Array Equality",
                                  passPath + "arrayEquality.mt");
        addOutputVerificationTest("Array Linear Search",
                                  passPath + "arrayLinearSearch.mt");
        addOutputVerificationTest("Array Binary Search",
                                  passPath + "arrayBinarySearch.mt");
        addOutputVerificationTest("Array Sorting Custom",
                                  passPath + "arraySortingCustom.mt");
        addOutputVerificationTest("Array Map",
                                  passPath + "arrayMap.mt");
        addOutputVerificationTest("Array Filter",
                                  passPath + "arrayFilter.mt");
        addOutputVerificationTest("Array Reduce",
                                  passPath + "arrayReduce.mt");
        addOutputVerificationTest("Array Contains",
                                  passPath + "arrayContains.mt");
        addOutputVerificationTest("Array Last Index Of",
                                  passPath + "arrayLastIndexOf.mt");

        // === TYPE SYSTEM TESTS ===
        // Tests for type covariance, casting, and polymorphism

        addOutputVerificationTest("Array Covariance",
                                  passPath + "arrayCovariance.mt");
        addOutputVerificationTest("Array Type Casting",
                                  passPath + "arrayTypeCasting.mt");
        addOutputVerificationTest("Array Generic Variance",
                                  passPath + "arrayGenericVariance.mt");
        addOutputVerificationTest("Array Return Values",
                                  passPath + "arrayReturnValues.mt");
        addOutputVerificationTest("Array Return Inference",
                                  passPath + "arrayReturnInference.mt");
        addOutputVerificationTest("Array Interface Types",
                                  passPath + "arrayInterfaceTypes.mt");
        addOutputVerificationTest("Array Polymorphic Access",
                                  passPath + "arrayPolymorphicAccess.mt");

        // === MEMORY & LIFECYCLE TESTS ===
        // Tests for memory management, resizing, and cleanup

        addOutputVerificationTest("Array Dynamic Resize",
                                  passPath + "arrayDynamicResize.mt");
        addOutputVerificationTest("Array Memory Realloc",
                                  passPath + "arrayMemoryRealloc.mt");
        addOutputVerificationTest("Array Circular Ref",
                                  passPath + "arrayCircularRef.mt");
        addOutputVerificationTest("Array Garbage Collection",
                                  passPath + "arrayGarbageCollection.mt");
        addOutputVerificationTest("Array Copy On Write",
                                  passPath + "arrayCopyOnWrite.mt");
        addOutputVerificationTest("Array Memory Leak",
                                  passPath + "arrayMemoryLeak.mt");
        addOutputVerificationTest("Array Exception Cleanup",
                                  passPath + "arrayExceptionCleanup.mt");
        addOutputVerificationTest("Array Optimization Transition",
                                  passPath + "arrayOptimizationTransition.mt");

        // === ITERATION & ACCESS TESTS ===
        // Tests for iteration patterns and index access

        addOutputVerificationTest("Array Computed Indices",
                                  passPath + "arrayComputedIndices.mt");
        addOutputVerificationTest("Array Aliasing",
                                  passPath + "arrayAliasing.mt");
        addOutputVerificationTest("Array Multiple References",
                                  passPath + "arrayMultipleReferences.mt");
        addOutputVerificationTest("Array Nested Iteration",
                                  passPath + "arrayNestedIteration.mt");
        addOutputVerificationTest("Array Early Termination",
                                  passPath + "arrayEarlyTermination.mt");

        // === LANGUAGE INTEGRATION TESTS ===
        // Tests for integration with language features

        addOutputVerificationTest("Array In Closure",
                                  passPath + "arrayInClosure.mt");
        addOutputVerificationTest("Array Lambda Operations",
                                  passPath + "arrayLambdaOperations.mt");
        addOutputVerificationTest("Array Try Catch",
                                  passPath + "arrayTryCatch.mt");
        addOutputVerificationTest("Array Async Operations",
                                  passPath + "arrayAsyncOperations.mt");
        addOutputVerificationTest("Array Promise Array",
                                  passPath + "arrayPromiseArray.mt");
        addOutputVerificationTest("Array Imported",
                                  passPath + "arrayImported.mt");
        addOutputVerificationTest("Array Constant",
                                  passPath + "arrayConstant.mt");
        addOutputVerificationTest("Array In Finally",
                                  passPath + "arrayInFinally.mt");
        addOutputVerificationTest("Array Lambda Capture",
                                  passPath + "arrayLambdaCapture.mt");
        addOutputVerificationTest("Array Nested Lambda",
                                  passPath + "arrayNestedLambda.mt");

        // === EDGE CASES TESTS ===
        // Tests for edge cases and corner scenarios

        addOutputVerificationTest("Array Large Literal",
                                  passPath + "arrayLargeLiteral.mt");
        addOutputVerificationTest("Array Mixed Depth Literal",
                                  passPath + "arrayMixedDepthLiteral.mt");
        addOutputVerificationTest("Array Literal Side Effects",
                                  passPath + "arrayLiteralSideEffects.mt");
        addOutputVerificationTest("Array Jagged Mixed Dim",
                                  passPath + "arrayJaggedMixedDim.mt");
        addOutputVerificationTest("Array Ternary Operator",
                                  passPath + "arrayTernaryOperator.mt");
        addOutputVerificationTest("Array Default Parameter",
                                  passPath + "arrayDefaultParameter.mt");
        addOutputVerificationTest("Array Partial Init",
                                  passPath + "arrayPartialInit.mt");
        addOutputVerificationTest("Array Init Order",
                                  passPath + "arrayInitOrder.mt");

        // === PERFORMANCE & STRESS TESTS ===
        // Tests for performance characteristics and stress conditions

        addOutputVerificationTest("Array SIMD Threshold",
                                  passPath + "arraySIMDThreshold.mt");
        addOutputVerificationTest("Array Dense To Sparse",
                                  passPath + "arrayDenseToSparse.mt");
        addOutputVerificationTest("Array Cache Alignment",
                                  passPath + "arrayCacheAlignment.mt");
        addOutputVerificationTest("Array Tight Loop",
                                  passPath + "arrayTightLoop.mt");
        addOutputVerificationTest("Array Stress",
                                  passPath + "arrayStress.mt");

        // === CROSS-FEATURE EDGE CASES ===
        addOutputVerificationTest("Value Class Array For-Each",
                                  passPath + "valueClassArrayForEach.mt");

        // Add error tests
        addTestFromFile("Negative Array Size",
                        errorPath + "negativeArraySize.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Out of Bounds Access",
                        errorPath + "outOfBoundsAccess.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Type Mismatch",
                        errorPath + "typeMismatch.mt",
                        TestType::ERROR_EXPECTED);

        // Add new error tests
        addTestFromFile("Large Array Out of Bounds",
                        errorPath + "largeArrayOutOfBounds.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Sparse Array Bounds",
                        errorPath + "sparseArrayBounds.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Multi-dimensional Bounds",
                        errorPath + "multiDimensionalBounds.mt",
                        TestType::ERROR_EXPECTED);

        // Add array literal error tests
        addTestFromFile("Array Literal Type Mismatch",
                        errorPath + "arrayLiteralTypeMismatch.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Array Literal Mixed Types",
                        errorPath + "arrayLiteralMixedTypes.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Array Literal Object Type Mismatch",
                        errorPath + "arrayLiteralObjectTypeMismatch.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Array Literal Null Mixed",
                        errorPath + "arrayLiteralNullMixed.mt",
                        TestType::ERROR_EXPECTED);

        // === NULL & SPECIAL VALUES ERROR TESTS ===
        addTestFromFile("Array Uninitialized Access",
                        errorPath + "arrayUninitializedAccess.mt",
                        TestType::ERROR_EXPECTED,
                        "Variable 'uninitializedArray' of type 'int[]' is read before it is assigned");

        // === TYPE SYSTEM ERROR TESTS ===
        addTestFromFile("Array Dimension Type Check",
                        errorPath + "arrayDimensionTypeCheck.mt",
                        TestType::ERROR_EXPECTED);

        // === ITERATION & ACCESS ERROR TESTS ===
        addTestFromFile("Array Modify During Iteration",
                        errorPath + "arrayModifyDuringIteration.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Array Iterator Invalidation",
                        errorPath + "arrayIteratorInvalidation.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Array Off By One",
                        errorPath + "arrayOffByOne.mt",
                        TestType::ERROR_EXPECTED);

        // === EDGE CASES ERROR TESTS ===
        addTestFromFile("Array Literal Inference",
                        errorPath + "arrayLiteralInference.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Array Empty Literal Ambiguous",
                        errorPath + "arrayEmptyLiteralAmbiguous.mt",
                        TestType::ERROR_EXPECTED);

        // === PERFORMANCE & STRESS ERROR TESTS ===
        addTestFromFile("Array Large Allocation",
                        errorPath + "arrayLargeAllocation.mt",
                        TestType::ERROR_EXPECTED);

        // === EDGE CASE TESTS - empty length+iter / array of lambdas ===
        addOutputVerificationTest("Empty Array Length And Iteration",
                        passPath + "emptyArrayLengthAndIteration.mt");
        addOutputVerificationTest("Array Of Lambdas",
                        passPath + "arrayOfLambdas.mt");

        // === MYT-281: arrays as Object subtypes ===
        // Pass tests — Object widening, isClassOf Object, (T[])obj round-trip,
        // List<Object> storage, multi-dim Object widening, primitive
        // element preservation through Object slots. The Object-method
        // dispatch (arr.toString()/equals/hashCode) is deferred to a
        // follow-up that lands the type-checker side; that single test is
        // not in this set.
        addOutputVerificationTest("Array Assign To Object",
                        passPath + "objectSubtype/arrayAssignToObject.mt");
        addOutputVerificationTest("Array Assign To Object Field",
                        passPath + "objectSubtype/arrayAssignToObjectField.mt");
        addOutputVerificationTest("Array IsClassOf Object",
                        passPath + "objectSubtype/arrayIsClassOfObject.mt");
        addOutputVerificationTest("Array IsClassOf Self",
                        passPath + "objectSubtype/arrayIsClassOfSelf.mt");
        addOutputVerificationTest("Array Downcast From Object",
                        passPath + "objectSubtype/arrayDowncastFromObject.mt");
        addOutputVerificationTest("Array Length Still Works",
                        passPath + "objectSubtype/arrayLengthStillWorks.mt");
        addOutputVerificationTest("Array Object Identity",
                        passPath + "objectSubtype/arrayObjectIdentity.mt");
        addOutputVerificationTest("Array Boxing Primitive Element",
                        passPath + "objectSubtype/arrayBoxingPrimitiveElement.mt");
        addOutputVerificationTest("Multidim Array As Object",
                        passPath + "objectSubtype/multidimArrayAsObject.mt");
        addOutputVerificationTest("Array In List Of Object",
                        passPath + "objectSubtype/arrayInListOfObject.mt");
        // MYT-282: deferred tests now registered.
        addOutputVerificationTest("Array In Generic Object Param",
                        passPath + "objectSubtype/arrayInGenericObjectParam.mt");
        addOutputVerificationTest("Array Object Methods Callable",
                        passPath + "objectSubtype/arrayObjectMethodsCallable.mt");

        // MYT-281/282 edge cases — Object-method dispatch across element
        // types, cross-feature widening (returns / fields / generics),
        // mixed Object[] storage, equality / hashCode semantics,
        // isClassOf negation, multi-stage Object pass-through.
        addOutputVerificationTest("Array Object Methods Across Types",
                        passPath + "objectSubtype/arrayObjectMethodsAcrossTypes.mt");
        addOutputVerificationTest("Array Object Methods Object Element",
                        passPath + "objectSubtype/arrayObjectMethodsObjectElement.mt");
        addOutputVerificationTest("Array Returned As Object",
                        passPath + "objectSubtype/arrayReturnedAsObject.mt");
        addOutputVerificationTest("Array In Class Field List",
                        passPath + "objectSubtype/arrayInClassFieldList.mt");
        addOutputVerificationTest("Mixed Object Array With Arrays And Instances",
                        passPath + "objectSubtype/mixedObjectArrayWithArraysAndInstances.mt");
        addOutputVerificationTest("Array Object Equals Reference Semantics",
                        passPath + "objectSubtype/arrayObjectEqualsReferenceSemantics.mt");
        addOutputVerificationTest("Array Object IsClassOf Negation",
                        passPath + "objectSubtype/arrayObjectIsClassOfNegation.mt");
        addOutputVerificationTest("Array Passed As Object Arg",
                        passPath + "objectSubtype/arrayPassedAsObjectArg.mt");
        addOutputVerificationTest("Array HashCode Stable",
                        passPath + "objectSubtype/arrayHashCodeStable.mt");

        // === MYT-378: polymorphic object arrays ===
        // Object arrays of 16 or more used a by-field (SoA) storage that could
        // hold only the exact declared class: storing a subtype threw
        // "ObjectInstance class mismatch". MYT-655 removed that storage; the
        // size-16 fixtures keep both sides of the old threshold covered.
        addOutputVerificationTest("Array Holds Subtypes Size16",
                        passPath + "objectSubtype/objectArrayHoldsSubtypes_size16.mt");
        addOutputVerificationTest("Object Slot Array Size16",
                        passPath + "objectSubtype/objectSlotArray_size16.mt");
        addOutputVerificationTest("Object Array Homogeneous Fast Path",
                        passPath + "objectSubtype/objectArrayHomogeneousFastPath.mt");
        addOutputVerificationTest("Multidim Object Array Subtypes",
                        passPath + "objectSubtype/multidimObjectArraySubtypes.mt");

        // --- MYT-378 small arrays (below the old SoA threshold) ---
        // The ticket's literal repro is small (`new Animal[1]`, `Object[4]`).
        addOutputVerificationTest("Array Holds Subtypes Small",
                        passPath + "objectSubtype/objectArrayHoldsSubtypes_small.mt");
        addOutputVerificationTest("Object Slot Array Small",
                        passPath + "objectSubtype/objectSlotArray_small.mt");

        // --- MYT-378 a subtype stored after exact-class elements ---
        addOutputVerificationTest("Array SoA Then Subtype Size16",
                        passPath + "objectSubtype/objectArraySoaThenSubtype_size16.mt");

        // --- MYT-378 deep inheritance + element overwrite ---
        addOutputVerificationTest("Array Deep Inheritance Size16",
                        passPath + "objectSubtype/objectArrayDeepInheritance_size16.mt");
        addOutputVerificationTest("Array Overwrite Element Size16",
                        passPath + "objectSubtype/objectArrayOverwriteElement_size16.mt");

        // --- MYT-378 interface / null / value-class elements at size 16 ---
        addOutputVerificationTest("Interface Array Holds Implementors Size16",
                        passPath + "objectSubtype/interfaceArrayHoldsImplementors_size16.mt");
        addOutputVerificationTest("Array Null Interleaved Size16",
                        passPath + "objectSubtype/objectArrayNullInterleaved_size16.mt");
        addOutputVerificationTest("Object Slot Array Value Class Size16",
                        passPath + "objectSubtype/objectSlotArrayValueClass_size16.mt");

        // --- MYT-378 soundness: wrong-sibling cast after widening must throw ---
        // Widening a Dog into Object[]/Animal[] is allowed, but the fallback
        // must preserve the element's runtime class so narrowing to a sibling
        // (Cat) still fails. MYT-608: the cast error carries its message, so
        // it is pinned. The element's identity is positively verified by
        // objectSlotArray_size16 (correct downcast + polymorphic dispatch).
        addTestFromFile("Object Element Cast Wrong Sibling",
                        errorPath + "objectSubtype/objectElementCastWrongSibling_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot cast Dog to Cat");
        addTestFromFile("Subtype Element Cast Wrong Sibling Size16",
                        errorPath + "objectSubtype/subtypeElementCastWrongSibling_size16_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot cast Dog to Cat");

        // Edge-case error tests — wrong-target casts after Object widening.
        addTestFromFile("Array Cast To Concrete Class",
                        errorPath + "objectSubtype/arrayCastToConcreteClass_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Array Cast To Wrong Dimensions",
                        errorPath + "objectSubtype/arrayCastToWrongDimensions_error.mt",
                        TestType::ERROR_EXPECTED);
        // MYT-281: multi-dim cast soundness — rank and element type are
        // both validated against the runtime bridge. Substring pins the
        // rendered message ("cannot cast <runtime> to <target>") so a
        // future regression silently producing a different error type
        // surfaces here.
        addTestFromFile("Multidim Array Cast Rank Too High",
                        errorPath + "objectSubtype/multidimArrayCastRankTooHigh_error.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot cast int[][][] to int[][]");
        addTestFromFile("Multidim Array Cast Rank Too Low",
                        errorPath + "objectSubtype/multidimArrayCastRankTooLow_error.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot cast int[][] to int[][][]");
        addTestFromFile("Multidim Array Cast Element Mismatch",
                        errorPath + "objectSubtype/multidimArrayCastElementMismatch_error.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot cast int[][] to float[][]");
        addTestFromFile("Non-Array Object Cast To Array",
                        errorPath + "objectSubtype/nonArrayObjectCastToArray_error.mt",
                        TestType::ERROR_EXPECTED);
        // MYT-137: strict declaration-time array invariance. `Animal[] a = new
        // Dog[1]` must error at compile time — the array-store soundness hole
        // is closed by rejecting the alias before it can form.
        addTestFromFile("Array Decl Covariance Strict",
                        errorPath + "objectSubtype/arrayDeclCovarianceStrict_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Array covariance violation");

        // Error tests — store-time invariance pins the soundness boundary
        // and wrong-element casts must throw at runtime. The MYT-279
        // metadata regression for primitive-element store wrong-type is
        // already covered by the existing arrayDimensionTypeCheck.mt test
        // (int[][] slot rejecting string[]); a top-level
        // `int[] a; a[0] = "x"` does NOT error today (NativeArray
        // setUnchecked falls back to heterogeneous storage), so no test is
        // pinned here for that surface.
        addTestFromFile("Array Store Invariance",
                        errorPath + "objectSubtype/arrayStoreInvariance_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Array Downcast Wrong Element",
                        errorPath + "objectSubtype/arrayDowncastWrongElement_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Array Alias Invariance",
                        errorPath + "objectSubtype/arrayAliasInvariance_error.mt",
                        TestType::ERROR_EXPECTED);
        // BY DESIGN pin: K[][] sub-arrays are views into the flat backing
        // store (project_flatmultiarray_no_row_replacement) — replacing a
        // whole row via arr[i] = newRow is rejected; element-wise writes are
        // the supported mutation. Not a bug.
        addTestFromFile("Jagged Row Reassign Rejected (view semantics)",
                        errorPath + "jaggedRowReassign_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot replace a row of a multi-dimensional array");
        // arrayDeclCovarianceStrict_error.mt is intentionally left
        // unregistered: it pins MYT-137 strict-invariance, which is blocked
        // on array-literal target-type inference. Flip on with MYT-137.

        // === MYT-600: array dimension counts ===
        addOutputVerificationTest("MYT-600 Nested Array Literals Gain Dimensions",
                                  passPath + "myt600NestedArrayLiterals.mt");
        addOutputVerificationTest("MYT-600 Row Of 2D Array Is An Array",
                                  passPath + "myt600RowReadAndReturn.mt");
        addTestFromFile("MYT-600 Assign Num[][] To Num[]",
                        errorPath + "myt600DimTwoToOne.mt",
                        TestType::ERROR_EXPECTED,
                        "Array dimension mismatch: cannot assign Num[][] to Num[]");
        addTestFromFile("MYT-600 Assign int[][] To int[]",
                        errorPath + "myt600DimPrimitiveTwoToOne.mt",
                        TestType::ERROR_EXPECTED,
                        "Array dimension mismatch: cannot assign int[][] to int[]");
        addTestFromFile("MYT-600 Assign Num[] To Num[][]",
                        errorPath + "myt600DimOneToTwo.mt",
                        TestType::ERROR_EXPECTED,
                        "Array dimension mismatch: cannot assign Num[] to Num[][]");
        addTestFromFile("MYT-600 Num Literal Into Num[][]",
                        errorPath + "myt600DimLiteralElement.mt",
                        TestType::ERROR_EXPECTED,
                        "Array literal type mismatch: expected 'Num[]' but got 'Num'");
        addTestFromFile("MYT-600 Num Stored Into Row Of Num[][]",
                        errorPath + "myt600DimElementStore.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot assign object to array");
        addTestFromFile("MYT-600 Num[][] Stored Into Row Of Num[][]",
                        errorPath + "myt600DimRowStore.mt",
                        TestType::ERROR_EXPECTED,
                        "Array dimension mismatch: cannot assign Num[][] to Num[]");
        addTestFromFile("MYT-600 Return Num[][] From Num[] Function",
                        errorPath + "myt600DimReturn.mt",
                        TestType::ERROR_EXPECTED,
                        "Array dimension mismatch: cannot assign Num[][] to Num[]");

        // === MYT-602: array arguments follow the assignment rule ===
        addTestFromFile("MYT-602 Array Argument To Function",
                        errorPath + "myt602ArrayArgFunction.mt",
                        TestType::ERROR_EXPECTED,
                        "Function 'takeNums' parameter 1 expects Num[] but got Tag[]");
        addTestFromFile("MYT-602 Array Argument To Object[] Parameter",
                        errorPath + "myt602ArrayArgObjectArray.mt",
                        TestType::ERROR_EXPECTED,
                        "Function 'size' parameter 1 expects Object[] but got Animal[]");
        addTestFromFile("MYT-602 Array Argument To Method",
                        errorPath + "myt602ArrayArgMethod.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'take' parameter 1 expects Num[] but got Tag[]");
        addTestFromFile("MYT-602 Array Argument To Constructor",
                        errorPath + "myt602ArrayArgCtor.mt",
                        TestType::ERROR_EXPECTED,
                        "Constructor parameter 1 expects Num[] but got Tag[]");
        addTestFromFile("MYT-602 Array Argument Dimension Count",
                        errorPath + "myt602ArrayArgDim.mt",
                        TestType::ERROR_EXPECTED,
                        "Function 'takeNums' parameter 1 expects Num[] but got Num[][]");
        addOutputVerificationTest("MYT-602 Fitting Array Arguments Still Accepted",
                        passPath + "myt602ArrayArgsStillAccepted.mt");

        // === MYT-606: array literals carry their element type ===
        addOutputVerificationTest("MYT-606 Primitive Literals Carry Their Element Type",
                        passPath + "myt606LiteralTagPrimitive.mt");
        addOutputVerificationTest("MYT-606 Object Literals Take The Target Element Type",
                        passPath + "myt606LiteralTagObjects.mt");
        addOutputVerificationTest("MYT-606 Object Literal Keeps Element Identity At 16+",
                        passPath + "myt606LiteralKeepsElementIdentity.mt");
        addOutputVerificationTest("MYT-606 Array isClassOf In Compiled Code",
                        passPath + "myt606LiteralIsClassOfHotLoop.mt");
        // MYT-611: this fixture also declared `int[][] g = [[1, 2], [x]]`
        // with an Object `x`; that is now a compile error (see the MYT-611
        // array-literal section below), so only the constructor part remains.
        addOutputVerificationTest("MYT-606 Constructor Literal Argument",
                        passPath + "myt606LiteralCtorArg.mt");

        // === MYT-608: JIT array accesses are bounds-checked ===
        // Errors are the interpreter's (class, message, location) in both
        // modes; a fault in an OSR loop hands its current locals back.
        addTestFromFile("MYT-608 JIT Array Read Out Of Bounds In Compiled Function",
                        errorPath + "myt608JitArrayGetOobHotFn.mt",
                        TestType::ERROR_EXPECTED,
                        "Array index out of bounds: 5 for array of size 2");
        addTestFromFile("MYT-608 JIT Array Store With Negative Index",
                        errorPath + "myt608JitArraySetOobHotFn.mt",
                        TestType::ERROR_EXPECTED,
                        "Array index out of bounds: -1 for array of size 3");
        addTestFromFile("MYT-608 JIT Multi-Dim Array Read Out Of Bounds In OSR Loop",
                        errorPath + "myt608JitMultiDimOobHotLoop.mt",
                        TestType::ERROR_EXPECTED,
                        "FlatMultiArray index out of bounds: 3 for array of size 3");
        addTestFromFile("MYT-608 Index Beyond Int32 Is Out Of Bounds",
                        errorPath + "myt608IndexBeyondInt32.mt",
                        TestType::ERROR_EXPECTED,
                        "Array index out of bounds: 4294967297 for array of size 2");
        addTestFromFile("MYT-608 JIT Negative Array Size",
                        errorPath + "myt608JitNewArrayNegativeSizeHotFn.mt",
                        TestType::ERROR_EXPECTED,
                        "Array size cannot be negative: -1");
        addTestFromFile("MYT-748 Element Of An Object That Holds No Array",
                        errorPath + "elementOfAnObjectWithoutArray.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access an element of Int: it is not an array");
        addTestFromFile("MYT-748 Grid With Too Many Elements In Compiled Function",
                        errorPath + "hugeGridHotFn.mt",
                        TestType::ERROR_EXPECTED,
                        "Array exceeds maximum element count");
        addOutputVerificationTest("MYT-608 OSR Array Fault Caught With Current Locals",
                        passPath + "myt608OsrArrayOobCaughtLocals.mt");
        addOutputVerificationTest("MYT-608 JIT Array Fault Caught By Caller",
                        passPath + "myt608JitArrayOobCaughtFunction.mt");
        addOutputVerificationTest("MYT-608 JIT Multi-Dim Array Length",
                        passPath + "myt608JitMultiDimLengthHotLoop.mt");
        addOutputVerificationTest("MYT-608 JIT SoA Element Field Read Is Bounds-Checked",
                        passPath + "myt608JitArrayFieldOobCaught.mt");

        // === MYT-610: `new` multi-dim arrays are typed at every level ===
        addOutputVerificationTest("MYT-610 New Multi-Dim Object Array Is Num[][]",
                        passPath + "myt610JaggedArrayTypeNames.mt");
        addOutputVerificationTest("MYT-610 Jagged, Primitive, 3-D And Generic Levels Typed",
                        passPath + "myt610PartialJaggedAndGenericElement.mt");
        addOutputVerificationTest("MYT-610 New Multi-Dim isClassOf In Compiled Code",
                        passPath + "myt610NewMultiDimIsClassOfHot.mt");

        // === MYT-611: an array element access follows one rule in both tiers ===
        addOutputVerificationTest("MYT-611 JIT Element Field On Value Object Elements",
                        passPath + "myt611JitArrayFieldOnValueObjectElement.mt");
        addOutputVerificationTest("MYT-611 JIT Value Object Read From Array Is A Copy",
                        passPath + "myt611JitArrayGetValueObjectCopy.mt");
        addTestFromFile("MYT-611 JIT Element Field Read On Unset Element",
                        errorPath + "myt611JitArrayFieldOnUnsetElement.mt",
                        TestType::ERROR_EXPECTED,
                        "Element 1 of the 'Box[]' was never set");
        addTestFromFile("MYT-611 JIT Element Field Write On Unset Element",
                        errorPath + "myt611JitArrayFieldSetOnUnsetElement.mt",
                        TestType::ERROR_EXPECTED,
                        "Element 1 of the 'Box[]' was never set");
        addOutputVerificationTest("MYT-611 Array Store Of Instance With Unknown Type Arguments",
                        passPath + "myt611ArrayStoreUnknownTypeArguments.mt");

        // === MYT-611: every element of an array literal is checked against its target type ===
        // A literal used to be typed from its first element only.
        addTestFromFile("MYT-611 Nested Literal Row Of Another Type",
                        errorPath + "myt611ArrayLiteralNestedRowMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Array literal type mismatch: expected 'int' but got 'Thing' at index [1][0]");
        addTestFromFile("MYT-611 Literal Element Of Another Type",
                        errorPath + "myt611ArrayLiteralElementMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Array literal type mismatch: expected 'int' but got 'Thing' at index 1");
        addTestFromFile("MYT-611 Literal Variable Element Of A Sibling Class",
                        errorPath + "myt611ArrayLiteralSiblingElement.mt",
                        TestType::ERROR_EXPECTED,
                        "Array literal type mismatch: expected 'Cat' but got 'Dog' at index 1");
        addTestFromFile("MYT-611 Float In A Row Of An int[][] Literal",
                        errorPath + "myt611ArrayLiteralFloatInIntRow.mt",
                        TestType::ERROR_EXPECTED,
                        "Array literal type mismatch: expected 'int' but got 'float' at index [1][0]");
        addTestFromFile("MYT-611 Literal Argument Row Of Another Type",
                        errorPath + "myt611ArrayLiteralArgumentRowMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Array literal type mismatch: expected 'int' but got 'Thing' at index [1][0]");
        addTestFromFile("MYT-611 Returned Literal Row Of Another Type",
                        errorPath + "myt611ArrayLiteralReturnRowMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Array literal type mismatch: expected 'int' but got 'Thing' at index [1][0]");
        addOutputVerificationTest("MYT-611 Literals That Fit Still Compile",
                        passPath + "myt611ArrayLiteralTypedRowsStillCompile.mt");

        // === MYT-612: value-class elements are shared on load, copied on write ===
        addOutputVerificationTest("MYT-612 Value Element Aliasing After Copy On Write",
                        passPath + "myt612ValueElementAliasing.mt");

        // === MYT-612: a literal takes its target array type when every element fits ===
        addOutputVerificationTest("MYT-612 Literal Of Mixed Subclasses Takes The Target Type",
                        passPath + "myt612LiteralMixedSubclasses.mt");
        addTestFromFile("MYT-612 Context-Free Literal Of Mixed Classes Is An Object Array",
                        errorPath + "myt612ContextFreeMixedLiteral.mt",
                        TestType::ERROR_EXPECTED,
                        "Instance method 'bark' not found in class 'Object'");

        // === MYT-627: `.length` follows the receiver's static type ===
        // A class may declare a field named `length`: it compiled as an array
        // length by its name and failed with "ARRAY_LENGTH: Invalid array type".
        addOutputVerificationTest("MYT-627 Field length Through this",
                        passPath + "myt627FieldLengthThroughThis.mt");
        addOutputVerificationTest("MYT-627 Field length Through Local, Parameter, Global, Call, Chain",
                        passPath + "myt627FieldLengthLocalParamGlobal.mt");
        addOutputVerificationTest("MYT-627 Inherited And Non-int Field length",
                        passPath + "myt627FieldLengthInheritedAndTyped.mt");
        addOutputVerificationTest("MYT-627 Field length On Value Class, Safe Nav, Class Array Element",
                        passPath + "myt627FieldLengthValueClassAndSafeNav.mt");
        addOutputVerificationTest("MYT-627 Field length In Hot Code",
                        passPath + "myt627FieldLengthHotLoop.mt");
        addOutputVerificationTest("MYT-627 Array length Unchanged",
                        passPath + "myt627ArrayLengthUnchanged.mt");
        addOutputVerificationTest("MYT-627 Length Opcodes Fixture Runs",
                        passPath + "myt627LengthOpcodes.mt");
        addTestFromFile("MYT-627 Field length On Nullable Receiver Needs ?.",
                        errorPath + "myt627NullableReceiverLength.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'length' on nullable receiver");

        // === MYT-654: Object methods on an array receiver in JIT code ===
        // The JIT's method-call helpers had no array branch: toString,
        // hashCode and equals on an array threw "JIT: cannot call method"
        // once the calling function was compiled or its loop OSR-compiled.
        addOutputVerificationTest("MYT-654 Array Object Methods In Hot Functions",
                        passPath + "myt654ArrayObjectMethodsHotFunction.mt");
        addOutputVerificationTest("MYT-654 Array Object Methods In OSR Loops And A Hot Method",
                        passPath + "myt654ArrayObjectMethodsOsr.mt");

        // === MYT-729: ARRAY_GET_ALIAS and the storage operand are gone ===
        addOutputVerificationTest("MYT-729 Element Into A Local In A Hot Loop",
                        passPath + "myt729ElementIntoLocalMtc.mt");
        addMtcRoundTripTest("MYT-729 Element Into A Local In A Hot Loop (.mtc)",
                        passPath + "myt729ElementIntoLocalMtc.mt");
        addOutputVerificationTest("MYT-729 Array Creation Of T[], T[][] And A Literal",
                        passPath + "myt729ArrayCreationOperands.mt");

        // === MYT-655: an object array holds the objects, at every size ===
        // `new T[n]` with n >= 16 stored one column per field in the
        // interpreter: fresh slots were default objects (null in JIT code),
        // and stored objects were copied.
        addOutputVerificationTest("MYT-655 Default Slot Is Null Before And After Tier-Up",
                        passPath + "myt655TierUpDefaultNull.mt");
        addMtcRoundTripTest("MYT-655 Default Slot Is Null (.mtc)",
                        passPath + "myt655TierUpDefaultNull.mt");
        addOutputVerificationTest("MYT-655 Default Slot Is Null In An OSR Loop",
                        passPath + "myt655OsrDefaultNull.mt");
        addOutputVerificationTest("MYT-655 Default Slot Is Null At Sizes 15, 16, 17, 64",
                        passPath + "myt655DefaultNullSizes.mt");
        addOutputVerificationTest("MYT-655 A Store Leaves Other Slots Null",
                        passPath + "myt655StoreKeepsOtherSlots.mt");
        addOutputVerificationTest("MYT-655 A Stored Object Is Shared, Not Copied",
                        passPath + "myt655StoredObjectIsShared.mt");
        addOutputVerificationTest("MYT-655 An Element Keeps Its Inherited Fields",
                        passPath + "myt655InheritedFieldElement.mt");
        addOutputVerificationTest("MYT-655 Value, Abstract, Interface And Generic Elements",
                        passPath + "myt655ElementKinds.mt");
        addOutputVerificationTest("MYT-655 Rows Of A Multi-Dimensional Array Start Null",
                        passPath + "myt655MultiDimensionalRows.mt");

        // === MYT-723: Object's methods on an array receiver ===
        addOutputVerificationTest("MYT-723 Object Methods On An Array",
                        passPath + "myt723ObjectMethodsOnArray.mt");
        addTestFromFile("MYT-723 Unknown Method On An Array",
                        errorPath + "myt723UnknownArrayMethod.mt",
                        TestType::ERROR_EXPECTED,
                        "Instance method 'nope' not found");
        // LocalArrayFusionPass fused the load on one path with a length that
        // both paths reach.
        addOutputVerificationTest("Length Of An Array Chosen By A Ternary",
                        passPath + "lengthOfChosenArray.mt");

        // === `target op= value` evaluates its target once ===
        addOutputVerificationTest("Compound Assignment Evaluates An Element Once",
                        passPath + "compoundTargetEvaluatedOnce.mt");
        addMtcRoundTripTest("Compound Assignment Evaluates An Element Once (.mtc)",
                        passPath + "compoundTargetEvaluatedOnce.mt");
        addOutputVerificationTest("Compound Assignment Evaluates And Unboxes An Int Index Once",
                        passPath + "compoundBoxedIndex.mt");
        addMtcRoundTripTest("Compound Assignment Evaluates And Unboxes An Int Index Once (.mtc)",
                        passPath + "compoundBoxedIndex.mt");
        addTestFromFile("Compound Assignment With A String Index",
                        errorPath + "compoundStringIndex.mt",
                        TestType::ERROR_EXPECTED,
                        "Array index must be an int, got string");
        addOutputVerificationTest("Compound Assignment In Hot Loops",
                        passPath + "compoundTargetHotLoops.mt");
        addOutputVerificationTest("Assignment To An Element As A Value",
                        passPath + "assignmentAsValue.mt");
        addMtcRoundTripTest("Assignment To An Element As A Value (.mtc)",
                        passPath + "assignmentAsValue.mt");

        // === MYT-738: an index and a size are an int, or an Int that is unboxed ===
        addOutputVerificationTest("MYT-738 An Int As Index And Size Is Unboxed",
                        passPath + "arrayIndexUnboxesInt.mt");
        addMtcRoundTripTest("MYT-738 An Int As Index And Size Is Unboxed (.mtc)",
                        passPath + "arrayIndexUnboxesInt.mt");
        addTestFromFile("MYT-738 String Index",
                        errorPath + "arrayIndexString.mt",
                        TestType::ERROR_EXPECTED,
                        "Array index must be an int, got string");
        addTestFromFile("MYT-738 Float Index",
                        errorPath + "arrayIndexFloat.mt",
                        TestType::ERROR_EXPECTED,
                        "Array index must be an int, got float");
        addTestFromFile("MYT-738 Bool Index",
                        errorPath + "arrayIndexBool.mt",
                        TestType::ERROR_EXPECTED,
                        "Array index must be an int, got bool");
        addTestFromFile("MYT-738 Null Index",
                        errorPath + "arrayIndexNull.mt",
                        TestType::ERROR_EXPECTED,
                        "Array index must be an int, got null");
        addTestFromFile("MYT-738 Unchecked Int? Index",
                        errorPath + "arrayIndexNullableInt.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign nullable value to non-nullable type 'int'");
        addTestFromFile("MYT-738 Type Parameter Index",
                        errorPath + "arrayIndexTypeParameter.mt",
                        TestType::ERROR_EXPECTED,
                        "Array index must be an int, got T");
        addTestFromFile("MYT-738 String Index Before A Field Store",
                        errorPath + "arrayIndexObjectField.mt",
                        TestType::ERROR_EXPECTED,
                        "Array index must be an int, got string");
        addTestFromFile("MYT-738 String Size",
                        errorPath + "arraySizeString.mt",
                        TestType::ERROR_EXPECTED,
                        "Array size must be an int, got string");
        addTestFromFile("MYT-738 Null Size",
                        errorPath + "arraySizeNull.mt",
                        TestType::ERROR_EXPECTED,
                        "Array size must be an int, got null");

        // === MYT-748: only an array has elements ===
        addOutputVerificationTest("Index On An Object That May Be An Array", passPath + "indexOnMaybeArray.mt");
        addMtcRoundTripTest("Index On An Object That May Be An Array (.mtc)", passPath + "indexOnMaybeArray.mt");
        for (const auto& [fixture, message] : std::vector<std::pair<std::string, std::string>>{
                 {"indexOnList", "Cannot index a value of type 'List<Int>': only arrays have elements. Use get(...) and set(...)"},
                 {"indexStoreOnMap", "Cannot index a value of type 'HashMap<Int, Int>': only arrays have elements. Use get(...) and put(...)"},
                 {"indexOnString", "Cannot index a value of type 'string': only arrays have elements"},
                 {"indexIncrementOnInt", "Cannot index a value of type 'int': only arrays have elements"},
                 {"indexCompoundOnClass", "Cannot index a value of type 'A': only arrays have elements"},
                 {"indexFieldOfElementOnClass", "Cannot index a value of type 'A': only arrays have elements"},
                 {"indexFieldStoreOnClass", "Cannot index a value of type 'A': only arrays have elements"}})
        {
            addTestFromFile("Index On No Array: " + fixture, errorPath + fixture + ".mt",
                            TestType::ERROR_EXPECTED, message);
        }

        // === MYT-752: literals of a generic element type ===
        addOutputVerificationTest("MYT-752 Literal Of Lambdas",
                        passPath + "myt752LiteralOfLambdas.mt");
        addMtcRoundTripTest("MYT-752 Literal Of Lambdas (.mtc)",
                        passPath + "myt752LiteralOfLambdas.mt");
        addOutputVerificationTest("MYT-752 Literal Of Subclasses",
                        passPath + "myt752LiteralOfSubclasses.mt");
        addTestFromFile("MYT-752 Lambda In A Literal With Another Result",
                        errorPath + "myt752LiteralLambdaResult.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot assign Int to String");
        addTestFromFile("MYT-752 Literal Element With Another Type Argument",
                        errorPath + "myt752LiteralOtherArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "expected 'List<Int>' but got 'ArrayList<String>' at index 0");
        addOutputVerificationTest("MYT-749 Literal As A Row", passPath + "myt749RowLiteral.mt");
        addMtcRoundTripTest("MYT-749 Literal As A Row (.mtc)", passPath + "myt749RowLiteral.mt");
        addTestFromFile("MYT-749 Wrong Element Of A Literal Row",
                        errorPath + "myt749RowLiteralElement.mt",
                        TestType::ERROR_EXPECTED,
                        "expected 'Int' but got 'string' at index 1");
        addTestFromFile("MYT-752 Array Of A Type Parameter As Object[]",
                        errorPath + "myt752TypeParameterArrayArg.mt",
                        TestType::ERROR_EXPECTED,
                        "Function 'sizeOf' parameter 1 expects Object[] but got U[] "
                        "(U is a type parameter of 'countAll' and may be any type)");
        setupNullElementTests();
    }

    // MYT-749: null in the elements of a class array.
    void ArrayTestSuite::setupNullElementTests()
    {
        for (const std::string name : {"nullableElements", "nullableElementsThroughGeneric", "nullableElementsHotLoop",
                                       "nullableElementsInTypes", "nullableArrayChecked", "arrayWidensToNullableElements",
                                       "unsetElementCaught", "unsetElementField", "unsetElementAllowedPlaces",
                                       "newArrayOfNullableRows"})
        {
            addOutputVerificationTest("Null Elements: " + name, passPath + name + ".mt");
            addMtcRoundTripTest("Null Elements: " + name + " (.mtc)", passPath + name + ".mt");
        }
        for (const auto& [name, message] : std::vector<std::pair<std::string, std::string>>{
                 {"nullIntoElement", "Cannot assign null to non-nullable type 'Int'. Declare the array as 'Int?[]'"},
                 {"nullableIntoElement", "Cannot assign nullable value to non-nullable type 'Int'. "
                                         "Add a null check, or declare the array as 'Int?[]'"},
                 {"nullIntoIntElement", "Cannot assign null to primitive type 'int'. "
                                        "Use the box type and declare the array as 'Int?[]'"},
                 {"nullableRowIntoElement", "Cannot assign nullable value to non-nullable type 'Int[]'. "
                                            "Add a null check, or declare the array as 'Int[]?[]'"},
                 {"nullInLiteral", "Cannot store a value that may be null in an element of 'Int[]'. Declare the array as 'Int?[]'"},
                 {"nullableElementOperand", "Cannot apply '+' to a nullable operand"},
                 {"nullableElementReceiver", "on nullable receiver"},
                 {"nullableElementField", "Cannot access field 'x' on nullable receiver"},
                 {"nullableElementFieldStore", "Cannot assign field 'x' on nullable receiver"},
                 {"nullableElementFieldStep", "Cannot assign field 'x' on nullable receiver"},
                 {"nullableRowLength", "Cannot access field 'length' on nullable receiver"},
                 {"newArrayRowsUnchecked", "Cannot access field 'length' on nullable receiver"},
                 {"nullableArrayLength", "Cannot access field 'length' on nullable receiver"},
                 {"nullableArrayIndex", "Cannot index an array that may be null"},
                 {"nullableArrayStore", "Cannot index an array that may be null"},
                 {"nullableArrayStep", "Cannot index an array that may be null"},
                 {"nullableArrayForEach", "Cannot iterate over a value that may be null"},
                 {"nullableElementForEach", "Cannot assign nullable value to non-nullable type 'Int'"},
                 {"nullableArrayToNonNull", "Cannot assign 'Int?[]' to 'Int[]': its elements may be null"},
                 {"primitiveNullableElement", "Primitive types cannot be nullable"},
                 {"primitiveNullableCreation", "Primitive types cannot be nullable"},
                 {"unsetElementOperand", "Element 1 of the 'Int[]' was never set"},
             })
        {
            addTestFromFile("Null Elements Error: " + name, errorPath + name + ".mt", TestType::ERROR_EXPECTED,
                            message);
        }
    }
}
