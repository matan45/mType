#include "TypeCheckingTestSuite.hpp"
#include <string>
#include <utility>
#include <vector>

namespace tests::testSuite
{
    using namespace testFramework;

    void TypeCheckingTestSuite::setupTests()
    {
        // Object assignment tests
        addOutputVerificationTest("Same Type Assignment",
                        passPath + "sameTypeAssignment.mt");
        addOutputVerificationTest("Null Assignment",
                        passPath + "nullAssignment.mt");
        addOutputVerificationTest("Multiple Assignments",
                        passPath + "multipleAssignments.mt");
        addOutputVerificationTest("Complex Type Checking",
                        passPath + "complexTypeChecking.mt");
        addOutputVerificationTest("Declaration Type Checking",
                        passPath + "declarationTypeChecking.mt");
        addOutputVerificationTest("Declaration Type Checking Mixed",
                        passPath + "declarationTypeCheckingMixed.mt");
        addOutputVerificationTest("Chained Object Assignments",
                        passPath + "chainedObjectAssignments.mt");
        addOutputVerificationTest("Complex Reassignment Chains",
                        passPath + "complexReassignmentChains.mt");
        addOutputVerificationTest("Array Covariance",
                        passPath + "arrayCovariance.mt");

        // Function parameter tests
        addOutputVerificationTest("Function Parameter Primitive Types",
                        passPath + "functionParameterPrimitiveTypes.mt");
        addOutputVerificationTest("Function Parameter Object Types",
                        passPath + "functionParameterObjectTypes.mt");
        addOutputVerificationTest("Function Parameter Null Values",
                        passPath + "functionParameterNullValues.mt");
        addOutputVerificationTest("Function Parameter Float Conversion",
                        passPath + "functionParameterFloatConversion.mt");
        addOutputVerificationTest("Method Parameter Type Checking",
                        passPath + "methodParameterTypeChecking.mt");
        // MYT-393: inline instance-method call results infer their declared
        // return type in typed argument positions.
        addOutputVerificationTest("Inline Instance Method Call Argument (MYT-393)",
                        passPath + "myt393InlineInstanceMethodCallArgument.mt");
        addOutputVerificationTest("Constructor Parameter Type Checking",
                        passPath + "constructorParameterTypeChecking.mt");
        // MYT-377: Class::FIELD static field access infers the field's declared
        // type (int/float/bool/string/object/array) in typed param/assign positions.
        addOutputVerificationTest("Static Field Typed Positions (MYT-377)",
                        passPath + "staticFieldTypedPositions.mt");

        // Function return type tests
        addOutputVerificationTest("Function Return Type Matching",
                        passPath + "functionReturnTypeMatching.mt");
        addOutputVerificationTest("Object Return Types",
                        passPath + "objectReturnTypes.mt");
        addOutputVerificationTest("Object Return Types Function Returning Object",
                        passPath + "objectReturnTypesFunctionReturningObject.mt");
        addOutputVerificationTest("Object Return Types Static Methods",
                        passPath + "objectReturnTypesStaticMethods.mt");
        addOutputVerificationTest("Object Return Types Nested Objects",
                        passPath + "objectReturnTypesNestedObjects.mt");
        // MYT-278: return of a typed-array static call from a typed-array function
        addOutputVerificationTest("Return Static Array Call",
                        passPath + "returnStaticArrayCall.mt");

        // === Asymmetry edge cases (Tier A) — return vs assignment, free fn vs method ===
        addOutputVerificationTest("Return Ternary Asymmetry (Nullable)",
                        passPath + "typeReturnTernaryAsymmetry_pass.mt");
        addOutputVerificationTest("Free Function vs Static Method Generic Inference",
                        passPath + "typeFreeFunctionVsStaticGeneric_pass.mt");
        addTestFromFile("Return Nullable to Non-Nullable Error",
                        errorPath + "typeReturnNullableToNonNullable_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Async Return Inner Array Mismatch Error",
                        errorPath + "typeAsyncReturnInnerArrayMismatch_error.mt",
                        TestType::ERROR_EXPECTED);
        // MYT-377: a string static field into an int parameter must still be
        // rejected on the correct ground, now that the type infers (not void).
        addTestFromFile("Static Field Type Mismatch (MYT-377)",
                        errorPath + "staticFieldTypeMismatch.mt",
                        TestType::ERROR_EXPECTED, "expects int but got string");

        // String handling edge case tests
        addOutputVerificationTest("String Concatenation with Null Objects",
                        passPath + "stringConcatenationWithNulls.mt");
        addOutputVerificationTest("Empty String Edge Cases",
                        passPath + "emptyStringEdgeCases.mt");

        // Null propagation tests
        addOutputVerificationTest("Null Propagation Complex Expressions",
                        passPath + "nullPropagationComplexExpressions.mt");

        // === NEW EDGE CASE TESTS ===
        // Advanced type system scenarios

        addOutputVerificationTest("Nullable Chain Safe",
                        passPath + "nullableChainSafe.mt");

        // ====================================
        // ADDITIONAL TESTS - Files that exist but weren't registered
        // ====================================

        // === GENERIC TYPE TESTS (16 tests) ===
        addOutputVerificationTest("Type Array Of Generics",
                        passPath + "typeArrayOfGenerics_pass.mt");
        addOutputVerificationTest("Type Array Rectangular Vs Jagged",
                        passPath + "typeArrayRectangularVsJagged_pass.mt");
        addOutputVerificationTest("Type Bounds Propagation",
                        passPath + "typeBoundsPropagation_pass.mt");
        addOutputVerificationTest("Type Bounds Recursive",
                        passPath + "typeBoundsRecursive_pass.mt");
        addOutputVerificationTest("Type Generic Class Instantiation",
                        passPath + "typeGenericClassInstantiation_pass.mt");
        addOutputVerificationTest("Type Generic Erasure",
                        passPath + "typeGenericErasure_pass.mt");
        addOutputVerificationTest("Type Generic Method Inference",
                        passPath + "typeGenericMethodInference_pass.mt");
        addOutputVerificationTest("Type Generic Multiple Bounds",
                        passPath + "typeGenericMultipleBounds_pass.mt");
        addOutputVerificationTest("Type Generic Nested Instantiation",
                        passPath + "typeGenericNestedInstantiation_pass.mt");
        addOutputVerificationTest("Type Generic Self Referencing",
                        passPath + "typeGenericSelfReferencing_pass.mt");
        addOutputVerificationTest("Type Generic Wildcard Lower",
                        passPath + "typeGenericWildcardLower_pass.mt");
        addOutputVerificationTest("Type Generic Wildcard Upper",
                        passPath + "typeGenericWildcardUpper_pass.mt");
        addOutputVerificationTest("Type Array Multidimensional",
                        passPath + "typeArrayMultidimensional_pass.mt");
        addOutputVerificationTest("Type Dependent Type",
                        passPath + "typeDependentType_pass.mt");

        // === INTERFACE & INHERITANCE TESTS (9 tests) ===
        addOutputVerificationTest("Type Interface Covariant Return",
                        passPath + "typeInterfaceCovariantReturn_pass.mt");
        addOutputVerificationTest("Type Interface Diamond Problem",
                        passPath + "typeInterfaceDiamondProblem_pass.mt");
        addOutputVerificationTest("Type Interface Generic Method",
                        passPath + "typeInterfaceGenericMethod_pass.mt");
        addOutputVerificationTest("Type Interface Implementation",
                        passPath + "typeInterfaceImplementation_pass.mt");
        addOutputVerificationTest("Type Interface Segregation",
                        passPath + "typeInterfaceSegregation_pass.mt");
        addOutputVerificationTest("Type Inheritance Downcast",
                        passPath + "typeInheritanceDowncast_pass.mt");
        addOutputVerificationTest("Type Inheritance Method Override Covariant",
                        passPath + "typeInheritanceMethodOverrideCovariant_pass.mt");
        addOutputVerificationTest("Type Inheritance Upcast",
                        passPath + "typeInheritanceUpcast_pass.mt");
        addOutputVerificationTest("Type Inheritance Virtual Dispatch",
                        passPath + "typeInheritanceVirtualDispatch_pass.mt");

        // === LAMBDA TESTS (6 tests) ===
        addOutputVerificationTest("Type Lambda Closure",
                        passPath + "typeLambdaClosure_pass.mt");
        addOutputVerificationTest("Type Lambda Functional Interface",
                        passPath + "typeLambdaFunctionalInterface_pass.mt");
        addOutputVerificationTest("Type Lambda Higher Order",
                        passPath + "typeLambdaHigherOrder_pass.mt");
        addOutputVerificationTest("Type Lambda Method Reference",
                        passPath + "typeLambdaMethodReference_pass.mt");
        addOutputVerificationTest("Type Lambda Parameter Inference",
                        passPath + "typeLambdaParameterInference_pass.mt");

        // === NULL SAFETY TESTS (6 tests) ===
        addOutputVerificationTest("Type Nullable Generic",
                        passPath + "typeNullableGeneric_pass.mt");
        addOutputVerificationTest("Type Null Assertion",
                        passPath + "typeNullAssertion_pass.mt");
        addOutputVerificationTest("Type Null Coalescing",
                        passPath + "typeNullCoalescing_pass.mt");
        addOutputVerificationTest("Type Null Conditional",
                        passPath + "typeNullConditional_pass.mt");
        addOutputVerificationTest("Type Null Propagation",
                        passPath + "typeNullPropagation_pass.mt");

        // === TYPE INFERENCE TESTS (5 tests) ===
        addOutputVerificationTest("Type Inference Collection Literal",
                        passPath + "typeInferenceCollectionLiteral_pass.mt");
        addOutputVerificationTest("Type Inference Conditional",
                        passPath + "typeInferenceConditional_pass.mt");
        addOutputVerificationTest("Type Inference Generic Method",
                        passPath + "typeInferenceGenericMethod_pass.mt");
        addOutputVerificationTest("Type Inference Local Variable",
                        passPath + "typeInferenceLocalVariable_pass.mt");
        addOutputVerificationTest("Bare Field As Argument Overload (MYT-369)",
                        passPath + "bareFieldAsArgumentOverload.mt");
        addOutputVerificationTest("Return Boxed From Primitive Function (MYT-369)",
                        passPath + "returnBoxedFromPrimitiveFunction.mt");

        // === OPERATOR TESTS (5 tests) ===
        addOutputVerificationTest("Type Operator Arithmetic Promotion",
                        passPath + "typeOperatorArithmeticPromotion_pass.mt");
        addOutputVerificationTest("Type Operator Assignment Compound",
                        passPath + "typeOperatorAssignmentCompound_pass.mt");
        addOutputVerificationTest("Type Operator Logical Short Circuit",
                        passPath + "typeOperatorLogicalShortCircuit_pass.mt");
        addOutputVerificationTest("Bitwise Operators",
                        passPath + "bitwiseOperators_pass.mt");
        addOutputVerificationTest("Modifier Bitwise Test",
                        passPath + "modifierTest_pass.mt");

        // === OVERLOADING TESTS (5 tests) ===
        addOutputVerificationTest("Type Overload Constructor",
                        passPath + "typeOverloadConstructor_pass.mt");
        addOutputVerificationTest("Type Overload Generic",
                        passPath + "typeOverloadGeneric_pass.mt");

        // === ADVANCED TYPE FEATURES (8 tests) ===
        addOutputVerificationTest("Type Flow Sensitive",
                        passPath + "typeFlowSensitive_pass.mt");
        addOutputVerificationTest("Type Intersection Type",
                        passPath + "typeIntersectionType_pass.mt");
        addOutputVerificationTest("Type Structural Typing",
                        passPath + "typeStructuralTyping_pass.mt");
        addOutputVerificationTest("Type Type Guard",
                        passPath + "typeTypeGuard_pass.mt");
        addOutputVerificationTest("Type Union Type",
                        passPath + "typeUnionType_pass.mt");
        addOutputVerificationTest("Type Variance Contravariant",
                        passPath + "typeVarianceContravariant_pass.mt");
        addOutputVerificationTest("Type Variance Covariant",
                        passPath + "typeVarianceCovariant_pass.mt");

        // === MIXED-MODE TESTS (4 tests) ===
        addOutputVerificationTest("Type Mixed Circular Dependency",
                        passPath + "typeMixedCircularDependency_pass.mt");
        addOutputVerificationTest("Type Mixed Native Method",
                        passPath + "typeMixedNativeMethod_pass.mt");
        addOutputVerificationTest("Type Mixed Reflection",
                        passPath + "typeMixedReflection_pass.mt");
        addOutputVerificationTest("Type Mixed Serialization",
                        passPath + "typeMixedSerialization_pass.mt");

        // === ADDITIONAL ERROR TESTS (19 tests) ===
        // === Escape-hatch edge cases (Tier B) — paths with `// skip validation` ===
        addTestFromFile("Array Mixed Format Mismatch Error",
                        errorPath + "typeArrayMixedFormatMismatch_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Auto-Box Object To Wrong Primitive Error",
                        errorPath + "typeAutoBoxObjectToWrongPrimitive_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Generic Return Null Violates Bound Error",
                        errorPath + "typeGenericReturnNullViolatesBound_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Static Method Same-File Wrong Type Return Error",
                        errorPath + "staticMethodSameFileWrongTypeReturn_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Array Literal Incompatible Element Error",
                        errorPath + "typeArrayLiteralIncompatibleElement_error.mt",
                        TestType::ERROR_EXPECTED);

        // === Advanced-features error coverage (Tier C) ===
        addTestFromFile("Structural Incompatible Class Error",
                        errorPath + "typeStructuralIncompatibleClass_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Subclass Method on Base Variable Error",
                        errorPath + "typeSubclassMethodOnBaseVar_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Missing Interface Method Error",
                        errorPath + "typeMissingInterfaceMethod_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Nullable Member Access Without Check Error",
                        errorPath + "typeNullableMemberAccessWithoutCheck_error.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Type Array Covariance Error",
                        errorPath + "typeArrayCovariance_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Type Array Element Assignment Error",
                        errorPath + "typeArrayElementAssignment_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Type Array Length Boundary Error",
                        errorPath + "typeArrayLengthBoundary_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Type Bounds Lower Violation Error",
                        errorPath + "typeBoundsLowerViolation_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Type Bounds Multiple Violation Error",
                        errorPath + "typeBoundsMultipleViolation_error.mt",
                        TestType::ERROR_EXPECTED,
                        "does not satisfy 'T extends Cloneable'");
        addTestFromFile("Type Bounds Upper Violation Error",
                        errorPath + "typeBoundsUpperViolation_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Type argument 'Text' of 'BoundedBox<Text>' does not satisfy 'T extends Comparable<T>'");
        addTestFromFile("Type Error Message Detailed Error",
                        errorPath + "typeErrorMessageDetailed_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Type Generic Array Creation Error",
                        errorPath + "typeGenericArrayCreation_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Type Inheritance Abstract Method Error",
                        errorPath + "typeInheritanceAbstractMethod_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Type Inheritance Final Override Error",
                        errorPath + "typeInheritanceFinalOverride_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Type Inheritance Method Override Invariant Error",
                        errorPath + "typeInheritanceMethodOverrideInvariant_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Type Inheritance Protected Access Error",
                        errorPath + "typeInheritanceProtectedAccess_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Type Interface Contravariant Param Error",
                        errorPath + "typeInterfaceContravariantParam_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Type Interface Method Signature Error",
                        errorPath + "typeInterfaceMethodSignature_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Type Interface Multiple Conflict Error",
                        errorPath + "typeInterfaceMultipleConflict_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Type Lambda Return Type Mismatch Error",
                        errorPath + "typeLambdaReturnTypeMismatch_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Type Mixed Void Misuse Error",
                        errorPath + "typeMixedVoidMisuse_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Type Nullable Primitive Error",
                        errorPath + "typeNullablePrimitive_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Type Operator Bitwise Error",
                        errorPath + "typeOperatorBitwise_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Type Operator Comparison Error",
                        errorPath + "typeOperatorComparison_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Type Overload Ambiguous Error",
                        errorPath + "typeOverloadAmbiguous_error.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Namespace Return Types Mismatch Error",
                        errorPath + "namespaceReturnTypesMismatch.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Namespace Return Types Wrong Class Error",
                        errorPath + "namespaceReturnTypesWrongClass.mt",
                        TestType::ERROR_EXPECTED);

        // Error tests (expected to fail)
        addTestFromFile("Different Type Assignment Error",
                        errorPath + "differentTypeAssignmentError.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Complex Type Checking Invalid Assignment",
                        errorPath + "complexTypeCheckingInvalidAssignment.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Declaration Type Checking Invalid",
                        errorPath + "declarationTypeCheckingInvalid.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Declaration Type Checking Mixed Invalid",
                        errorPath + "declarationTypeCheckingMixedInvalid.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Function Parameter Type Mismatch Int For String",
                        errorPath + "functionParameterTypeMismatchIntForString.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Function Parameter Type Mismatch String For Int",
                        errorPath + "functionParameterTypeMismatchStringForInt.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Function Parameter Type Mismatch Bool For Object",
                        errorPath + "functionParameterTypeMismatchBoolForObject.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Function Parameter Wrong Order",
                        errorPath + "functionParameterWrongOrder.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Function Parameter Float Conversion String Error",
                        errorPath + "functionParameterFloatConversionStringError.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Method Parameter Type Checking Wrong",
                        errorPath + "methodParameterTypeCheckingWrong.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Inline Method Call Wrong Argument (MYT-393)",
                        errorPath + "myt393InlineMethodCallWrongArgument_error.mt",
                        TestType::ERROR_EXPECTED, "expects int but got string");
        addTestFromFile("Constructor Parameter Type Checking Wrong Order",
                        errorPath + "constructorParameterTypeCheckingWrongOrder.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Function Return Type Mismatch String To Bool",
                        errorPath + "functionReturnTypeMismatchStringToBool.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Function Return Type Mismatch Int To String",
                        errorPath + "functionReturnTypeMismatchIntToString.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Function Return Type Mismatch Float To Bool",
                        errorPath + "functionReturnTypeMismatchFloatToBool.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Function Return Type Mismatch Bool To String",
                        errorPath + "functionReturnTypeMismatchBoolToString.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Function Return Type Mismatch Method Int To String",
                        errorPath + "functionReturnTypeMismatchMethodIntToString.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Object Return Types Method Mismatch",
                        errorPath + "objectReturnTypesMethodMismatch.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Object Return Types Wrong Object Type",
                        errorPath + "objectReturnTypesWrongObjectType.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Object Return Types Static Method Mismatch",
                        errorPath + "objectReturnTypesStaticMethodMismatch.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Invalid Reassignment Chains",
                        errorPath + "invalidReassignmentChains.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Mixed Type Chain Assignment Error",
                        errorPath + "mixedTypeChainAssignmentError.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Type Conversion Failure Boundary Tests",
                        errorPath + "typeConversionFailureBoundaryTests.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Boolean Conversion Boundary Error",
                        errorPath + "booleanConversionBoundaryError.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Numeric Overflow Boundary Error",
                        errorPath + "numericOverflowBoundaryError.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Array To Scalar Conversion Error",
                        errorPath + "arrayToScalarConversionError.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Null To Non-Nullable Conversion Error",
                        errorPath + "nullToNonNullableConversionError.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Function Type Conversion Boundary Error",
                        errorPath + "functionTypeConversionBoundaryError.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Incompatible Class Conversion Error",
                        errorPath + "incompatibleClassConversionError.mt",
                        TestType::ERROR_EXPECTED);

        // Naming convention error tests
        addTestFromFile("Function Naming Convention Error",
                        errorPath + "functionNamingConventionError.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Method Naming Convention Error",
                        errorPath + "methodNamingConventionError.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Static Method Naming Convention Error",
                        errorPath + "staticMethodNamingConventionError.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Mixed Naming Convention Errors",
                        errorPath + "mixedNamingConventionErrors.mt",
                        TestType::ERROR_EXPECTED);

        // === NEW EDGE CASE ERROR TESTS ===
        // Advanced type system error scenarios

        addTestFromFile("Float To Int Conversion Error",
                        errorPath + "floatToIntConversion.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Lambda Contravariance Error",
                        errorPath + "lambdaContravariance.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Type Inference Ambiguity Error",
                        errorPath + "typeInferenceAmbiguity.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Boolean To Numeric Conversion Error",
                        errorPath + "booleanToNumericError.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Numeric Overflow Error",
                        errorPath + "numericOverflowError.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("String To Numeric Conversion Error",
                        errorPath + "stringToNumericError.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Mixed Type Comparison Error",
                        errorPath + "mixedTypeComparisonError.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Jagged Array Mismatch Error",
                        errorPath + "jaggedArrayMismatch.mt",
                        TestType::ERROR_EXPECTED);

        // === MYT-600: writes to fields are type-checked ===
        addOutputVerificationTest("MYT-600 Field Stores Accepted",
                        passPath + "myt600FieldStoresAccepted.mt");
        addTestFromFile("MYT-600 Field Store obj.f",
                        errorPath + "myt600FieldMemberStore.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign Tag to Num");
        addTestFromFile("MYT-600 Field Store Through Generic Receiver",
                        errorPath + "myt600FieldGenericReceiver.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign Tag to Num");
        addTestFromFile("MYT-600 Field Store Type Argument Mismatch",
                        errorPath + "myt600FieldTypeArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign Bx<Tag> to Bx<Num>");
        addTestFromFile("MYT-600 Field Store this.f",
                        errorPath + "myt600FieldThisStore.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign Tag to Num");
        addTestFromFile("MYT-600 Field Store Unqualified",
                        errorPath + "myt600FieldUnqualifiedStore.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign Tag to Num");
        addTestFromFile("MYT-600 Field Store Inherited Unqualified",
                        errorPath + "myt600FieldInheritedStore.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign Tag to Num");
        addTestFromFile("MYT-600 Field Store super.f",
                        errorPath + "myt600FieldSuperStore.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign Tag to Num");
        addTestFromFile("MYT-600 Field Store C::F",
                        errorPath + "myt600FieldStaticStore.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign Tag to Num");
        addTestFromFile("MYT-600 Field Initializer",
                        errorPath + "myt600FieldInitializer.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign Tag to Num");
        addTestFromFile("MYT-600 Static Field Initializer",
                        errorPath + "myt600FieldStaticInitializer.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign Tag to Num");
        addTestFromFile("MYT-600 Field Store arr[i].f",
                        errorPath + "myt600FieldArrayElementStore.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign Tag to Num");

        // === MYT-604: a literal null needs a nullable field ===
        addOutputVerificationTest("MYT-604 Null Into Nullable And Type-Parameter Fields",
                        passPath + "myt604NullableFieldStores.mt");
        addTestFromFile("MYT-604 Null Into Non-Nullable Field: Object Write",
                        errorPath + "myt604NullIntoFieldObjWrite.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign null to non-nullable type");
        addTestFromFile("MYT-604 Null Into Non-Nullable Field: this.f Write",
                        errorPath + "myt604NullIntoFieldThisWrite.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign null to non-nullable type");
        addTestFromFile("MYT-604 Null Into Non-Nullable Field: Unqualified Write",
                        errorPath + "myt604NullIntoFieldUnqualified.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign null to non-nullable type");
        addTestFromFile("MYT-604 Null Into Non-Nullable Field: Initializer",
                        errorPath + "myt604NullIntoFieldInitializer.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign null to non-nullable type");
        addTestFromFile("MYT-604 Null Into Non-Nullable Field: Static Field Write",
                        errorPath + "myt604NullIntoStaticField.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign null to non-nullable type");
        addTestFromFile("MYT-604 Null Into Non-Nullable Field: Generic-Typed Field",
                        errorPath + "myt604NullIntoGenericField.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign null to non-nullable type");
        addTestFromFile("MYT-604 Null Into Non-Nullable Field: Bounded Type Parameter Field",
                        errorPath + "myt604NullIntoBoundedTypeParamField.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign null to non-nullable type");

        // === MYT-604: an unqualified write is checked against the field it stores to ===
        addOutputVerificationTest("MYT-604 Field Write Not Checked Against Same-Named Global",
                        passPath + "myt604FieldShadowsGlobalReassign.mt");
        addOutputVerificationTest("MYT-604 Null Into Nullable Field Beside Same-Named Global",
                        passPath + "myt604NullableFieldUnqualifiedNull.mt");
        addTestFromFile("MYT-604 Field Write Mismatch Despite Same-Named Global",
                        errorPath + "myt604FieldVsGlobalTypeMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign Num to Tag");

        // === MYT-604: constructor parameters are typed ===
        addOutputVerificationTest("MYT-604 Typed Constructor Parameters",
                        passPath + "myt604CtorTypedParams.mt");
        addTestFromFile("MYT-604 Constructor Auto-Binding Type Mismatch",
                        errorPath + "myt604CtorAutoBindMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign Tag to Num");
        addTestFromFile("MYT-604 Constructor Parameter Into Field Mismatch",
                        errorPath + "myt604CtorThisFieldMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign Tag to Num");
        addTestFromFile("MYT-604 Nullable Constructor Parameter Dereference",
                        errorPath + "myt604CtorNullableParamDeref.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'v' on nullable receiver");

        // === MYT-606: int and float literal elements join to float[] ===
        addOutputVerificationTest("MYT-606 Int/Float Literal Is A float[]",
                        passPath + "myt606LiteralIntFloatJoin.mt");
        // MYT-611: the element check now reports the float itself; the pin
        // was "cannot assign float[] to int[]" (the whole-literal check).
        addTestFromFile("MYT-606 Int/Float Literal Rejected For int[]",
                        errorPath + "myt606IntArrayFromFloatLiteral.mt",
                        TestType::ERROR_EXPECTED,
                        "Array literal type mismatch: expected 'int' but got 'float' at index 1");

        // === MYT-608: a typed statement always declares (shadows a global) ===
        addOutputVerificationTest("MYT-608 Typed Declaration Shadows A Global",
                        passPath + "myt608TypedDeclShadowsGlobal.mt");
        addTestFromFile("MYT-608 Same-Scope Redeclaration Still Rejected",
                        errorPath + "myt608SameScopeRedeclare.mt",
                        TestType::ERROR_EXPECTED,
                        "Variable 'a' is already defined in this scope");

        // === MYT-609: type-inferred locals; every store checked against the declared type ===
        addOutputVerificationTest("MYT-609 Inferred Locals Have Their Initializer's Type",
                        passPath + "myt609InferredLocalTypes.mt");
        addOutputVerificationTest("MYT-609 Interface Call Result Has Its Declared Type",
                        passPath + "myt609InferredInterfaceCallLocal.mt");
        addTestFromFile("MYT-609 Inferred Int Local Rejects A String",
                        errorPath + "myt609InferredLocalStringStore.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign string to int");
        addTestFromFile("MYT-609 Typed Int Local Rejects A String",
                        errorPath + "myt609TypedLocalStringStore.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign string to int");
        addTestFromFile("MYT-609 Int Global Rejects A String",
                        errorPath + "myt609GlobalStringStore.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign string to int");
        addTestFromFile("MYT-609 Float Store Into Int Local Rejected",
                        errorPath + "myt609FloatToIntStore.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign float to int");
        addTestFromFile("MYT-609 Inferred Object Local Keeps Its Class",
                        errorPath + "myt609InferredLocalClassMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign Tag to Num");
        addTestFromFile("MYT-609 Null Initializer Cannot Be Inferred",
                        errorPath + "myt609InferNullLocal.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot infer type for local variable 'x'");
        addTestFromFile("MYT-609 Void Call Initializer Cannot Be Inferred",
                        errorPath + "myt609InferVoidCallLocal.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot use the result of 'nothing()' as a value: it returns void");

        // === MYT-611: a box compares with a variable of its primitive ===
        addOutputVerificationTest("MYT-611 Box Ordered Against An Int Or Float Variable",
                        passPath + "myt611BoxCompareWithIntVariable.mt");
        addOutputVerificationTest("MYT-611 Box Equals A Variable Of Its Primitive",
                        passPath + "myt611BoxEqualsPrimitiveVariable.mt");
        addTestFromFile("MYT-611 Comparison Error Names The Operator",
                        errorPath + "myt611CompareOperatorNameInError.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot apply '<' to Thing and int");
        addTestFromFile("MYT-611 Non-Box Object Equals Int Rejected",
                        errorPath + "myt611ObjectEqualsIntRejected.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot apply '==' to Thing and int");

        // === MYT-611: a void call cannot initialize an inferred local, wherever the method is declared ===
        addTestFromFile("MYT-611 Void Method Declared Later In The Class",
                        errorPath + "myt611VoidInstanceMethodLaterDeclared.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot use the result of 'later()' as a value: it returns void");
        addTestFromFile("MYT-611 Void Method Called By Its Bare Name",
                        errorPath + "myt611VoidBareInstanceMethodCall.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot use the result of 'later()' as a value: it returns void");
        addTestFromFile("MYT-611 Inherited Void Method",
                        errorPath + "myt611VoidInheritedMethodInferred.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot use the result of 'quiet()' as a value: it returns void");
        addTestFromFile("MYT-611 Void Method Through An Interface",
                        errorPath + "myt611VoidInterfaceMethodInferred.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot use the result of 'go()' as a value: it returns void");
        addOutputVerificationTest("MYT-611 Later-Declared Method Types An Inferred Local",
                        passPath + "myt611LaterDeclaredMethodInferred.mt");

        // === MYT-612: a void call has no value anywhere a value is needed ===
        addTestFromFile("MYT-612 Void Call As Declaration",
                        errorPath + "myt612VoidAsDeclaration.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot use the result of 'quiet()' as a value: it returns void");
        addTestFromFile("MYT-612 Void Call As Object Declaration",
                        errorPath + "myt612VoidAsObjectDeclaration.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot use the result of 'quiet()' as a value: it returns void");
        addTestFromFile("MYT-612 Void Call As Reassignment",
                        errorPath + "myt612VoidAsReassignment.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot use the result of 'quiet()' as a value: it returns void");
        addTestFromFile("MYT-612 Void Call As Argument",
                        errorPath + "myt612VoidAsArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot use the result of 'quiet()' as a value: it returns void");
        addTestFromFile("MYT-612 Void Call As Native Argument",
                        errorPath + "myt612VoidAsNativeArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot use the result of 'quiet()' as a value: it returns void");
        addTestFromFile("MYT-612 Void Call As Return",
                        errorPath + "myt612VoidAsReturn.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot use the result of 'quiet()' as a value: it returns void");
        addTestFromFile("MYT-612 Void Call As Field Store",
                        errorPath + "myt612VoidAsFieldStore.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot use the result of 'quiet()' as a value: it returns void");
        addTestFromFile("MYT-612 Void Call As Array Element",
                        errorPath + "myt612VoidAsArrayElement.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot use the result of 'quiet()' as a value: it returns void");
        addTestFromFile("MYT-612 Void Call As Array Literal Element",
                        errorPath + "myt612VoidAsArrayLiteralElement.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot use the result of 'quiet()' as a value: it returns void");
        addTestFromFile("MYT-612 Void Call As Ternary Branch",
                        errorPath + "myt612VoidAsTernaryBranch.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot use the result of 'quiet()' as a value: it returns void");
        addTestFromFile("MYT-612 Void Call As Method Argument",
                        errorPath + "myt612VoidAsMethodArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot use the result of 'quiet()' as a value: it returns void");
        addTestFromFile("MYT-612 Void Call As Constructor Argument",
                        errorPath + "myt612VoidAsConstructorArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot use the result of 'quiet()' as a value: it returns void");

        // === MYT-748: a void call is a statement and nothing else ===
        for (const std::string place : {"Interpolation", "Concat", "CompoundConcat", "Equality", "Not", "Condition",
                                        "And", "Cast", "IsClassOf", "Switch", "Match", "Receiver", "Sum", "Throw"})
        {
            addTestFromFile("MYT-748 Void Call As A Value: " + place, errorPath + "voidValue" + place + ".mt",
                            TestType::ERROR_EXPECTED, "Cannot use the result of 'quiet()' as a value: it returns void");
        }
        addTestFromFile("MYT-748 Void Call As A Value: Method", errorPath + "voidValueMethod.mt",
                        TestType::ERROR_EXPECTED, "Cannot use the result of 'ring()' as a value: it returns void");
        addOutputVerificationTest("MYT-748 Void Call Statements", passPath + "voidCallStatements.mt");
        addMtcRoundTripTest("MYT-748 Void Call Statements (.mtc)", passPath + "voidCallStatements.mt");

        // === MYT-612: `==` between references follows Java's rule ===
        addOutputVerificationTest("MYT-612 Parent And Child References Compare",
                        passPath + "myt612ParentChildRefEquality.mt");
        addTestFromFile("MYT-612 Unrelated Classes Do Not Compare",
                        errorPath + "myt612UnrelatedClassEquality.mt",
                        TestType::ERROR_EXPECTED,
                        "Invalid operation: cannot apply '==' to Dog and Car");
        addTestFromFile("MYT-612 Final Class And Foreign Interface Do Not Compare",
                        errorPath + "myt612FinalClassInterfaceEquality.mt",
                        TestType::ERROR_EXPECTED,
                        "Invalid operation: cannot apply '==' to Rock and Named");

        // === MYT-612: inference and the compiler agree on box arithmetic ===
        addOutputVerificationTest("MYT-612 Box Arithmetic Inferred As The Compiler Emits It",
                        passPath + "myt612BoxArithmeticInference.mt");

        // === MYT-613: `return <value>;` where there is nothing to return to ===
        addTestFromFile("MYT-613 Value Returned From A Void Function",
                        errorPath + "myt613ReturnValueFromVoidFunction.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot return a value from a function with return type 'void'");
        addTestFromFile("MYT-613 Value Returned From A Void Method",
                        errorPath + "myt613ReturnValueFromVoidMethod.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot return a value from a function with return type 'void'");
        addTestFromFile("MYT-613 Value Returned From A Constructor",
                        errorPath + "myt613ReturnValueFromConstructor.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot return a value from a constructor");
        addOutputVerificationTest("MYT-613 Bare Returns Still Compile",
                        passPath + "myt613BareReturnsCompile.mt");

        // === MYT-649: an object goes into a primitive slot only as its box, and is unboxed there ===
        // (any object went into a string variable, field or element, and any object
        // was a primitive method argument; primitive array elements were not checked)
        addTestFromFile("MYT-649 Object To String At Top Level",
                        errorPath + "myt649ObjectToStringTopLevel.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign object to string");
        addTestFromFile("MYT-649 Object To String Local",
                        errorPath + "myt649ObjectToStringLocal.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign object to string");
        addTestFromFile("MYT-649 Object Reassigned To A String",
                        errorPath + "myt649ObjectToStringReassign.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign object to string");
        addTestFromFile("MYT-649 Object Stored Into A String Field",
                        errorPath + "myt649ObjectToStringField.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign object to string");
        addTestFromFile("MYT-649 String Field Initialized With An Object",
                        errorPath + "myt649ObjectToStringFieldInit.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign object to string");
        addTestFromFile("MYT-649 Object Stored Into A String Array Element",
                        errorPath + "myt649ObjectToStringArrayElement.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign object to string");
        addTestFromFile("MYT-649 Class Mirror To String",
                        errorPath + "myt649ClassHandleToString.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign object to string");
        addTestFromFile("MYT-649 Object-Typed Value To String",
                        errorPath + "myt649ObjectTypedToString.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign object to string");
        addTestFromFile("MYT-649 Type Parameter Value To String Local",
                        errorPath + "myt649TypeParamToString.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign object to string");
        addTestFromFile("MYT-649 Type Parameter Value To String Field",
                        errorPath + "myt649TypeParamToStringField.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign object to string");
        addTestFromFile("MYT-649 Int Box To String",
                        errorPath + "myt649WrongBoxToString.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign object to string");
        addTestFromFile("MYT-649 Object Stored Into An Int Array Element",
                        errorPath + "myt649ObjectToIntArrayElement.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign object to int");
        addTestFromFile("MYT-649 Int Stored Into A String Array Element",
                        errorPath + "myt649IntToStringArrayElement.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign int to string");
        addTestFromFile("MYT-649 Float Stored Into An Int Array Element",
                        errorPath + "myt649FloatToIntArrayElement.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign float to int");
        addTestFromFile("MYT-649 Array Stored Into A String Array Element",
                        errorPath + "myt649ArrayToStringArrayElement.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign array to string");
        addTestFromFile("MYT-649 Object Argument For A String Method Parameter",
                        errorPath + "myt649ObjectToStringMethodParam.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'show' parameter 1 expects string but got object");
        addTestFromFile("MYT-649 Object Argument For An Int Method Parameter",
                        errorPath + "myt649ObjectToIntMethodParam.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'add' parameter 1 expects int but got object");
        addTestFromFile("MYT-649 Object Argument For A String Static Method Parameter",
                        errorPath + "myt649ObjectToStringStaticMethodParam.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'Util::show' parameter 1 expects string but got object");
        addTestFromFile("MYT-649 Int Box Argument For A String Method Parameter",
                        errorPath + "myt649WrongBoxToStringMethodParam.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'show' parameter 1 expects string but got object");
        addOutputVerificationTest("MYT-649 String Box Into Every String Slot",
                        passPath + "myt649StringBoxToString.mt");
        addOutputVerificationTest("MYT-649 Int Float Bool Boxes Into Primitive Slots",
                        passPath + "myt649PrimitiveBoxesToSlots.mt");

        // === A long chain of binary operations is inferred once per operation ===
        // (it was 2^n: this file did not finish compiling)
        addOutputVerificationTest("Long Binary Operation Chains Compile In Linear Time",
                        passPath + "longBinaryChainCompiles.mt");

        // === A call to a builtin native has the native's return type ===
        addOutputVerificationTest("Native Return Types Convert",
                        passPath + "nativeReturnTypes.mt");
        addTestFromFile("Native Int Result Into A String",
                        errorPath + "nativeReturnTypeIntToString.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign int to string");
        addTestFromFile("Native Void Result Used As A Value",
                        errorPath + "nativeVoidResultUsed.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot use the result of 'print()' as a value: it returns void");

        // === MYT-724: a promise is an Object, and nothing else ===
        addTestFromFile("MYT-724 A Promise Is Not Its Result",
                        errorPath + "myt724PromiseToOtherClass_error.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot assign Promise<Done> to Done");
        // === MYT-720: null goes into no primitive, `string` included ===
        addTestFromFile("MYT-720 Null To A String Variable",
                        errorPath + "myt720NullToStringVar.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign null to primitive type 'string'. Use the box type");
        addTestFromFile("MYT-720 Null Reassigned To A String",
                        errorPath + "myt720NullToStringReassign.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign null to primitive type 'string'. Use the box type");
        addTestFromFile("MYT-720 Null To A String Field",
                        errorPath + "myt720NullToStringField.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign null to primitive type 'string'. Use the box type");
        addTestFromFile("MYT-720 Null Initializes A String Field",
                        errorPath + "myt720NullToStringFieldInit.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign null to primitive type 'string'. Use the box type");
        addTestFromFile("MYT-720 Null To A String Array Element",
                        errorPath + "myt720NullToStringElement.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign null to primitive type 'string'. Use the box type and declare the array as 'String?[]'");
        addTestFromFile("MYT-720 Null To An Int Variable",
                        errorPath + "myt720NullToIntVar.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign null to primitive type 'int'. Use the box type");
        addTestFromFile("MYT-720 Null To A Bool Field",
                        errorPath + "myt720NullToBoolField.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign null to primitive type 'bool'. Use the box type");
        addTestFromFile("MYT-720 Null To A String Parameter",
                        errorPath + "myt720NullToStringParam.mt",
                        TestType::ERROR_EXPECTED,
                        "use the box type 'String?' to allow null");
        addTestFromFile("MYT-720 Null To A String Constructor Parameter",
                        errorPath + "myt720NullToCtorParam.mt",
                        TestType::ERROR_EXPECTED,
                        "use the box type 'String?' to allow null");
        addTestFromFile("MYT-720 Null Returned As A String",
                        errorPath + "myt720NullToReturn.mt",
                        TestType::ERROR_EXPECTED,
                        "Use the box type 'String?' to allow null returns");
        addTestFromFile("MYT-720 Ternary Null To An Int",
                        errorPath + "myt720TernaryNullToInt.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign null to primitive type 'int'");
        addTestFromFile("MYT-720 Ternary Null To A String Argument",
                        errorPath + "myt720TernaryNullToStringArg.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot pass nullable value to non-nullable parameter 1 of 'show'");
        addTestFromFile("MYT-720 Ternary Null Returned As A String",
                        errorPath + "myt720TernaryNullToStringReturn.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot return nullable value");
        addOutputVerificationTest("MYT-720 The Box Types Hold Null",
                        passPath + "myt720BoxHoldsNull.mt");
        addOutputVerificationTest("MYT-720 Primitives Without An Initializer",
                        passPath + "myt720PrimitiveDefaults.mt");
        addOutputVerificationTest("MYT-720 Primitives Without An Initializer, Hot",
                        passPath + "myt720DefaultsHot.mt");
        addOutputVerificationTest("MYT-720 A String Compared With Null",
                        passPath + "myt720StringNullCompare.mt");

        // Arguments of a method whose class is declared below the call: they
        // were checked only for a class already compiled.
        addOutputVerificationTest("Method Of A Later Class: Arguments",
                        passPath + "lateClassMethodArguments.mt");
        addTestFromFile("Method Of A Later Class: Null Argument",
                        errorPath + "lateClassMethodNullArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot pass nullable value to non-nullable parameter 1 of 'put'");
        addTestFromFile("Method Of A Later Class: Wrong Argument Type",
                        errorPath + "lateClassMethodArgumentType.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'put' parameter 1 expects Apple but got Pear");
        addTestFromFile("Method Of A Later Class: Inherited Method",
                        errorPath + "lateClassMethodInheritedArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'put' parameter 1 expects Apple but got Pear");

        // An assignment that is read has the type of its target.
        addTestFromFile("Value Of An Assignment To A Variable",
                        errorPath + "assignmentValueType.mt", TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign int to string");
        addTestFromFile("Value Of An Assignment To An Element",
                        errorPath + "elementAssignmentValueType.mt", TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign int to bool");
        addTestFromFile("Value Of An Assignment To A Field",
                        errorPath + "fieldAssignmentValueType.mt", TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign float to int");

        addPrimitiveToObjectTests();
        addTextOfPlusTests();
        addOperatorTableTests();
        addConditionalTypeTests();
    }

    void TypeCheckingTestSuite::addConditionalTypeTests()
    {
        // MYT-744: `c ? a : b` has one type, and each branch is checked at its
        // own place against what the value is used for.
        addOutputVerificationTest("MYT-744 Types Of Conditional Expressions",
                        passPath + "myt744ConditionalTypes.mt");
        addMtcRoundTripTest("MYT-744 Types Of Conditional Expressions (.mtc)",
                        passPath + "myt744ConditionalTypes.mt");
        addTestFromFile("MYT-744 Conditional: A Declaration",
                        errorPath + "myt744ConditionalLocalClass.mt", TestType::ERROR_EXPECTED,
                        "myt744ConditionalLocalClass.mt:17:28: Type mismatch: cannot assign Dog to Cat");
        addTestFromFile("MYT-744 Conditional: An Assignment",
                        errorPath + "myt744ConditionalAssignment.mt", TestType::ERROR_EXPECTED,
                        "myt744ConditionalAssignment.mt:18:30: Type mismatch: cannot assign Dog to Cat");
        addTestFromFile("MYT-744 Conditional: An Argument",
                        errorPath + "myt744ConditionalArgument.mt", TestType::ERROR_EXPECTED,
                        "myt744ConditionalArgument.mt:18:33: Function 'pet' parameter 1 expects Cat but got Dog");
        addTestFromFile("MYT-744 Conditional: A Method Argument",
                        errorPath + "myt744ConditionalMethodArgument.mt", TestType::ERROR_EXPECTED,
                        "myt744ConditionalMethodArgument.mt:18:44: Method 'pet' parameter 1 expects Cat but got Dog");
        addTestFromFile("MYT-744 Conditional: A Constructor Argument",
                        errorPath + "myt744ConditionalConstructorArgument.mt", TestType::ERROR_EXPECTED,
                        "myt744ConditionalConstructorArgument.mt:18:38: Constructor parameter 1 expects Cat but got Dog");
        addTestFromFile("MYT-744 Conditional: A Return",
                        errorPath + "myt744ConditionalReturn.mt", TestType::ERROR_EXPECTED,
                        "myt744ConditionalReturn.mt:17:58: Type mismatch: cannot assign Dog to Cat");
        addTestFromFile("MYT-744 Conditional: A Field",
                        errorPath + "myt744ConditionalField.mt", TestType::ERROR_EXPECTED,
                        "myt744ConditionalField.mt:19:67: Type mismatch: cannot assign Dog to Cat");
        addTestFromFile("MYT-744 Conditional: An Element",
                        errorPath + "myt744ConditionalElement.mt", TestType::ERROR_EXPECTED,
                        "myt744ConditionalElement.mt:18:28: Type mismatch: cannot assign Dog to Cat");
        addTestFromFile("MYT-744 Conditional: An Array Literal",
                        errorPath + "myt744ConditionalLiteral.mt", TestType::ERROR_EXPECTED,
                        "myt744ConditionalLiteral.mt:17:10: Array literal type mismatch: expected 'Animal' but got 'Car' at index 0");
        addTestFromFile("MYT-744 Conditional: A Lambda Result",
                        errorPath + "myt744ConditionalLambdaResult.mt", TestType::ERROR_EXPECTED,
                        "myt744ConditionalLambdaResult.mt:17:25: Cannot return nullable value from function with non-nullable return type 'int'");
        addTestFromFile("MYT-744 Conditional: A Nested Conditional",
                        errorPath + "myt744ConditionalNested.mt", TestType::ERROR_EXPECTED,
                        "myt744ConditionalNested.mt:17:59: Type mismatch: cannot assign Dog to Cat");
        addTestFromFile("MYT-744 Conditional: An Int And A String",
                        errorPath + "myt744ConditionalNoCommonType.mt", TestType::ERROR_EXPECTED,
                        "myt744ConditionalNoCommonType.mt:17:12: The branches of a conditional expression have no common type: int and string");
        addTestFromFile("MYT-744 Conditional: An Int And An Object",
                        errorPath + "myt744ConditionalPrimitiveObject.mt", TestType::ERROR_EXPECTED,
                        "myt744ConditionalPrimitiveObject.mt:17:17: The branches of a conditional expression have no common type: Dog and int");
        addTestFromFile("MYT-744 Conditional: A Primitive For A Box",
                        errorPath + "myt744ConditionalBoxedFloat.mt", TestType::ERROR_EXPECTED,
                        "myt744ConditionalBoxedFloat.mt:17:18: Type mismatch: cannot assign primitive int to object type Float");
        addTestFromFile("MYT-744 Conditional: A Box That May Be Null",
                        errorPath + "myt744ConditionalNullableBox.mt", TestType::ERROR_EXPECTED,
                        "myt744ConditionalNullableBox.mt:18:20: Cannot assign nullable value to non-nullable type 'int'");
        addTestFromFile("MYT-744 Result Of A Generic Call Stored Into An Element",
                        errorPath + "myt744GenericCallElement.mt", TestType::ERROR_EXPECTED,
                        "myt744GenericCallElement.mt:19:9: Type mismatch: cannot assign Dog to Cat");

        // === MYT-748: isClassOf names a type that exists ===
        addOutputVerificationTest("MYT-748 Known Types Of Tests", passPath + "myt748KnownTypesOfTests.mt");
        addMtcRoundTripTest("MYT-748 Known Types Of Tests (.mtc)", passPath + "myt748KnownTypesOfTests.mt");
        addTestFromFile("MYT-748 Unknown Type Of A Test", errorPath + "myt748UnknownTypeOfTest.mt",
                        TestType::ERROR_EXPECTED, "Undefined type 'Missing'. Did you forget to import it?");
        addTestFromFile("MYT-748 Unknown Type Argument Of A Test",
                        errorPath + "myt748UnknownTypeArgumentOfTest.mt",
                        TestType::ERROR_EXPECTED, "Undefined type 'Missing'. Did you forget to import it?");
        addTestFromFile("MYT-749 Static Field Through A Subclass", errorPath + "staticFieldThroughSubclass.mt",
                        TestType::ERROR_EXPECTED, "Type mismatch: cannot assign int to string");
        for (const auto& [fixture, place] : std::vector<std::pair<std::string, std::string>>{
                 {"voidParameter", "A parameter"}, {"voidConstructorParameter", "A parameter"},
                 {"voidInterfaceParameter", "A parameter"}, {"voidField", "A field"}, {"voidStaticField", "A field"},
                 {"voidVariable", "A variable"}, {"voidElement", "An element of an array"}})
        {
            addTestFromFile("MYT-748 No Value Is void: " + fixture, errorPath + fixture + ".mt",
                            TestType::ERROR_EXPECTED, place + " cannot be void: only a function returns void");
        }
    }
}
