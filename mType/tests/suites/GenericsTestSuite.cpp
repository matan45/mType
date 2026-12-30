#include "GenericsTestSuite.hpp"
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "../../services/ScriptAPI.hpp"
#include "../../vm/runtime/utils/TypeArgResolution.hpp"

namespace tests::testSuite
{
    using namespace testFramework;

    void GenericsTestSuite::setupTests()
    {
        // Basic generic functionality tests
        addOutputVerificationTest("Basic Generic Class",
                        passPath + "basicGenericClass.mt");
        addOutputVerificationTest("castToTypeParam",
                        passPath + "castToTypeParamThrows.mt");
        addOutputVerificationTest("three Type Arg",
                       passPath + "threeTypeArgDropsArg.mt");
        addOutputVerificationTest("Multiple Type Parameters",
                        passPath + "multipleTypeParameters.mt");
        addOutputVerificationTest("Generic with Primitive Types",
                        passPath + "genericWithPrimitiveTypes.mt");
        // MYT-630 (item 3): one box class per fixture; they were never registered.
        addOutputVerificationTest("Int Type Argument",
                        passPath + "intTypeInGenerics.mt");
        addOutputVerificationTest("Bool Type Argument",
                        passPath + "boolTypeInGenerics.mt");
        addOutputVerificationTest("Float Type Argument",
                        passPath + "floatTypeInGenerics.mt");
        addOutputVerificationTest("String Type Argument",
                        passPath + "stringTypeInGenerics.mt");
        // MYT-360 regression guard — boxed-class form of `implements
        // Predicate<Int>` must keep working after primitive rejection landed.
        addOutputVerificationTest("Boxed Class In Implements Clause",
                        passPath + "boxedClassInImplementsClause.mt");
        addOutputVerificationTest("Generic Constructors",
                        passPath + "genericConstructors.mt");
        addOutputVerificationTest("Generic Method Overloading",
                        passPath + "genericMethodOverloading.mt");
        addOutputVerificationTest("Generic Null Handling",
                        passPath + "genericNullHandling.mt");
        addOutputVerificationTest("Generic Import Test",
                        passPath + "genericImportTest.mt");
        addOutputVerificationTest("HashMap HashSet Optimization",
                        passPath + "hashmapHashsetOptimization.mt");
        addOutputVerificationTest("HashMap Shape Specialization",
                        passPath + "hashmapShapeSpecialization.mt");
        addOutputVerificationTest("HashMap Shape Fallback - User Equals",
                        passPath + "hashmapShapeFallbackUserEquals.mt");
        addOutputVerificationTest("HashMap Shape Fallback - Parent Class",
                        passPath + "hashmapShapeFallbackParent.mt");
        addOutputVerificationTest("HashMap Shape Fallback - Many Fields",
                        passPath + "hashmapShapeFallbackManyFields.mt");
        addOutputVerificationTest("Float and String Wrapper Cache",
                        passPath + "floatStringWrapperCache.mt");
        addOutputVerificationTest("Generic Nullable Return Substitution",
                        passPath + "genericNullableReturnSubstitution.mt");

        // Stress tests for deeply nested generics
        addOutputVerificationTest("Deeply Nested Generics Stress Test",
                        passPath + "deeplyNestedGenericsStressTest.mt");
        addOutputVerificationTest("Generic Complexity Stress Test",
                        passPath + "genericComplexityStressTest.mt");

        // Static generic method tests
        addOutputVerificationTest("Static Generic Methods",
                        passPath + "staticGenericMethods.mt");
        addOutputVerificationTest("Static Generic Method Parameterless",
                        passPath + "staticGenericMethodParameterless.mt");
        addOutputVerificationTest("Mixed Static Generic Methods",
                        passPath + "mixedStaticGenericMethods.mt");
        addOutputVerificationTest("Static Generic Simple Returns",
                        passPath + "staticGenericSimpleReturns.mt");
        addOutputVerificationTest("Static Generic Simple Container",
                        passPath + "staticGenericSimpleContainer.mt");
        addOutputVerificationTest("Static Generic Collection Returns",
                        passPath + "staticGenericCollectionReturns.mt");
        addOutputVerificationTest("Static Generic Functional Interface Unify",
                        passPath + "staticGenericFunctionalInterfaceUnify.mt");

        // Instance generic method tests
        addOutputVerificationTest("Instance Generic Basic",
                        passPath + "instanceGenericBasic.mt");
        addOutputVerificationTest("Instance Generic Multiple Parameters",
                        passPath + "instanceGenericMultipleParams.mt");
        addOutputVerificationTest("Instance Generic Mixed Class Method",
                        passPath + "instanceGenericMixedClassMethod.mt");
        addOutputVerificationTest("Instance Generic Overloading",
                        passPath + "instanceGenericOverloading.mt");
        addOutputVerificationTest("Instance Generic Inheritance",
                        passPath + "instanceGenericInheritance.mt");
        addOutputVerificationTest("Instance Generic Null",
                        passPath + "instanceGenericNull.mt");
        addOutputVerificationTest("Instance Generic Complex Types",
                        passPath + "instanceGenericComplexTypes.mt");

        // Global generic function tests
        addOutputVerificationTest("Global Generic Functions",
                        passPath + "globalGenericFunctions.mt");
        addOutputVerificationTest("Global Generic Multiple Parameters",
                        passPath + "globalGenericMultipleParams.mt");

        // Exception handling tests
        addOutputVerificationTest("Try-Catch-Finally with Return",
                        passPath + "tryCatchFinallyWithReturn.mt");

        // Generic interface constraint tests
        addOutputVerificationTest("Constrained Class Generics",
                        passPath + "constrainedClassGenerics.mt");
        addOutputVerificationTest("Constrained Static Method Generics",
                        passPath + "constrainedStaticMethodGenerics.mt");
        addOutputVerificationTest("Constrained Global Functions",
                        passPath + "constrainedGlobalFunctions.mt");
        addOutputVerificationTest("Multiple Constrained Parameters",
                        passPath + "multipleConstrainedParameters.mt");
        addOutputVerificationTest("Constraint with Inheritance",
                        passPath + "constraintWithInheritance.mt");
        addOutputVerificationTest("Nested Constraints",
                        passPath + "constraintNested.mt");

        // === EDGE CASE TESTS - NEW ===
        // Advanced generic scenarios and edge cases

        addOutputVerificationTest("Array of Generic Types",
                        passPath + "arrayOfGenericTypes.mt");
        addOutputVerificationTest("Self-Referencing Constraints",
                        passPath + "selfReferencingConstraint.mt");
        addOutputVerificationTest("Nested Generic Arrays",
                        passPath + "nestedGenericArrays.mt");
        addOutputVerificationTest("Generic Tree Structure",
                        passPath + "genericTreeStructure.mt");
        addOutputVerificationTest("Type Parameter Propagation",
                        passPath + "typeParameterPropagation.mt");
        addOutputVerificationTest("Generic Inheritance with Super Access",
                        passPath + "genericInheritanceSuper.mt");
        addOutputVerificationTest("Nested Generic Inheritance",
                        passPath + "nestedGenericInheritance.mt");

        // === PARAMETER TYPE VALIDATION TESTS ===
        // These tests verify correct handling of all parameter types

        addOutputVerificationTest("Parameter Types - Primitives",
                        passPath + "parameterTypesPrimitive.mt");
        addOutputVerificationTest("Parameter Types - Arrays",
                        passPath + "parameterTypesArrays.mt");
        addOutputVerificationTest("Parameter Types - Objects",
                        passPath + "parameterTypesObjects.mt");
        addOutputVerificationTest("Parameter Types - Generics with Extends",
                        passPath + "parameterTypesGenericsExtends.mt");
        addOutputVerificationTest("Parameter Types - Promise<T>",
                        passPath + "parameterTypesPromise.mt");
        addOutputVerificationTest("Parameter Types - Mixed Types",
                        passPath + "parameterTypesMixed.mt");

        // === RETURN TYPE VALIDATION TESTS ===
        // These tests verify correct handling of all return types

        addOutputVerificationTest("Return Types - Primitives",
                        passPath + "returnTypesPrimitive.mt");
        addOutputVerificationTest("Return Types - Arrays",
                        passPath + "returnTypesArrays.mt");
        addOutputVerificationTest("Return Types - Objects",
                        passPath + "returnTypesObjects.mt");
        addOutputVerificationTest("Return Types - Generics",
                        passPath + "returnTypesGenerics.mt");
        addOutputVerificationTest("Return Types - Promise<T>",
                        passPath + "returnTypesPromise.mt");

        // === TYPE INFERENCE TESTS ===
        // Tests for generic type inference

        addOutputVerificationTest("Infer Diamond",
                        passPath + "inferDiamond.mt");
        addOutputVerificationTest("Infer Method Call",
                        passPath + "inferMethodCall.mt");
        addOutputVerificationTest("Infer Return Type",
                        passPath + "inferReturnType.mt");
        addOutputVerificationTest("Infer Lambda",
                        passPath + "inferLambda.mt");
        addOutputVerificationTest("Infer Contextual",
                        passPath + "inferContextual.mt");
        addOutputVerificationTest("Infer With Constraints",
                        passPath + "inferWithConstraints.mt");
        addOutputVerificationTest("Infer Nested Generics",
                        passPath + "inferNestedGenerics.mt");
        addOutputVerificationTest("Infer Array Type",
                        passPath + "inferArrayType.mt");
        addOutputVerificationTest("Infer Multiple Params",
                        passPath + "inferMultipleParams.mt");
        addOutputVerificationTest("Infer Recursive",
                        passPath + "inferRecursive.mt");

        // === ADVANCED TYPE INFERENCE TESTS (Phase 2 & 3) ===
        // Tests for nested generic inference and return type inference

        addOutputVerificationTest("Nested Generic Inference",
                        passPath + "nestedGenericInference.mt");
        addOutputVerificationTest("Deep Nested Generic Inference",
                        passPath + "deepNestedGenericInference.mt");
        addOutputVerificationTest("Return Type Inference",
                        passPath + "returnTypeInference.mt");
        addOutputVerificationTest("Partial Inference Combined",
                        passPath + "partialInferenceCombined.mt");

        // === VARIANCE TESTS ===
        // Tests for covariance and contravariance

        addOutputVerificationTest("Variance Covariant",
                        passPath + "varianceCovariant.mt");
        addOutputVerificationTest("Variance Contravariant",
                        passPath + "varianceContravariant.mt");
        addOutputVerificationTest("Variance Use Site",
                        passPath + "varianceUseSite.mt");
        addOutputVerificationTest("Variance Declaration Site",
                        passPath + "varianceDeclarationSite.mt");
        addOutputVerificationTest("Variance Wildcard Upper",
                        passPath + "varianceWildcardUpper.mt");
        addOutputVerificationTest("Variance Wildcard Lower",
                        passPath + "varianceWildcardLower.mt");
        addOutputVerificationTest("Variance Wildcard Unbounded",
                        passPath + "varianceWildcardUnbounded.mt");
        addOutputVerificationTest("Variance Method Params",
                        passPath + "varianceMethodParams.mt");
        addOutputVerificationTest("Variance Return Types",
                        passPath + "varianceReturnTypes.mt");
        addOutputVerificationTest("Variance Safe Casting",
                        passPath + "varianceSafeCasting.mt");

        // === TYPE ERASURE TESTS ===
        // Tests for type erasure and runtime behavior

        addOutputVerificationTest("Erasure Runtime Check",
                        passPath + "erasureRuntimeCheck.mt");
        addOutputVerificationTest("Erasure Instance Of",
                        passPath + "erasureInstanceOf.mt");
        addOutputVerificationTest("Erasure Type Token",
                        passPath + "erasureTypeToken.mt");
        addOutputVerificationTest("Erasure Reified",
                        passPath + "erasureReified.mt");
        addOutputVerificationTest("Erasure Bridge Method",
                        passPath + "erasureBridgeMethod.mt");
        addOutputVerificationTest("Erasure Arrays",
                        passPath + "erasureArrays.mt");
        addOutputVerificationTest("Erasure Reflection",
                        passPath + "erasureReflection.mt");
        addOutputVerificationTest("Erasure Unchecked",
                        passPath + "erasureUnchecked.mt");

        // === GENERIC LAMBDAS TESTS ===
        // Tests for lambdas with generic types

        addOutputVerificationTest("Lambda Functional Generic",
                        passPath + "lambdaFunctionalGeneric.mt");
        addOutputVerificationTest("Lambda Capture Generic",
                        passPath + "lambdaCaptureGeneric.mt");
        addOutputVerificationTest("Lambda Method Reference",
                        passPath + "lambdaMethodReference.mt");
        addOutputVerificationTest("Lambda Composition",
                        passPath + "lambdaComposition.mt");
        addOutputVerificationTest("Lambda Bounded Types",
                        passPath + "lambdaBoundedTypes.mt");
        addOutputVerificationTest("Lambda Inference",
                        passPath + "lambdaInference.mt");
        addOutputVerificationTest("Lambda Callback",
                        passPath + "lambdaCallback.mt");
        addOutputVerificationTest("Lambda Higher Order",
                        passPath + "lambdaHigherOrder.mt");

        // === ADVANCED CONSTRAINTS TESTS ===
        // Tests for complex constraint scenarios

        addOutputVerificationTest("Constraint Intersection",
                        passPath + "constraintIntersection.mt");
        addOutputVerificationTest("Constraint Multiple Interfaces",
                        passPath + "constraintMultipleInterfaces.mt");
        addOutputVerificationTest("Constraint Transitive",
                        passPath + "constraintTransitive.mt");
        addOutputVerificationTest("Constraint Self Ref Complex",
                        passPath + "constraintSelfRefComplex.mt");
        addOutputVerificationTest("Constraint Recursive Bounds",
                        passPath + "constraintRecursiveBounds.mt");
        addOutputVerificationTest("Constraint Propagation",
                        passPath + "constraintPropagation.mt");
        addOutputVerificationTest("Constraint Compound",
                        passPath + "constraintCompound.mt");
        addOutputVerificationTest("Constraint Wildcard",
                        passPath + "constraintWildcard.mt");

        // === GENERIC METHODS ADVANCED TESTS ===
        // Tests for advanced generic method scenarios

        addOutputVerificationTest("Method Ambiguity Resolution",
                        passPath + "methodAmbiguityResolution.mt");
        addOutputVerificationTest("Method Override Bounds",
                        passPath + "methodOverrideBounds.mt");
        addOutputVerificationTest("Method Covariant Generic",
                        passPath + "methodCovariantGeneric.mt");
        addOutputVerificationTest("Method Hiding",
                        passPath + "methodHiding.mt");
        addOutputVerificationTest("Method Static Shadowing",
                        passPath + "methodStaticShadowing.mt");
        addOutputVerificationTest("Method Raw Types",
                        passPath + "methodRawTypes.mt");
        addOutputVerificationTest("Method Reflection",
                        passPath + "methodReflection.mt");
        addOutputVerificationTest("Method Inlining",
                        passPath + "methodInlining.mt");

        // === INTEGRATION FEATURES TESTS ===
        // Tests for integration with other language features

        addOutputVerificationTest("Generic Exception",
                        passPath + "genericException.mt");
        addOutputVerificationTest("Generic Async",
                        passPath + "genericAsync.mt");
        addOutputVerificationTest("Generic Null Safety",
                        passPath + "genericNullSafety.mt");
        addOutputVerificationTest("Generic Serialization",
                        passPath + "genericSerialization.mt");

        // Error handling tests
        addTestFromFile("Invalid Type Argument Count",
                    errorPath + "invalidTypeArgumentCount.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Non-Generic with Type Args",
                    errorPath + "nonGenericWithTypeArgs.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Type Mismatch in Method",
                    errorPath + "typeMismatchInMethod.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Undefined Generic Class",
                    errorPath + "undefinedGenericClass.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Invalid Return Type Assignment",
                    errorPath + "invalidReturnTypeAssignment.mt",
                    TestType::ERROR_EXPECTED);

        // Static generic method error tests
        addTestFromFile("Static Generic Wrong Type Arg Count",
                    errorPath + "staticGenericWrongTypeArgCount.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Static Non-Generic with Type Args",
                    errorPath + "staticNonGenericWithTypeArgs.mt",
                    TestType::ERROR_EXPECTED);

        // Instance generic method error tests
        addTestFromFile("Instance Generic Shadowing",
                    errorPath + "instanceGenericShadowing.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Instance Generic Wrong Type Arg Count",
                    errorPath + "instanceGenericWrongTypeArgCount.mt",
                    TestType::ERROR_EXPECTED);
        addOutputVerificationTest("Instance Generic Inferred Type Args",
                    passPath + "instanceGenericInferredTypeArgs.mt");
        addTestFromFile("Instance Generic Undeclared Type Parameter",
                    errorPath + "instanceGenericUndeclaredTypeParam.mt",
                    TestType::ERROR_EXPECTED);

        // Primitive type validation error tests
        addTestFromFile("Primitive String Type Rejected",
                    errorPath + "primitiveStringType.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Primitive Int Type Rejected",
                    errorPath + "primitiveIntType.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Primitive Float Type Rejected",
                    errorPath + "primitiveFloatType.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Primitive Bool Type Rejected",
                    errorPath + "primitiveBoolType.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Multiple Primitive Types Rejected",
                    errorPath + "multiplePrimitiveTypes.mt",
                    TestType::ERROR_EXPECTED);

        // MYT-360 — primitive types must also be rejected in `implements`,
        // `extends`, and generic-constraint paths (which go through
        // ParserUtils::parseNestedGenericExpression, not TypeParser).
        // The 4-arg overload pins the message substring so silent drift fails.
        addTestFromFile("Primitive In Implements Clause Rejected",
                    errorPath + "primitiveInImplementsClause.mt",
                    TestType::ERROR_EXPECTED,
                    "cannot be used as generic type argument");
        addTestFromFile("Primitive In Extends Class Rejected",
                    errorPath + "primitiveInExtendsClass.mt",
                    TestType::ERROR_EXPECTED,
                    "cannot be used as generic type argument");
        addTestFromFile("Primitive In Extends Interface Rejected",
                    errorPath + "primitiveInExtendsInterface.mt",
                    TestType::ERROR_EXPECTED,
                    "cannot be used as generic type argument");
        addTestFromFile("Primitive In Generic Constraint Rejected",
                    errorPath + "primitiveInGenericConstraint.mt",
                    TestType::ERROR_EXPECTED,
                    "cannot be used as generic type argument");
        addTestFromFile("Primitive In Implements Mixed Rejected",
                    errorPath + "primitiveInImplementsMixed.mt",
                    TestType::ERROR_EXPECTED,
                    "cannot be used as generic type argument");

        // Global generic function error tests
        addTestFromFile("Global Non-Generic with Type Args",
                    errorPath + "globalNonGenericWithTypeArgs.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Global Generic Wrong Type Arg Count",
                    errorPath + "globalGenericWrongTypeArgCount.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Global Generic Primitive Type",
                    errorPath + "globalGenericPrimitiveType.mt",
                    TestType::ERROR_EXPECTED);

        // Generic constraint violation error tests
        addTestFromFile("Constraint Violation - Wrong Class",
                    errorPath + "constraintViolationWrongClass.mt",
                    TestType::ERROR_EXPECTED,
                    "Type argument 'Item' of 'SortedList<Item>' does not satisfy 'T extends Comparable<T>'");
        addTestFromFile("Constraint Multiple Interfaces",
                    errorPath + "constraintMultipleInterfaces.mt",
                    TestType::ERROR_EXPECTED,
                    "Several bounds are written one after the other: <T extends A, T extends B>.");
        addTestFromFile("Constraint Static Method Violation",
                    errorPath + "constraintStaticMethodViolation.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Constraint Global Function Violation",
                    errorPath + "constraintGlobalFunctionViolation.mt",
                    TestType::ERROR_EXPECTED,
                    "Type argument 'Product' of function 'max' does not satisfy 'T extends Comparable<T>'");
        addTestFromFile("Constraint Wrong Interface",
                    errorPath + "constraintWrongInterface.mt",
                    TestType::ERROR_EXPECTED,
                    "Type argument 'Document' of 'SortedList<Document>' does not satisfy 'T extends Comparable<T>'");

        // Parser validation error tests (compile-time errors)
        addTestFromFile("Too Many Generic Parameters - Class",
                    errorPath + "tooManyGenericParams.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Too Many Generic Parameters - Interface",
                    errorPath + "tooManyGenericParamsInterface.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Empty Generic Type Arguments",
                    errorPath + "emptyGenericType.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Unmatched Generic Brackets",
                    errorPath + "unmatchedGenericBrackets.mt",
                    TestType::ERROR_EXPECTED);

        // === MALFORMED GENERIC TYPE STRING ERROR TESTS ===
        // These tests verify parser handles malformed generic syntax correctly

        addTestFromFile("Malformed Generic - Missing Close Bracket",
                    errorPath + "malformedGenericMissingClose.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Malformed Generic - Nested Mismatch",
                    errorPath + "malformedGenericNestedMismatch.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Malformed Generic - Invalid Characters",
                    errorPath + "malformedGenericInvalidChars.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Malformed Generic - Numeric Literal",
                    errorPath + "malformedGenericNumeric.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Malformed Generic - Multiple Commas",
                    errorPath + "malformedGenericMultipleCommas.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Malformed Generic - Trailing Comma",
                    errorPath + "malformedGenericTrailingComma.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Malformed Generic - Leading Comma",
                    errorPath + "malformedGenericLeadingComma.mt",
                    TestType::ERROR_EXPECTED);

        // Inheritance validation error tests (compile-time errors)
        addTestFromFile("Class Cannot Extend Interface",
                    errorPath + "classExtendsInterface.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Class Cannot Extend Generic Interface",
                    errorPath + "classExtendsGenericInterface.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Interface Cannot Extend Class",
                    errorPath + "interfaceExtendsClass.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Interface Cannot Extend Generic Class",
                    errorPath + "interfaceExtendsGenericClass.mt",
                    TestType::ERROR_EXPECTED);

        // Final modifier validation error tests (compile-time errors)
        addTestFromFile("Cannot Extend Final Class",
                    errorPath + "extendFinalClass.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Cannot Extend Final Generic Class",
                    errorPath + "extendFinalGenericClass.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Cannot Extend Final Interface",
                    errorPath + "extendFinalInterface.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Cannot Extend Final Generic Interface",
                    errorPath + "extendFinalGenericInterface.mt",
                    TestType::ERROR_EXPECTED);

        // Circular inheritance validation error tests (compile-time errors)
        addTestFromFile("Circular Class Inheritance - Simple",
                    errorPath + "circularClassInheritanceSimple.mt",
                    TestType::ERROR_EXPECTED,
                    "Circular inheritance detected: B -> A (creates cycle)");
        addTestFromFile("Circular Class Inheritance - Complex",
                    errorPath + "circularClassInheritanceComplex.mt",
                    TestType::ERROR_EXPECTED,
                    "Circular inheritance detected: C -> A (creates cycle)");
        addTestFromFile("Circular Class Inheritance - Self",
                    errorPath + "circularClassInheritanceSelf.mt",
                    TestType::ERROR_EXPECTED,
                    "Circular inheritance detected: A -> A (creates cycle)");
        addTestFromFile("Circular Interface Inheritance - Simple",
                    errorPath + "circularInterfaceInheritanceSimple.mt",
                    TestType::ERROR_EXPECTED,
                    "Circular inheritance detected: Interface 'B' creates a cycle when extending [A]");
        addTestFromFile("Circular Interface Inheritance - Complex",
                    errorPath + "circularInterfaceInheritanceComplex.mt",
                    TestType::ERROR_EXPECTED,
                    "Circular inheritance detected: Interface 'C' creates a cycle when extending [A]");
        addTestFromFile("Circular Interface Inheritance - Multiple Parents",
                    errorPath + "circularInterfaceInheritanceMultiple.mt",
                    TestType::ERROR_EXPECTED,
                    "Circular inheritance detected: Interface 'C' creates a cycle when extending [A, B]");

        // === NEW EDGE CASE ERROR TESTS ===
        // Advanced generic error scenarios

        addTestFromFile("Type Parameter Shadowing",
                    errorPath + "typeParameterShadowing.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Recursive Type Bounds",
                    errorPath + "recursiveTypeBounds.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Generic Array Type Mismatch",
                    errorPath + "genericArrayTypeMismatch.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Incomplete Type Arguments",
                    errorPath + "incompleteTypeArguments.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Circular Generic Dependency",
                    errorPath + "circularGenericDependency.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Bounded Wildcards Error",
                    errorPath + "boundedWildcardsError.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Unbounded Wildcard Error",
                    errorPath + "unboundedWildcardError.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Generic Cache Collision",
                    errorPath + "genericCacheCollision.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Contravariant Type Error",
                    errorPath + "contravariantTypeError.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Multiple Constraints Error",
                    errorPath + "multipleConstraintsError.mt",
                    TestType::ERROR_EXPECTED,
                    "Several bounds are written one after the other: <T extends A, T extends B>.");

        // === GENERIC INHERITANCE WITH SUPER ERROR TESTS ===
        // These tests verify that generic type parameters are correctly enforced with super

        addTestFromFile("Generic Inheritance Super Type Mismatch",
                    errorPath + "genericInheritanceSuperTypeMismatch.mt",
                    TestType::ERROR_EXPECTED);

        // === TYPE INFERENCE ERROR TESTS ===
        addTestFromFile("Infer Failure",
                    errorPath + "inferFailure.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Infer Ambiguous",
                    errorPath + "inferAmbiguous.mt",
                    TestType::ERROR_EXPECTED);

        // Advanced type inference error tests (Phase 2 & 3)
        addTestFromFile("Nested Inference Conflict",
                    errorPath + "nestedInferenceConflict.mt",
                    TestType::ERROR_EXPECTED);
        addTestFromFile("Return Type Inference Conflict",
                    errorPath + "returnTypeInferenceConflict.mt",
                    TestType::ERROR_EXPECTED);

        // === ADVANCED CONSTRAINTS ERROR TESTS ===
        addTestFromFile("Constraint Violation Edge",
                    errorPath + "constraintViolationEdge.mt",
                    TestType::ERROR_EXPECTED,
                    "Type argument 'NonValidator' of 'Container<NonValidator>' does not satisfy 'T extends Validator'");
        addTestFromFile("Constraint Circular",
                    errorPath + "constraintCircular.mt",
                    TestType::ERROR_EXPECTED);

        // === MYT-42: obj.getClass() ===
        addOutputVerificationTest("Get Class From Instance",
                    passPath + "getClassFromInstance.mt");
        addOutputVerificationTest("Get Class From Generic Instance",
                    passPath + "getClassFromGenericInstance.mt");
        addOutputVerificationTest("Get Class Identity Vs ForName",
                    passPath + "getClassIdentityVsForName.mt");

        // === EDGE CASE TESTS - nesting / shadowing / CRTP / empty ===
        addOutputVerificationTest("Recursive List Of List",
                    passPath + "recursiveListOfList.mt");
        addOutputVerificationTest("Generic Param Shadowing",
                    passPath + "genericParamShadowing.mt");
        // MYT-222 resolved — `(T)this` cast against a generic type-parameter
        // resolves through TypeExecutor::handleCastTypeParam against the
        // receiver's class-level bindings.
        addOutputVerificationTest("CRTP Self Referential",
                    passPath + "crtpSelfReferential.mt");
        addOutputVerificationTest("Empty Generic Array",
                    passPath + "emptyGenericArray.mt");

        // === MYT-533: type-parameter receivers (what LSP completion mirrors) ===
        addOutputVerificationTest("Type Param Receiver Object Methods",
                    passPath + "typeParamReceiverObjectMethods.mt");
        addOutputVerificationTest("Type Param Bound Receiver",
                    passPath + "typeParamBoundReceiver.mt");

        // === MYT-534: multi-letter type-parameter names (Item, Elem, T1) ===
        // A type parameter is recognised by its declaration, not by being a
        // single uppercase letter: receivers, locals and arguments typed by
        // `Item`/`Elem`/`T1` behave like `T` (the MYT-533 tests above are the
        // single-letter controls).
        addOutputVerificationTest("Multi-Letter Class Type Param Receiver",
                    passPath + "typeParamMultiLetterClassReceiver.mt");
        addOutputVerificationTest("Multi-Letter Method Type Param Receiver",
                    passPath + "typeParamMultiLetterMethodReceiver.mt");
        addOutputVerificationTest("Multi-Letter Function Type Param Receiver",
                    passPath + "typeParamMultiLetterFunctionReceiver.mt");
        addOutputVerificationTest("Alphanumeric Type Param Receiver",
                    passPath + "typeParamAlphanumericReceiver.mt");
        addOutputVerificationTest("Multi-Letter Type Param This Field Receiver",
                    passPath + "typeParamMultiLetterThisFieldReceiver.mt");
        addOutputVerificationTest("Multi-Letter Type Param Lambda Receiver",
                    passPath + "typeParamMultiLetterLambdaReceiver.mt");
        addOutputVerificationTest("Multi-Letter Type Param Returned Receiver",
                    passPath + "typeParamMultiLetterReturnedReceiver.mt");
        addOutputVerificationTest("Multi-Letter Type Param Inherited Return",
                    passPath + "typeParamMultiLetterInheritedReturn.mt");
        addOutputVerificationTest("Multi-Letter Type Param Array Return",
                    passPath + "typeParamMultiLetterArrayReturn.mt");
        addOutputVerificationTest("Multi-Letter Type Param Local Declaration",
                    passPath + "typeParamMultiLetterLocalDeclaration.mt");
        addOutputVerificationTest("Multi-Letter Type Param As Argument",
                    passPath + "typeParamMultiLetterAsArgument.mt");
        addTestFromFile("Multi-Letter Undeclared Receiver Type Rejected",
                    errorPath + "typeParamMultiLetterUndeclaredReceiver.mt",
                    TestType::ERROR_EXPECTED,
                    "Undefined type 'Widget'");
        addTestFromFile("Method Type Param Scope Does Not Leak",
                    errorPath + "typeParamMethodScopeDoesNotLeak.mt",
                    TestType::ERROR_EXPECTED,
                    "Undefined type 'Elem'");

        // === MYT-565: capability probes for the collections/Stream design (spike) ===
        // Verdicts are recorded on MYT-565. "tripwire" fixtures pin TODAY's
        // behaviour and flip red when it changes.

        // Probe 5: value class implementing Comparable<Self>, natural ordering (MYT-576)
        addOutputVerificationTest("MYT-565 Probe 5 Value Class Implements Generic Interface",
                    passPath + "probeValueClassGenericInterface.mt");
        // the tripwire that MYT-43 flipped: it was "Bound Not Enforced"
        addTestFromFile("MYT-565 Probe 5b Bound Enforced", errorPath + "probeBoundEnforced.mt",
                    TestType::ERROR_EXPECTED,
                    "Type argument 'Plain' of function 'firstOf' does not satisfy 'T extends Comparable<T>'");
        // tripwires flipped: line 2 by MYT-576 (Int implements Comparable<Int>), line 5 when
        // isClassOf Comparable<T> learned to read T
        addOutputVerificationTest("MYT-565 Probe 5c Natural Order In Generic Class",
                    passPath + "probeNaturalOrderInGenericClass.mt");

        // Probe 8: method type param appearing only in an argument type (collect, MYT-578)
        addOutputVerificationTest("MYT-565 Probe 8a Explicit Type Arg Via Interface",
                    passPath + "probeTypeParamExplicitArgument.mt");
        addOutputVerificationTest("MYT-565 Probe 8 Type Arg Omitted Via Interface",
                    passPath + "probeTypeParamInferredFromArgument.mt");
        // tripwire flipped by MYT-752: method type arguments are inferred
        addOutputVerificationTest("MYT-565 Probe 8c Type Arg Omitted Via Class",
                    passPath + "probeTypeParamInferredClassReceiver.mt");
        // tripwires flipped by MYT-597: interface-receiver type args are validated and bound
        addTestFromFile("MYT-565 Probe 8e Wrong Type Arg Count Via Interface Rejected",
                    errorPath + "probeInterfaceGenericMethodWrongTypeArgCount.mt",
                    TestType::ERROR_EXPECTED,
                    "Method 'drainTo' expects 1 type argument(s), but got 2");
        addOutputVerificationTest("MYT-565 Probe 8f Type Arg Bound Via Interface",
                    passPath + "probeInterfaceGenericMethodTypeArgBound.mt");

        // === MYT-620 (item 5): a type-parameter receiver's call is not a top-level function's ===
        addOutputVerificationTest("MYT-620 Type Parameter Receiver Method Named Like A Top-Level Function",
                    passPath + "myt620TypeParamReceiverNamedLikeFunction.mt");

        // === MYT-621 (item 4): an inlined `new Box<T>()` keeps the callee's T ===
        addOutputVerificationTest("MYT-621 Inlined Generic Creation Keeps The Callee's Type Arguments",
                    passPath + "myt621InlinedGenericCreationKeepsCalleeTypeArgs.mt");

        // === MYT-599: array type arguments in `new` (`new Bx<Num[]>(...)`) ===
        // The generic-argument parser used to drop `[` and `]`, and the compiler
        // treated any type name containing `[]` (e.g. `Bx<Num[]>`) as an array.
        addOutputVerificationTest("MYT-599 Repro Assignment And Return",
                    passPath + "myt599ReproBx.mt");
        addOutputVerificationTest("MYT-599 Return From Call, Method And Field",
                    passPath + "myt599ReturnInferredSources.mt");
        addOutputVerificationTest("MYT-599 Argument Position",
                    passPath + "myt599ArgumentPosition.mt");
        addOutputVerificationTest("MYT-599 Element Access Through Getter",
                    passPath + "myt599ElementAccess.mt");
        addOutputVerificationTest("MYT-599 Two-Dimensional Array Type Arg",
                    passPath + "myt599MultiDim.mt");
        addOutputVerificationTest("MYT-599 Primitive Array Type Arg",
                    passPath + "myt599PrimitiveArrayArg.mt");
        addOutputVerificationTest("MYT-599 Array Type Arg Next To Plain Arg",
                    passPath + "myt599MultiParamPair.mt");
        addOutputVerificationTest("MYT-599 Type Param Array Inside Generic Function",
                    passPath + "myt599GenericFunction.mt");
        addOutputVerificationTest("MYT-599 Non-Escaping Local In Hot Loop",
                    passPath + "myt599NonEscapingLocal.mt");
        addOutputVerificationTest("MYT-599 IsClassOf Keeps Array Type Arg",
                    passPath + "myt599IsClassOf.mt");
        addOutputVerificationTest("MYT-599 For-Each Over ArrayList Of Arrays",
                    passPath + "myt599ForEachArrayListOfArrays.mt");
        addOutputVerificationTest("MYT-599 Implements With Array Type Arg",
                    passPath + "myt599ImplementsArrayTypeArg.mt");
        addOutputVerificationTest("MYT-599 Declared Type With >> Before Comma",
                    passPath + "myt599DeclaredShiftBeforeComma.mt");
        addTestFromFile("MYT-599 Declared And New Array Type Args Differ",
                    errorPath + "myt599NewArrayArgMismatch.mt",
                    TestType::ERROR_EXPECTED,
                    "Type mismatch: cannot assign Bx<Apple[]> to Bx<Pear[]>");
        addTestFromFile("MYT-599 Second Type Arg Differs After Array Arg",
                    errorPath + "myt599NewPairArrayArgMismatch.mt",
                    TestType::ERROR_EXPECTED,
                    "Type mismatch: cannot assign Pair<Num[],Tag> to Pair<Num[], Num>");
        addTestFromFile("MYT-599 Unclosed Bracket In Type Args",
                    errorPath + "myt599MalformedArrayBracket.mt",
                    TestType::ERROR_EXPECTED,
                    "Expected ']' after '['");
        addTestFromFile("MYT-599 Unexpected Token In Type Args",
                    errorPath + "myt599NumericTypeArg.mt",
                    TestType::ERROR_EXPECTED,
                    "Unexpected token in generic type arguments");
        addTestFromFile("MYT-599 Bare Primitive Type Arg Still Rejected",
                    errorPath + "myt599NewBarePrimitive.mt",
                    TestType::ERROR_EXPECTED,
                    "cannot be used as generic type argument");

        // === MYT-600: call-site type arguments (`>>` before ',', array types) ===
        addOutputVerificationTest("MYT-600 Function Call >> Before Comma",
                    passPath + "myt600ShiftCommaFunction.mt");
        addOutputVerificationTest("MYT-600 Instance Method Call >> Before Comma",
                    passPath + "myt600ShiftCommaMethod.mt");
        addOutputVerificationTest("MYT-600 Static Method Call >> Before Comma",
                    passPath + "myt600ShiftCommaStatic.mt");
        addOutputVerificationTest("MYT-600 Call >>>> And Spaced > > Before Comma",
                    passPath + "myt600ShiftCommaDeep.mt");
        addOutputVerificationTest("MYT-600 Array Type Args At Function Call",
                    passPath + "myt600CallSiteArrayTypeArgs.mt");
        addOutputVerificationTest("MYT-600 Array Type Args At Method, Safe And Static Calls",
                    passPath + "myt600CallSiteArrayTypeArgsMethod.mt");
        addOutputVerificationTest("MYT-600 Declared Bx<Bx<Num>>[] Keeps Outer Array",
                    passPath + "myt600DeclShiftArraySuffix.mt");
        addOutputVerificationTest("MYT-600 Declared Bx<Bx<Num>>? Is Nullable",
                    passPath + "myt600DeclShiftNullable.mt");
        addOutputVerificationTest("MYT-600 Indexed Comparisons Still Parse",
                    passPath + "myt600ComparisonsStillParse.mt");
        // MYT-605: `Cls::X < y` is a comparison; `Cls::m<Num>(x)` is a call.
        addOutputVerificationTest("MYT-605 Scope-Resolved Name Compared With <",
                    passPath + "myt605ScopeComparison.mt");
        addTestFromFile("MYT-600 Primitive Type Arg At Function Call",
                    errorPath + "myt600PrimitiveTypeArgFunction.mt",
                    TestType::ERROR_EXPECTED,
                    "Primitive type 'int' cannot be used as generic type argument");
        addTestFromFile("MYT-600 Primitive Type Arg At Method Call",
                    errorPath + "myt600PrimitiveTypeArgMethod.mt",
                    TestType::ERROR_EXPECTED,
                    "Primitive type 'int' cannot be used as generic type argument");
        addTestFromFile("MYT-600 Primitive Type Arg At Static Call",
                    errorPath + "myt600PrimitiveTypeArgStatic.mt",
                    TestType::ERROR_EXPECTED,
                    "Primitive type 'int' cannot be used as generic type argument");
        addTestFromFile("MYT-600 Array Type Arg Counts As One Argument",
                    errorPath + "myt600CallSiteArrayArity.mt",
                    TestType::ERROR_EXPECTED,
                    "Function 'pairOf' expects 2 type argument(s) but got 1");
        addTestFromFile("MYT-600 Unclosed Bracket In Call Type Args",
                    errorPath + "myt600CallSiteUnclosedBracket.mt",
                    TestType::ERROR_EXPECTED,
                    "Expected ']' after '['");

        // === MYT-600: inferring T from T[] parameters ===
        addOutputVerificationTest("MYT-600 Infer T From T[] Parameter",
                    passPath + "myt600InferFromArrayParam.mt");
        addOutputVerificationTest("MYT-600 Infer From Array Of Arrays",
                    passPath + "myt600InferFromArrayOfArrays.mt");
        addOutputVerificationTest("MYT-600 Infer Array Shapes Inside Generic Args",
                    passPath + "myt600InferArrayInsideGeneric.mt");
        addOutputVerificationTest("MYT-600 Infer T From T And T[] Agreeing",
                    passPath + "myt600InferScalarAndArrayAgree.mt");
        addOutputVerificationTest("MYT-600 Generic Function With int[] Parameter",
                    passPath + "myt600GenericFnWithPrimitiveArrayParam.mt");
        addTestFromFile("MYT-600 Infer Conflict Between T And T[]",
                    errorPath + "myt600InferConflictScalarArray.mt",
                    TestType::ERROR_EXPECTED,
                    "Function 'pick' parameter 1 expects Num but got Tag");
        addTestFromFile("MYT-600 Bx<T>[] Does Not Match A Single Bx<Num>",
                    errorPath + "myt600InferBoxArrayFromBox.mt",
                    TestType::ERROR_EXPECTED,
                    "Cannot infer type parameter(s) 'T' for function 'firstBoxed'");
        addTestFromFile("MYT-600 T[] Does Not Bind To A Primitive Element",
                    errorPath + "myt600InferFromPrimitiveArray.mt",
                    TestType::ERROR_EXPECTED,
                    "Cannot infer type parameter(s) 'T' for function 'countAll'");

        // === MYT-600: method type parameters inside generic return types ===
        addOutputVerificationTest("MYT-600 Method Type Param Substituted Inside Return Type",
                    passPath + "myt600MethodTypeParamInGenericReturn.mt");

        // === MYT-600: generic type arguments are invariant in every position ===
        // The variance*/erasure* fixtures above now express read-only use with
        // bounded type parameters (or a raw type) instead of covariance.
        addOutputVerificationTest("MYT-600 Invariance Keeps Legal Assignments",
                    passPath + "myt600InvarianceAccepted.mt");
        addOutputVerificationTest("MYT-600 Type Param Named Like A Class",
                    passPath + "myt600TypeParamNamedLikeClass.mt");
        addTestFromFile("MYT-600 Invariant Reassignment",
                    errorPath + "myt600InvariantReassignment.mt",
                    TestType::ERROR_EXPECTED,
                    "Type mismatch: cannot assign Bx<Apple[]> to Bx<Pear[]>");
        addTestFromFile("MYT-600 Invariant Declaration From Variable",
                    errorPath + "myt600InvariantDeclFromVariable.mt",
                    TestType::ERROR_EXPECTED,
                    "Type mismatch: cannot assign Bx<Dog> to Bx<Animal>");
        addTestFromFile("MYT-600 Invariant Return",
                    errorPath + "myt600InvariantReturn.mt",
                    TestType::ERROR_EXPECTED,
                    "Type mismatch: cannot assign Bx<Dog> to Bx<Animal>");
        addTestFromFile("MYT-600 Invariant Function Argument",
                    errorPath + "myt600InvariantFunctionArg.mt",
                    TestType::ERROR_EXPECTED,
                    "Function 'countAnimals' parameter 1 expects Bx<Animal> but got Bx<Dog>");
        addTestFromFile("MYT-600 Invariant Method Argument",
                    errorPath + "myt600InvariantMethodArg.mt",
                    TestType::ERROR_EXPECTED,
                    "Method 'keep' parameter 1 expects Bx<Animal> but got Bx<Dog>");
        addTestFromFile("MYT-600 Invariant Constructor Argument",
                    errorPath + "myt600InvariantConstructorArg.mt",
                    TestType::ERROR_EXPECTED,
                    "Constructor parameter 1 expects Bx<Animal> but got Bx<Dog>");
        addTestFromFile("MYT-600 Object Type Arg Is Not A Wildcard",
                    errorPath + "myt600InvariantObjectTypeArg.mt",
                    TestType::ERROR_EXPECTED,
                    "Function 'describe' parameter 1 expects Bx<Object> but got Bx<Num>");
        addTestFromFile("MYT-600 Invariant Through Extends",
                    errorPath + "myt600InvariantThroughExtends.mt",
                    TestType::ERROR_EXPECTED,
                    "Type mismatch: cannot assign Child to Base<Tag>");
        addTestFromFile("MYT-600 Invariant Through Interface Chain",
                    errorPath + "myt600InvariantThroughInterfaces.mt",
                    TestType::ERROR_EXPECTED,
                    "Type mismatch: cannot assign Cache to Repo<Num, Dog>");
        addTestFromFile("MYT-600 Invariant Generic Method Result",
                    errorPath + "myt600InvariantGenericMethodReturn.mt",
                    TestType::ERROR_EXPECTED,
                    "Type mismatch: cannot assign Bx<Num[]> to Bx<Tag>");
        addTestFromFile("MYT-600 Invariant Array Literal Element",
                    errorPath + "myt600InvariantArrayLiteralElement.mt",
                    TestType::ERROR_EXPECTED,
                    "Array literal type mismatch: expected 'Bx<Num>' but got 'Bx<Tag>'");
        addTestFromFile("MYT-600 Invariant Promise Inner Type",
                    errorPath + "myt600InvariantPromiseInner.mt",
                    TestType::ERROR_EXPECTED,
                    "Type mismatch: cannot assign Bx<Tag> to Promise<Bx<Num>>");

        registerMyt603Tests();
        registerMyt630Tests();
        registerMyt498Tests();
    }

    // === MYT-603: generic type resolution gaps ===
    void GenericsTestSuite::registerMyt603Tests()
    {
        // (4) a type argument that mentions the caller's T is substituted at
        // run time, not bound as the literal "T[]" / "Bx<T>".
        addOutputVerificationTest("MYT-603 Forward Array Type Argument",
                                  passPath + "myt603ForwardArrayTypeArg.mt");
        addOutputVerificationTest("MYT-603 Forward Generic Type Argument",
                                  passPath + "myt603ForwardGenericTypeArg.mt");

        // (3) a bare `T?` method return is substituted (still nullable).
        addOutputVerificationTest("MYT-603 Nullable T Method Return",
                                  passPath + "myt603NullableTReturn.mt");
        addTestFromFile("MYT-603 Nullable T Method Return Mismatch",
                        errorPath + "myt603NullableTReturnMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign Num to Tag");

        // (2) with explicit method type arguments, the receiver's class
        // bindings stay visible to parameter checks and auto-boxing.
        addOutputVerificationTest("MYT-603 Receiver And Method Bindings Merged",
                                  passPath + "myt603MergedBindingsArg.mt");
        addTestFromFile("MYT-603 Receiver Binding Checked With Method Type Args",
                        errorPath + "myt603MergedBindingsMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'put2' parameter 1 expects Num but got Tag");

        // (1) the receiver's type arguments are substituted into method
        // returns and field reads, including inherited members.
        addOutputVerificationTest("MYT-603 Receiver Type Arguments In Returns And Fields",
                                  passPath + "myt603ReceiverSubstitution.mt");
        addTestFromFile("MYT-603 Receiver Method Return Mismatch",
                        errorPath + "myt603ReceiverReturnMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign Num to Tag");
        addTestFromFile("MYT-603 Receiver Field Read Mismatch",
                        errorPath + "myt603FieldReadMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign Num to Tag");
        addTestFromFile("MYT-603 Inherited Method Return Mismatch",
                        errorPath + "myt603InheritedReturnMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign Num to Tag");
        addTestFromFile("MYT-603 Inherited Generic Method Return Mismatch",
                        errorPath + "myt603InheritedGenericReturnMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign Wrap<Num> to Wrap<Tag>");
        addOutputVerificationTest("MYT-603 Interface Receiver Type Arguments",
                                  passPath + "myt603InterfaceReceiver.mt");
        addTestFromFile("MYT-603 Interface Receiver Method Return Mismatch",
                        errorPath + "myt603InterfaceReceiverMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign Num to Tag");
        registerMyt602StaticTests();
    }

    // === MYT-602 (3): generic static calls infer and check like functions ===
    void GenericsTestSuite::registerMyt602StaticTests()
    {
        addOutputVerificationTest("MYT-602 Static Generic Call Infers T",
                                  passPath + "myt602StaticInfer.mt");
        addOutputVerificationTest("MYT-602 Static Generic Call Before Class Declaration",
                                  passPath + "myt602StaticForwardRef.mt");
        addTestFromFile("MYT-602 Static Generic Inference Conflicts With Declared Type",
                        errorPath + "myt602StaticInferConflict.mt",
                        TestType::ERROR_EXPECTED,
                        "Type parameter 'T' inferred as 'Num' from arguments but expected type suggests 'Tag'");
        addTestFromFile("MYT-602 Static Method Argument Mismatch",
                        errorPath + "myt602StaticArgMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'S::f' parameter 1 expects Num but got Tag");
        addTestFromFile("MYT-602 Static Method Explicit Type Argument Mismatch",
                        errorPath + "myt602StaticExplicitArgMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'S::keep' parameter 1 expects Num but got Tag");

        // === MYT-610: one run-time subtype rule (RuntimeSubtypeChecker) ===
        // isClassOf and interface casts project the receiver through
        // extends / implements like the compiler (SupertypeProjector).
        addOutputVerificationTest("MYT-610 isClassOf Ignores Type-Argument Spacing",
                        passPath + "myt610IsClassOfSpacingCanonical.mt");
        addOutputVerificationTest("MYT-610 isClassOf Parent Interface Uses Parent Bindings",
                        passPath + "myt610IsClassOfParentInterfaceBindings.mt");
        addOutputVerificationTest("MYT-610 isClassOf Parameterized Superclass Through Extends",
                        passPath + "myt610IsClassOfSuperclassBindings.mt");
        addOutputVerificationTest("MYT-610 isClassOf Raw Target Keeps Erasure",
                        passPath + "myt610RawTargetErasure.mt");

        // === MYT-610: `A::B::m<X>(...)` keeps the method name ===
        addTestFromFile("MYT-610 Three-Part Generic Static Call Names The Qualifier",
                        errorPath + "myt610ThreePartGenericStaticCall.mt",
                        TestType::ERROR_EXPECTED,
                        "Undefined type 'A::b'");
        addTestFromFile("MYT-610 Three-Part Static Call Names The Qualifier",
                        errorPath + "myt610ThreePartStaticCall.mt",
                        TestType::ERROR_EXPECTED,
                        "Undefined type 'A::b'");

        // === MYT-608: declared two-letter type parameters stay generic ===
        addOutputVerificationTest("MYT-608 Two-Letter Type Parameters Stay Generic",
                        passPath + "myt608TwoLetterTypeParamsStayGeneric.mt");

        // === MYT-608: inherited and unqualified generic statics are inferred ===
        addTestFromFile("MYT-608 Inherited Generic Static Infers From Declaring Class",
                        errorPath + "myt608GenericStaticViaSubclassInferConflict.mt",
                        TestType::ERROR_EXPECTED,
                        "inferred as 'Num' from arguments but expected type suggests 'Tag'");
        addOutputVerificationTest("MYT-608 Unqualified Static Calls Compile As Qualified Ones",
                        passPath + "myt608UnqualifiedStaticInfer.mt");
        addTestFromFile("MYT-608 Unqualified Generic Static Call Infers Its Type Argument",
                        errorPath + "myt608UnqualifiedStaticInferConflict.mt",
                        TestType::ERROR_EXPECTED,
                        "inferred as 'Num' from arguments but expected type suggests 'Tag'");

        // === MYT-612: `new Box<T>()` records the type argument T stands for ===
        addOutputVerificationTest("MYT-612 New Box Of T Records The Bound Argument",
                        passPath + "myt612NewBoxOfT.mt");
        addTestFromFile("MYT-612 Box Of T Created With Num Is Not A Box Of Tag",
                        errorPath + "myt612NewBoxOfTWrongCast.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot cast Box<Num> to Box<Tag>");
    }

    // === MYT-630 (item 1): method type arguments bind by position ===
    // An implementation or override may name its method type parameters
    // differently from the interface or base method the compiler saw.
    void GenericsTestSuite::registerMyt630Tests()
    {
        addOutputVerificationTest("MYT-630 Interface Implementation Renames Its Type Parameter",
                        passPath + "myt630InterfaceRenamedTypeParam.mt");
        addMtcRoundTripTest("MYT-630 Interface Implementation Renames Its Type Parameter (.mtc)",
                        passPath + "myt630InterfaceRenamedTypeParam.mt");
        addOutputVerificationTest("MYT-630 Type Parameters Bind By Position, Not Name",
                        passPath + "myt630SwappedTypeParams.mt");
        addOutputVerificationTest("MYT-630 Override Renames Its Type Parameter",
                        passPath + "myt630OverrideRenamedTypeParam.mt");
        addOutputVerificationTest("MYT-630 Implementation Uses Other Names In Its Signature",
                        passPath + "myt630RenamedParamTyped.mt");
        addOutputVerificationTest("MYT-630 Method Type Argument Does Not Shadow The Class Binding",
                        passPath + "myt630NoShadowClassBinding.mt");
        addTestFromFile("MYT-630 Implementation Declares Another Number Of Type Parameters",
                        errorPath + "myt630TypeParamCountMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'isA' in class 'TwoParams' declares 2 type parameter(s) but interface 'Checker' requires 1");
        addTestFromFile("MYT-630 Class Type Parameter Is Not The Method's",
                        errorPath + "myt630ClassLevelNotMethodLevel.mt",
                        TestType::ERROR_EXPECTED,
                        "has return type 'T' but interface 'Mapper' requires 'A'");
        addTestFromFile("MYT-630 Override Declares Another Number Of Type Parameters",
                        errorPath + "myt630OverrideTypeParamCountMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "method 'accepts' declares 2 type parameter(s) but the method it overrides in 'Base' declares 1");
        addCallbackTest("MYT-630 Positional Type Arguments Take The Callee's Names", "",
            [](services::ScriptAPI&) {
                namespace utils = vm::runtime::utils;
                auto require = [](bool condition, const std::string& message) {
                    if (!condition) throw std::runtime_error(message);
                };
                const std::vector<std::string> callee = {"V", "K"};
                vm::runtime::TypeArgMap staged{{"#0", "Dog"}, {"#1", "Cat"}, {"#2", "Extra"}};
                utils::bindPositionalTypeArgs(staged, &callee);
                require(staged.size() == 2 && staged["V"] == "Dog" && staged["K"] == "Cat",
                        "positions take the callee's names; a position it does not declare is dropped");
                vm::runtime::TypeArgMap byName{{"T", "Dog"}};
                utils::bindPositionalTypeArgs(byName, &callee);
                require(byName.size() == 1 && byName["T"] == "Dog",
                        "a map staged by name (an older .mtc, a static call) is left as it is");
                vm::runtime::TypeArgMap unknownCallee{{"#0", "Dog"}};
                utils::bindPositionalTypeArgs(unknownCallee, nullptr);
                require(unknownCallee.empty(), "an unknown callee keeps nothing staged by position");
            });

        // === MYT-635: `new T[n]` for a type parameter is plain storage ===
        // A class sharing the parameter's name made it an array of that
        // class (non-null fresh slots), in one and two dimensions.
        addOutputVerificationTest("MYT-635 Type Parameter Array Ignores A Class Of The Same Name",
                        passPath + "myt635TypeParameterArrayIgnoresClassName.mt");
    }

    // === MYT-498: members inherited from a generic parent ===
    // `class Car extends Holder<Engine>`: the extends clause keeps its type
    // arguments, and every lookup of the parent by that spelling missed
    // (classes are registered as Holder).
    void GenericsTestSuite::registerMyt498Tests()
    {
        // === MYT-498: bare reads and writes of inherited fields ===
        addOutputVerificationTest("MYT-498 Bare Read Of A Generic Parent's Field",
                        passPath + "myt498BareReadGenericParent.mt");
        addMtcRoundTripTest("MYT-498 Bare Read Of A Generic Parent's Field (.mtc)",
                        passPath + "myt498BareReadGenericParent.mt");
        addOutputVerificationTest("MYT-498 Bare Read Through A Plain Parent (Control)",
                        passPath + "myt498PlainParentControl.mt");
        addOutputVerificationTest("MYT-498 Bare Write Stores The Inherited Field",
                        passPath + "myt498BareWrite.mt");
        addOutputVerificationTest("MYT-498 Compound Assignment And Increments",
                        passPath + "myt498CompoundAndIncDec.mt");
        addOutputVerificationTest("MYT-498 Inherited Static Field",
                        passPath + "myt498StaticField.mt");
        addOutputVerificationTest("MYT-498 Depth 2 And 3",
                        passPath + "myt498Depth.mt");
        addOutputVerificationTest("MYT-498 Multi-Letter Type Parameter",
                        passPath + "myt498MultiLetterParam.mt");
        addOutputVerificationTest("MYT-498 Array, Nullable And List Field Shapes",
                        passPath + "myt498FieldShapes.mt");
        addOutputVerificationTest("MYT-498 Bare Fields Inside Lambdas",
                        passPath + "myt498LambdaBody.mt");
        addOutputVerificationTest("MYT-498 Locals And Parameters Still Shadow",
                        passPath + "myt498Shadowing.mt");
        addTestFromFile("MYT-498 Bare Write Is Type-Checked Through The Clause",
                        errorPath + "myt498BareWriteTypeMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign Tag to Num");
        addTestFromFile("MYT-498 Private Parent Field Stays Private",
                        errorPath + "myt498PrivateParentFieldRead.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access private field 'secret' of class 'Base' from class 'Kid'");
        addTestFromFile("MYT-498 Final Inherited Field Is Not Assignable",
                        errorPath + "myt498FinalInheritedWrite.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot modify final field 'fixed' inherited from class 'Base'");
        addTestFromFile("MYT-498 Instance Field Not Visible In A Static Method",
                        errorPath + "myt498InstanceFieldInStaticMethod.mt",
                        TestType::ERROR_EXPECTED,
                        "Variable 'count' is not defined");

        // === MYT-498: other lookups of a generic parent by its spelling ===
        addOutputVerificationTest("MYT-498 Inherited Static Methods, Protected Too",
                        passPath + "myt498InheritedStaticMethod.mt");
        addOutputVerificationTest("MYT-498 Implicit Parent Constructor And Initializers",
                        passPath + "myt498ImplicitSuperConstructor.mt");
        addOutputVerificationTest("MYT-498 Exception With A Generic Parent: catch And @Throw",
                        passPath + "myt498GenericExceptionParent.mt");
        addOutputVerificationTest("MYT-498 @AllArgsConstructor Takes A Generic Parent's Fields",
                        passPath + "myt498LombokGenericParent.mt");
        addOutputVerificationTest("MYT-498 for-each Over A Generic Iterable Parent",
                        passPath + "myt498IterableGenericParent.mt");
        addOutputVerificationTest("MYT-498 No Structural equals Over A Generic Parent's Subclass",
                        passPath + "myt498StructuralEqualityGenericParent.mt");
        // The parent-conflict rule (MYT-274) now sees a generic parent's
        // equals/hashCode. Not pinned: on this branch the pass manager still
        // reports a pass's exception as "Cannot compile null AST root" (fixed
        // by MYT-652).
        addTestFromFile("MYT-498 equals/hashCode Of A Generic Parent Must Be Overridden Together",
                        errorPath + "myt498EqualsConflictGenericParent.mt",
                        TestType::ERROR_EXPECTED);

        // === MYT-499: overrides seen through the whole extends clause ===
        addOutputVerificationTest("MYT-499 Override Of A T[] Parameter",
                        passPath + "myt499OverrideArrayParameter.mt");
        addTestFromFile("MYT-499 Override Of A T[] Parameter With Another Element Type",
                        errorPath + "myt499OverrideArrayParameterMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Method parameter type invariance violation in class 'PearTray'");
        addTestFromFile("MYT-499 Override Of A T? Parameter That Rejects Null",
                        errorPath + "myt499OverrideNarrowsNullable.mt",
                        TestType::ERROR_EXPECTED,
                        "Method parameter type invariance violation in class 'PickyTray'");
        addOutputVerificationTest("MYT-499 Parent With A Nullable Type Argument",
                        passPath + "myt499ParentNullableArgument.mt");

        addOutputVerificationTest("MYT-499 Override With A Nullable Parameter Is Dispatched",
                        passPath + "myt499NullableParameterDispatch.mt");
        addMtcRoundTripTest("MYT-499 Override With A Nullable Parameter Is Dispatched (.mtc)",
                        passPath + "myt499NullableParameterDispatch.mt");
        addOutputVerificationTest("MYT-499 Override Replaces The Inherited Overload",
                        passPath + "myt499OverrideReplacesInheritedOverload.mt");

        addOutputVerificationTest("MYT-499 Override Dispatch In A Deep Hierarchy",
                        passPath + "myt499OverrideDispatchDeepHierarchy.mt");
        addMtcRoundTripTest("MYT-499 Override Dispatch In A Deep Hierarchy (.mtc)",
                        passPath + "myt499OverrideDispatchDeepHierarchy.mt");

        addMtcRoundTripTest("MYT-499 Parent With A Nullable Type Argument (.mtc)",
                        passPath + "myt499ParentNullableArgument.mt");

        addOutputVerificationTest("MYT-499 Lombok Constructor With A Nullable Type Argument",
                        passPath + "myt499LombokNullableArgument.mt");

        // === A type parameter hides a class of the same name ===
        addOutputVerificationTest("Type Parameter Named Like A Class",
                        passPath + "typeParameterNamedLikeClass.mt");

        // === A type parameter has the methods of its bounds and of Object ===
        addOutputVerificationTest("Type Parameter Methods Of Bounds",
                        passPath + "typeParameterMethodsOfBounds.mt");
        addMtcRoundTripTest("Type Parameter Methods Of Bounds (.mtc)",
                        passPath + "typeParameterMethodsOfBounds.mt");
        addTestFromFile("Type Parameter Unknown Method",
                        errorPath + "typeParameterUnknownMethod.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'fly' not found on type parameter 'Elem' (bound: Animal)");
        addTestFromFile("Type Parameter Unknown Method, No Bound",
                        errorPath + "typeParameterUnknownMethodUnbounded.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'speak' not found on type parameter 'T' (bound: Object)");
        addTestFromFile("Type Parameter Unknown Method, Several Bounds",
                        errorPath + "typeParameterUnknownMethodSeveralBounds.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'weight' not found on type parameter 'Second'");
        addTestFromFile("Type Parameter Method Argument Count",
                        errorPath + "typeParameterMethodArity.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'speak' on type parameter 'T' (bound: Animal) does not take 0 argument(s)");

        // === MYT-740: `<T extends A, T extends B>` is one type parameter ===
        addOutputVerificationTest("MYT-740 Several Bounds, One Type Parameter",
                        passPath + "severalBoundsOneParameter.mt");
        addMtcRoundTripTest("MYT-740 Several Bounds, One Type Parameter (.mtc)",
                        passPath + "severalBoundsOneParameter.mt");
        const std::string twice = "Type parameter 'T' is declared twice. "
                                  "Several bounds are written one after the other: <T extends A, T extends B>.";
        addTestFromFile("MYT-740 Duplicate Type Parameter",
                        errorPath + "duplicateTypeParameter.mt", TestType::ERROR_EXPECTED, twice);
        addTestFromFile("MYT-740 Duplicate Type Parameter: No Second Bound",
                        errorPath + "duplicateTypeParameterUnbounded.mt", TestType::ERROR_EXPECTED, twice);
        addTestFromFile("MYT-740 Duplicate Type Parameter: Not Adjacent",
                        errorPath + "duplicateTypeParameterNotAdjacent.mt", TestType::ERROR_EXPECTED, twice);
        addTestFromFile("MYT-740 Duplicate Type Parameter: Same Bound",
                        errorPath + "duplicateTypeParameterSameBound.mt", TestType::ERROR_EXPECTED, twice);
        addTestFromFile("MYT-740 Several Bounds: The Second Violated",
                        errorPath + "severalBoundsSecondViolated.mt", TestType::ERROR_EXPECTED,
                        "Type argument 'Tag' of 'Both<Tag>' does not satisfy 'T extends Sized'");
        addTestFromFile("MYT-740 Several Bounds: Two Type Arguments",
                        errorPath + "severalBoundsTwoArguments.mt", TestType::ERROR_EXPECTED,
                        "Class 'Both' expects 1 type argument(s) but 2 provided");
        addTestFromFile("MYT-740 Several Bounds: Circular Second Bound",
                        errorPath + "severalBoundsCircular.mt", TestType::ERROR_EXPECTED,
                        "Circular dependency detected in generic type parameter 'T'");
        addTestFromFile("MYT-740 Interface Method Shadows A Type Parameter",
                        errorPath + "interfaceMethodShadowsTypeParameter.mt", TestType::ERROR_EXPECTED,
                        "Method generic type parameter 'T' shadows interface-level type parameter");

        // The number of type arguments was checked in `new` and implements only.
        addTestFromFile("MYT-740 Type Argument Count: Variable",
                        errorPath + "typeArgumentCountVariable.mt", TestType::ERROR_EXPECTED,
                        "Class 'Box' expects 1 type argument(s) but 2 provided");
        addTestFromFile("MYT-740 Type Argument Count: Interface Parameter",
                        errorPath + "typeArgumentCountInterface.mt", TestType::ERROR_EXPECTED,
                        "Interface 'Map' expects 2 type argument(s) but 1 provided");
        addTestFromFile("MYT-740 Type Argument Count: Nested In A Field",
                        errorPath + "typeArgumentCountNested.mt", TestType::ERROR_EXPECTED,
                        "Class 'Box' expects 1 type argument(s) but 2 provided");
        addTestFromFile("MYT-740 Type Argument Count: Not Generic",
                        errorPath + "typeArgumentCountNotGeneric.mt", TestType::ERROR_EXPECTED,
                        "Class 'Apple' is not generic but used with type arguments");
        addTestFromFile("MYT-740 Type Argument Count: Extends",
                        errorPath + "typeArgumentCountExtends.mt", TestType::ERROR_EXPECTED,
                        "Class 'Box' expects 1 type argument(s) but 2 provided");

        // === MYT-732: overrides compared with their type arguments ===
        addOutputVerificationTest("MYT-732 Overrides With Type Arguments Are Dispatched",
                        passPath + "myt732OverrideForms.mt");
        addMtcRoundTripTest("MYT-732 Overrides With Type Arguments Are Dispatched (.mtc)",
                        passPath + "myt732OverrideForms.mt");
        addOutputVerificationTest("MYT-732 Override Dispatch In A Hot Loop",
                        passPath + "myt732OverrideHot.mt");
        addOutputVerificationTest("MYT-732 Override Returns A Subtype",
                        passPath + "myt732OverrideReturns.mt");
        addTestFromFile("MYT-732 Override With Another Type Argument",
                        errorPath + "myt732TypeArgumentMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "invariance violation in class 'Sub': method 'take'");
        addTestFromFile("MYT-732 Override Against A Generic Parent's Bound Type",
                        errorPath + "myt732GenericParentMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "invariance violation in class 'Sub': method 'take'");
        addTestFromFile("MYT-732 One Matching Parameter Does Not Excuse Another",
                        errorPath + "myt732SecondParameterMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "invariance violation in class 'Sub': method 'take'");
        addTestFromFile("MYT-732 Override Mismatch Against A Grandparent",
                        errorPath + "myt732GrandparentMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "a parent method in 'Tray' but with different parameter types");
        addTestFromFile("MYT-732 Override With An Array Of Another Type Argument",
                        errorPath + "myt732ArrayArgumentMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "invariance violation in class 'Sub': method 'take'");
        addTestFromFile("MYT-732 Abstract Method Implemented With Another Type Argument",
                        errorPath + "myt732AbstractMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Concrete class 'Sub' must implement all abstract methods: take(Bag<Apple>)");
        addTestFromFile("MYT-732 Final Method Overridden Through A Type Parameter",
                        errorPath + "myt732FinalThroughTypeParameter.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot override final method 'take' from class 'Tray' in class 'Sub'");
        addTestFromFile("MYT-732 Access Narrowed Through A Type Parameter",
                        errorPath + "myt732NarrowedThroughTypeParameter.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot narrow access from 'public' to 'private'");
        addTestFromFile("MYT-732 Override Returns An Unrelated Class",
                        errorPath + "myt732ReturnTypeMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "has return type 'Pear' but parent method has return type 'Apple'");
        addTestFromFile("MYT-732 Override Returns Another Type Argument",
                        errorPath + "myt732ReturnTypeArgumentMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "has return type 'Bag<Pear>' but parent method has return type 'Bag<Apple>'");
        addTestFromFile("MYT-732 Override Returns Null Where The Parent Does Not",
                        errorPath + "myt732ReturnNullable.mt",
                        TestType::ERROR_EXPECTED,
                        "has return type 'Apple?' but parent method has return type 'Apple'");
        addTestFromFile("MYT-732 Override Promises Another Class",
                        errorPath + "myt732ReturnPromiseMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "has return type 'Promise<Pear>' but parent method has return type 'Promise<Apple>'");

        // === MYT-727: a nullable type argument reaches the members it binds ===
        addOutputVerificationTest("MYT-727 Null Through A Nullable Binding",
                        passPath + "myt727NullableReceiverArgument.mt");
        addMtcRoundTripTest("MYT-727 Null Through A Nullable Binding (.mtc)",
                        passPath + "myt727NullableReceiverArgument.mt");
        addOutputVerificationTest("MYT-727 Primitive Boxed For A Nullable Binding",
                        passPath + "myt727NullableBoxArgument.mt");
        addOutputVerificationTest("MYT-727 Nullable Binding In A Hot Function",
                        passPath + "myt727NullableReceiverHot.mt");
        addOutputVerificationTest("MYT-727 Async Function Returns Null",
                        passPath + "myt727AsyncNullable.mt");
        addTestFromFile("MYT-727 A Method Result Of A Nullable Binding Is Checked",
                        errorPath + "myt727UncheckedMethodResult.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'grams' on nullable receiver");
        addTestFromFile("MYT-727 A Field Of A Nullable Binding Is Checked",
                        errorPath + "myt727UncheckedField.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'grams' on nullable receiver");
        addTestFromFile("MYT-727 An Inherited Member Of A Nullable Binding Is Checked",
                        errorPath + "myt727UncheckedInherited.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'grams' on nullable receiver");
        addTestFromFile("MYT-727 A Call Chain Of A Nullable Binding Is Checked",
                        errorPath + "myt727UncheckedChain.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'grams' on nullable receiver");
        addTestFromFile("MYT-727 A Bare Inherited Field Of A Nullable Binding Is Checked",
                        errorPath + "myt727UncheckedBareField.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'grams' on nullable receiver");
        addTestFromFile("MYT-727 A Super Call Of A Nullable Binding Is Checked",
                        errorPath + "myt727UncheckedSuperCall.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'grams' on nullable receiver");
        addTestFromFile("MYT-727 A Result Of A New Object With A Nullable Binding Is Checked",
                        errorPath + "myt727UncheckedNew.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access field 'grams' on nullable receiver");
        addTestFromFile("MYT-727 A Nullable Result Assigned To A Non-Null Variable",
                        errorPath + "myt727UncheckedAssign.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign nullable value to non-nullable type 'Apple'");
        addTestFromFile("MYT-727 A Nullable Result Passed To A Non-Null Parameter",
                        errorPath + "myt727UncheckedArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot pass nullable value to non-nullable parameter 1 of 'gramsOf'");
        addTestFromFile("MYT-727 A Nullable Result Returned As Non-Null",
                        errorPath + "myt727UncheckedReturn.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot return nullable value from function with non-nullable return type 'Apple'");
        addTestFromFile("MYT-727 An Awaited Nullable Value Is Checked",
                        errorPath + "myt727UncheckedAwait.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign nullable value to non-nullable type 'Apple'");
        addTestFromFile("MYT-727 Null Passed Where The Binding Is Not Nullable",
                        errorPath + "myt727NullToNonNullBinding.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot pass nullable value to non-nullable parameter 1 of 'set'. Parameter type is 'Apple'");

        // A nullable type argument at a call: id<Apple?>(null) was a parse error.
        addOutputVerificationTest("Nullable Type Argument Of A Call",
                        passPath + "nullableCallTypeArgument.mt");
        addMtcRoundTripTest("Nullable Type Argument Of A Call (.mtc)",
                        passPath + "nullableCallTypeArgument.mt");
        addTestFromFile("Nullable Type Argument: Function Call Result Is Nullable",
                        errorPath + "nullableCallTypeArgumentFunction.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign nullable value to non-nullable type 'Apple'");
        addTestFromFile("Nullable Type Argument: Static Call Result Is Nullable",
                        errorPath + "nullableCallTypeArgumentStatic.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign nullable value to non-nullable type 'Apple'");
        addTestFromFile("Nullable Type Argument: Method Call Result Is Nullable",
                        errorPath + "nullableCallTypeArgumentMethod.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign nullable value to non-nullable type 'Apple'");
        addTestFromFile("Nullable Type Argument: Interface Call Result Is Nullable",
                        errorPath + "nullableCallTypeArgumentInterface.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign nullable value to non-nullable type 'Apple'");
        // `x isClassOf Pair<A>` compared the spelling: it was false for every pair.
        addOutputVerificationTest("Type Test Over A Type Parameter",
                        passPath + "typeTestOverTypeParameter.mt");
        addMtcRoundTripTest("Type Test Over A Type Parameter (.mtc)",
                        passPath + "typeTestOverTypeParameter.mt");
        addOutputVerificationTest("Type Test Over The Type Parameter Of A Returned Function",
                        passPath + "typeTestUnknownTypeParameter.mt");

        // A bound that names no type was satisfied by every type argument.
        addOutputVerificationTest("Names In Bounds",
                        passPath + "boundNames.mt");
        addMtcRoundTripTest("Names In Bounds (.mtc)",
                        passPath + "boundNames.mt");
        addTestFromFile("Unknown Name In A Bound: Class",
                        errorPath + "unknownBoundClass.mt",
                        TestType::ERROR_EXPECTED,
                        "Undefined type 'Nmaed'. Did you forget to import it?");
        addTestFromFile("Unknown Name In A Bound: Interface",
                        errorPath + "unknownBoundInterface.mt",
                        TestType::ERROR_EXPECTED,
                        "Undefined type 'Nmaed'. Did you forget to import it?");
        addTestFromFile("Unknown Name In A Bound: Function",
                        errorPath + "unknownBoundFunction.mt",
                        TestType::ERROR_EXPECTED,
                        "Undefined type 'Nmaed'. Did you forget to import it?");
        addTestFromFile("Unknown Name In A Bound: Method",
                        errorPath + "unknownBoundMethod.mt",
                        TestType::ERROR_EXPECTED,
                        "Undefined type 'Nmaed'. Did you forget to import it?");
        addTestFromFile("Unknown Name In A Bound: Nested",
                        errorPath + "unknownBoundNested.mt",
                        TestType::ERROR_EXPECTED,
                        "Undefined type 'Nmaed'. Did you forget to import it?");

        // === MYT-731: type arguments checked against bounds (calls: MYT-43) ===
        addOutputVerificationTest("MYT-731 Bounds Satisfied",
                        passPath + "myt731BoundsSatisfied.mt");
        addMtcRoundTripTest("MYT-731 Bounds Satisfied (.mtc)",
                        passPath + "myt731BoundsSatisfied.mt");
        addTestFromFile("MYT-731 Bound Violated: An implements clause",
                        errorPath + "myt731Implements.mt",
                        TestType::ERROR_EXPECTED,
                        "Type argument 'Pear' of 'Sink<Pear>' does not satisfy 'T extends Named'");
        addTestFromFile("MYT-731 Bound Violated: An extends clause",
                        errorPath + "myt731Extends.mt",
                        TestType::ERROR_EXPECTED,
                        "Type argument 'Pear' of 'Box<Pear>' does not satisfy 'T extends Named'");
        addTestFromFile("MYT-731 Bound Violated: An interface's extends clause",
                        errorPath + "myt731InterfaceExtends.mt",
                        TestType::ERROR_EXPECTED,
                        "Type argument 'Pear' of 'Sink<Pear>' does not satisfy 'T extends Named'");
        addTestFromFile("MYT-731 Bound Violated: A new expression",
                        errorPath + "myt731New.mt",
                        TestType::ERROR_EXPECTED,
                        "Type argument 'Pear' of 'Box<Pear>' does not satisfy 'T extends Named'");
        addTestFromFile("MYT-731 Bound Violated: A nested type argument",
                        errorPath + "myt731NestedArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "Type argument 'Pear' of 'Box<Pear>' does not satisfy 'T extends Named'");
        addTestFromFile("MYT-731 Bound Violated: A parameter type",
                        errorPath + "myt731ParameterType.mt",
                        TestType::ERROR_EXPECTED,
                        "Type argument 'Pear' of 'Box<Pear>' does not satisfy 'T extends Named'");
        addTestFromFile("MYT-731 Bound Violated: A constructor parameter type",
                        errorPath + "myt731ConstructorParameter.mt",
                        TestType::ERROR_EXPECTED,
                        "Type argument 'Pear' of 'Box<Pear>' does not satisfy 'T extends Named'");
        addTestFromFile("MYT-731 Bound Violated: A return type in an interface",
                        errorPath + "myt731InterfaceMethod.mt",
                        TestType::ERROR_EXPECTED,
                        "Type argument 'Pear' of 'Box<Pear>' does not satisfy 'T extends Named'");
        addTestFromFile("MYT-731 Bound Violated: A field type",
                        errorPath + "myt731FieldType.mt",
                        TestType::ERROR_EXPECTED,
                        "Type argument 'Pear' of 'Box<Pear>' does not satisfy 'T extends Named'");
        addTestFromFile("MYT-731 Bound Violated: A local variable type",
                        errorPath + "myt731LocalType.mt",
                        TestType::ERROR_EXPECTED,
                        "Type argument 'Pear' of 'Box<Pear>' does not satisfy 'T extends Named'");
        addTestFromFile("MYT-731 Bound Violated: A cast",
                        errorPath + "myt731Cast.mt",
                        TestType::ERROR_EXPECTED,
                        "Type argument 'Pear' of 'Box<Pear>' does not satisfy 'T extends Named'");
        addTestFromFile("MYT-731 Bound Violated: A type written in a super(...) argument",
                        errorPath + "myt731SuperArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "Type argument 'Pear' of 'Box<Pear>' does not satisfy 'T extends Named'");
        addTestFromFile("MYT-731 Bound Violated: A type written as a call's type argument",
                        errorPath + "myt731CallArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "Type argument 'Pear' of 'Box<Pear>' does not satisfy 'T extends Named'");
        addTestFromFile("MYT-731 Bound Violated: A type parameter without the bound",
                        errorPath + "myt731UnboundedParameter.mt",
                        TestType::ERROR_EXPECTED,
                        "Type argument 'U' of 'Box<U>' does not satisfy 'T extends Named'");
        addTestFromFile("MYT-731 Bound Violated: A class as the bound",
                        errorPath + "myt731ClassBound.mt",
                        TestType::ERROR_EXPECTED,
                        "Type argument 'Named' of 'Crate<Named>' does not satisfy 'T extends Fig'");
        addTestFromFile("MYT-731 Bound Violated: A bound met with another type argument",
                        errorPath + "myt731BoundArguments.mt",
                        TestType::ERROR_EXPECTED,
                        "Type argument 'Num' of 'Sorted<Num>' does not satisfy 'T extends Ranked<T>'");
        addTestFromFile("MYT-731 Bound Violated: An array where a class is asked for",
                        errorPath + "myt731ArrayArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "Type argument 'Fig[]' of 'Box<Fig[]>' does not satisfy 'T extends Named'");
        addTestFromFile("MYT-731 Bound Violated: A type written in a bound",
                        errorPath + "myt731InBound.mt",
                        TestType::ERROR_EXPECTED,
                        "Type argument 'Pear' of 'Box<Pear>' does not satisfy 'T extends Named'");
        addTestFromFile("MYT-731 Bound Violated: A class and bound of another module",
                        errorPath + "myt731Imported.mt",
                        TestType::ERROR_EXPECTED,
                        "Type argument 'Pear' of 'BoundedBox<Pear>' does not satisfy 'T extends BoundedNamed'");

        // === A lambda keeps the type arguments of the call that made it ===
        addOutputVerificationTest("Lambda Keeps The Type Arguments Of Its Maker",
                        passPath + "lambdaKeepsTypeArguments.mt");
        addMtcRoundTripTest("Lambda Keeps The Type Arguments Of Its Maker (.mtc)",
                        passPath + "lambdaKeepsTypeArguments.mt");
        addOutputVerificationTest("Inherited Methods Read Their Own Type Parameters",
                        passPath + "inheritedMethodTypeParameters.mt");
        addMtcRoundTripTest("Inherited Methods Read Their Own Type Parameters (.mtc)",
                        passPath + "inheritedMethodTypeParameters.mt");
        addOutputVerificationTest("Equals Of A Type Parameter Runs For Its Type Argument",
                        passPath + "equalsOfTypeParameter.mt");
        addMtcRoundTripTest("Equals Of A Type Parameter Runs For Its Type Argument (.mtc)",
                        passPath + "equalsOfTypeParameter.mt");
        addOutputVerificationTest("An Array Of A Type Parameter Knows Its Element Type",
                        passPath + "arrayOfTypeParameter.mt");
        addMtcRoundTripTest("An Array Of A Type Parameter Knows Its Element Type (.mtc)",
                        passPath + "arrayOfTypeParameter.mt");
        // An array literal of T values, and a generic class with a one-letter name.
        addOutputVerificationTest("An Array Literal Of Type Parameter Values Knows Its Element Type",
                        passPath + "arrayLiteralOfTypeParameter.mt");
        addMtcRoundTripTest("An Array Literal Of Type Parameter Values Knows Its Element Type (.mtc)",
                        passPath + "arrayLiteralOfTypeParameter.mt");
        addOutputVerificationTest("A Generic Class With A One-Letter Name",
                        passPath + "oneLetterGenericClass.mt");
        addMtcRoundTripTest("A Generic Class With A One-Letter Name (.mtc)",
                        passPath + "oneLetterGenericClass.mt");
        addTestFromFile("One-Letter Generic Class: Argument Type",
                        errorPath + "oneLetterClassArgumentType.mt",
                        TestType::ERROR_EXPECTED,
                        "Function 'eat' parameter 1 expects H<Apple> but got H<Pear>");
        addTestFromFile("One-Letter Generic Class: Field Type",
                        errorPath + "oneLetterClassFieldType.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot assign H<Pear> to H<Apple>");
        addTestFromFile("One-Letter Generic Class: Return Type",
                        errorPath + "oneLetterClassReturnType.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot assign H<Apple> to H<Pear>");
        addTestFromFile("One-Letter Generic Class: Raw",
                        errorPath + "oneLetterClassRaw.mt",
                        TestType::ERROR_EXPECTED,
                        "Generic type 'H' requires type arguments");
        addOutputVerificationTest("An Array Of A Parameterized Type Takes Its Subtypes",
                        passPath + "arrayElementSubtypes.mt");
        addOutputVerificationTest("A Type Parameter Widens To Object And Its Bounds",
                        passPath + "typeParameterWidens.mt");
        addTestFromFile("A Type Parameter Is Not Another Type",
                        errorPath + "typeParameterWidensToOtherType.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot assign T to Other");

        addOutputVerificationTest("MYT-742 Type Arguments Through 100 Ancestors",
                        passPath + "deepGenericInheritance.mt");
        addMtcRoundTripTest("MYT-742 Type Arguments Through 100 Ancestors (.mtc)",
                        passPath + "deepGenericInheritance.mt");

        // A type parameter bound to a value class names that class: a write
        // through it changes the variable, as in C#.
        addOutputVerificationTest("Writes Through A Value Class Bound",
                        passPath + "valueClassBoundWrites.mt");
        addTestFromFile("Write Through A Value Class Bound: Final Variable",
                        errorPath + "valueClassBoundFinalParameter.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot modify a field of final variable 'kept'");
        addTestFromFile("Write Through A Value Class Bound: Final Field",
                        errorPath + "valueClassBoundFinalField.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot modify a field of final field 'center'");
        addTestFromFile("Write Through A Value Class Bound: Type Of The Value",
                        errorPath + "valueClassBoundStoreType.mt",
                        TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign string to int");

        // The result of a generic function has the type its type argument gives.
        addOutputVerificationTest("Result Of A Generic Function",
                        passPath + "genericFunctionResult.mt");
        addMtcRoundTripTest("Result Of A Generic Function (.mtc)",
                        passPath + "genericFunctionResult.mt");
        addTestFromFile("Result Of A Generic Function Assigned To Another Class",
                        errorPath + "genericFunctionResult.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot assign Apple to Pear");
        addTestFromFile("Result Of A Generic Function Returned As Another Class",
                        errorPath + "genericFunctionResultReturned.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot assign Apple to Pear");

        // MYT-743: arguments that disagree on T are reported at the call.
        addTestFromFile("MYT-743 Place Of A Conflict Between Arguments",
                        errorPath + "myt743InferConflictPlace.mt",
                        TestType::ERROR_EXPECTED,
                        "myt743InferConflictPlace.mt:7:42: Type parameter 'T' cannot be both 'Int' and 'String'");
        addTestFromFile("MYT-743 Place Of A Conflict Between Type Arguments",
                        errorPath + "myt743InferNestedConflictPlace.mt",
                        TestType::ERROR_EXPECTED,
                        "myt743InferNestedConflictPlace.mt:11:67: Type inference conflict for parameter 'T'");
        // MYT-744: a type parameter named in a call is the caller's.
        addOutputVerificationTest("MYT-744 Type Parameter Of The Caller",
                        passPath + "myt744CallerTypeParameter.mt");
        addMtcRoundTripTest("MYT-744 Type Parameter Of The Caller (.mtc)",
                        passPath + "myt744CallerTypeParameter.mt");
        addTestFromFile("MYT-744 Type Parameter Of The Caller In A Method Result",
                        errorPath + "myt744CallerTMethodResult.mt",
                        TestType::ERROR_EXPECTED,
                        "myt744CallerTMethodResult.mt:14:13: Type mismatch: cannot assign T to Int");
        addTestFromFile("MYT-744 Type Parameter Of The Caller In A Field Of A Result",
                        errorPath + "myt744CallerTFieldOfResult.mt",
                        TestType::ERROR_EXPECTED,
                        "myt744CallerTFieldOfResult.mt:14:9: Type mismatch: cannot assign T to Int");
        addTestFromFile("MYT-744 Type Parameter Of The Caller As An Argument",
                        errorPath + "myt744CallerTArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "myt744CallerTArgument.mt:14:13: Method 'set' parameter 1 expects Int but got T");
        addTestFromFile("MYT-744 Type Parameter Of The Caller Stored Into A Field",
                        errorPath + "myt744CallerTFieldStore.mt",
                        TestType::ERROR_EXPECTED,
                        "myt744CallerTFieldStore.mt:14:18: Type mismatch: cannot assign T to Int");
        addTestFromFile("MYT-744 Type Parameter Of The Caller For An Inherited Method",
                        errorPath + "myt744CallerTInherited.mt",
                        TestType::ERROR_EXPECTED,
                        "myt744CallerTInherited.mt:15:14: Method 'set' parameter 1 expects Int but got T");
        addTestFromFile("MYT-744 Type Parameter Of The Caller May Be Null",
                        errorPath + "myt744CallerTNullable.mt",
                        TestType::ERROR_EXPECTED,
                        "myt744CallerTNullable.mt:15:11: Cannot assign nullable value to non-nullable type 'T'");
        addTestFromFile("MYT-744 Type Parameter Of The Caller In An Interface Method",
                        errorPath + "myt744CallerTInterface.mt",
                        TestType::ERROR_EXPECTED,
                        "myt744CallerTInterface.mt:9:13: Type mismatch: cannot assign T to Int");
        // MYT-744: a promise in an interface's method is a known type.
        addOutputVerificationTest("MYT-744 Promises Through An Interface",
                        passPath + "myt744InterfacePromise.mt");
        addTestFromFile("MYT-744 Promise Missing In An Argument Of A Collection",
                        errorPath + "myt744InterfacePromiseArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "myt744InterfacePromiseArgument.mt:6:6: Method 'add' parameter 1 expects Promise<Int> but got Int");
        addTestFromFile("MYT-744 Promise Missing In An Argument Of An Interface Method",
                        errorPath + "myt744InterfacePromiseParameter.mt",
                        TestType::ERROR_EXPECTED,
                        "myt744InterfacePromiseParameter.mt:7:8: Method 'put' parameter 1 expects Promise<Int> but got Int");
        addTestFromFile("MYT-744 Promise Missing In A Result Taken As Its Value",
                        errorPath + "myt744InterfacePromiseResult.mt",
                        TestType::ERROR_EXPECTED,
                        "myt744InterfacePromiseResult.mt:6:5: Type mismatch: cannot assign Promise<Int> to Int");
        // A value of type T is an Object, or what the bound of T says.
        addOutputVerificationTest("Value Of A Type Parameter As An Argument",
                        passPath + "typeParameterArgument.mt");
        addMtcRoundTripTest("Value Of A Type Parameter As An Argument (.mtc)",
                        passPath + "typeParameterArgument.mt");
        addTestFromFile("Value Of A Type Parameter For A String Parameter",
                        errorPath + "typeParameterArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'take' parameter 1 expects String but got T");
        addTestFromFile("Value Of A Type Parameter For Another Class Than Its Bound",
                        errorPath + "typeParameterArgumentBound.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'take' parameter 1 expects Pear but got Item");

        // The classes on the way down may name a type parameter differently.
        addOutputVerificationTest("Override That Names The Type Parameter Differently",
                        passPath + "overrideRenamedParameter.mt");
        addMtcRoundTripTest("Override That Names The Type Parameter Differently (.mtc)",
                        passPath + "overrideRenamedParameter.mt");
        registerUnboundParameterTests();
    }

    void GenericsTestSuite::registerUnboundParameterTests()
    {
        addOutputVerificationTest("MYT-744 Static Members And Parents Of Generic Classes",
                        passPath + "myt744StaticAndParents.mt");
        addMtcRoundTripTest("MYT-744 Static Members And Parents Of Generic Classes (.mtc)",
                        passPath + "myt744StaticAndParents.mt");
        addTestFromFile("MYT-744 Unbound Type Parameter: A generic parent class",
                        errorPath + "myt744RawParentClass.mt",
                        TestType::ERROR_EXPECTED,
                        "myt744RawParentClass.mt:6:7: Class 'Box' expects 1 type argument(s) but 0 provided");
        addTestFromFile("MYT-744 Unbound Type Parameter: A generic parent interface",
                        errorPath + "myt744RawParentInterface.mt",
                        TestType::ERROR_EXPECTED,
                        "myt744RawParentInterface.mt:3:11: Interface 'Pair' expects 2 type argument(s) but 0 provided");
        addTestFromFile("MYT-744 Unbound Type Parameter: A generic interface in an implements clause",
                        errorPath + "myt744RawImplements.mt",
                        TestType::ERROR_EXPECTED,
                        "myt744RawImplements.mt:4:7: Interface 'Source' expects 1 type argument");
        addTestFromFile("MYT-744 Unbound Type Parameter: A static method parameter",
                        errorPath + "myt744StaticParameter.mt",
                        TestType::ERROR_EXPECTED,
                        "myt744StaticParameter.mt:4:5: Static method 'wrap' cannot use the type parameter 'T' of its class 'Box'");
        addTestFromFile("MYT-744 Unbound Type Parameter: A static method result",
                        errorPath + "myt744StaticReturn.mt",
                        TestType::ERROR_EXPECTED,
                        "myt744StaticReturn.mt:4:5: Static method 'make' cannot use the type parameter 'T' of its class 'Box'");
        addTestFromFile("MYT-744 Unbound Type Parameter: A static method body",
                        errorPath + "myt744StaticBody.mt",
                        TestType::ERROR_EXPECTED,
                        "myt744StaticBody.mt:4:81: Static method 'test' cannot use the type parameter 'U' of its class 'Two'");
        addTestFromFile("MYT-744 Unbound Type Parameter: A lambda in a static method",
                        errorPath + "myt744StaticLambda.mt",
                        TestType::ERROR_EXPECTED,
                        "myt744StaticLambda.mt:6:29: Static method 'run' cannot use the type parameter 'T' of its class 'Box'");
        addTestFromFile("MYT-744 Unbound Type Parameter: A static field",
                        errorPath + "myt744StaticField.mt",
                        TestType::ERROR_EXPECTED,
                        "myt744StaticField.mt:3:22: Static field 'last' cannot use the type parameter 'T' of its class 'Box'");

        // === MYT-753: super.method<Type>(...) ===
        addOutputVerificationTest("MYT-753 Type Arguments Of A Super Call",
                        passPath + "myt753SuperTypeArguments.mt");
        addMtcRoundTripTest("MYT-753 Type Arguments Of A Super Call (.mtc)",
                        passPath + "myt753SuperTypeArguments.mt");
        addOutputVerificationTest("MYT-753 Type Arguments Of A Super Call Are Inferred",
                        passPath + "myt753SuperInferred.mt");
        addMtcRoundTripTest("MYT-753 Type Arguments Of A Super Call Are Inferred (.mtc)",
                        passPath + "myt753SuperInferred.mt");
        addTestFromFile("MYT-753 Super Call That Says No Type Argument",
                        errorPath + "myt753SuperNothingSaysIt.mt", TestType::ERROR_EXPECTED,
                        "Cannot infer type parameter(s) 'T' for method 'none'. Provide explicit type arguments like 'none<Type>(...)'");
        addOutputVerificationTest("MYT-753 Super Call Of An Overloaded Generic Method",
                        passPath + "myt753SuperOverloads.mt");
        addMtcRoundTripTest("MYT-753 Super Call Of An Overloaded Generic Method (.mtc)",
                        passPath + "myt753SuperOverloads.mt");
        addTestFromFile("MYT-753 Inferred Super Call With Another Result",
                        errorPath + "myt753SuperInferredResult.mt", TestType::ERROR_EXPECTED,
                        "Type mismatch: cannot assign Box<Int> to Box<String>");
        addTestFromFile("MYT-753 Super Call With Too Few Type Arguments",
                        errorPath + "myt753SuperTypeArgumentCount.mt",
                        TestType::ERROR_EXPECTED, "expects 2 type argument(s), but got 1");

        // === MYT-752: the arguments of a call decide its type arguments ===
        addOutputVerificationTest("MYT-752 Infer Through A Supertype",
                        passPath + "myt752InferThroughSupertype.mt");
        addMtcRoundTripTest("MYT-752 Infer Through A Supertype (.mtc)",
                        passPath + "myt752InferThroughSupertype.mt");
        addOutputVerificationTest("MYT-752 Infer A Common Supertype",
                        passPath + "myt752InferCommonSupertype.mt");
        addMtcRoundTripTest("MYT-752 Infer A Common Supertype (.mtc)",
                        passPath + "myt752InferCommonSupertype.mt");
        addTestFromFile("MYT-752 Inferred Result Does Not Fit",
                        errorPath + "myt752InferResultDoesNotFit.mt",
                        TestType::ERROR_EXPECTED,
                        "Type parameter 'T' inferred as 'Dog' from arguments but expected type suggests 'Pear'");
        addTestFromFile("MYT-752 No Common Type But Object",
                        errorPath + "myt752InferNoCommonType.mt",
                        TestType::ERROR_EXPECTED,
                        "Type parameter 'T' cannot be both 'Dog' and 'Pear'");
        addTestFromFile("MYT-752 The List Argument Decides",
                        errorPath + "myt752InferListDecides.mt",
                        TestType::ERROR_EXPECTED,
                        "Function 'addTo' parameter 2 expects Dog but got Cat");
        addOutputVerificationTest("MYT-752 The Target Widens A Type Argument",
                        passPath + "myt752TargetWidens.mt");
        addMtcRoundTripTest("MYT-752 The Target Widens A Type Argument (.mtc)",
                        passPath + "myt752TargetWidens.mt");
        registerTypeParameterTests();
    }

    void GenericsTestSuite::registerTypeParameterTests()
    {
        addOutputVerificationTest("MYT-752 A Type Parameter Is A Type",
                        passPath + "myt752TypeParameterIsAType.mt");
        addMtcRoundTripTest("MYT-752 A Type Parameter Is A Type (.mtc)",
                        passPath + "myt752TypeParameterIsAType.mt");
        addOutputVerificationTest("MYT-752 Equals With An Argument Of Another Type",
                        passPath + "myt752EqualsOfAnotherType.mt");
        addMtcRoundTripTest("MYT-752 Equals With An Argument Of Another Type (.mtc)",
                        passPath + "myt752EqualsOfAnotherType.mt");
        addOutputVerificationTest("MYT-749 Type Arguments From Elements That May Be Null",
                        passPath + "myt749InferFromNullableElements.mt");
        addMtcRoundTripTest("MYT-749 Type Arguments From Elements That May Be Null (.mtc)",
                        passPath + "myt749InferFromNullableElements.mt");
        addOutputVerificationTest("MYT-749 A Type Argument That May Be Null",
                        passPath + "myt749NullableBindingKept.mt");
        addMtcRoundTripTest("MYT-749 A Type Argument That May Be Null (.mtc)",
                        passPath + "myt749NullableBindingKept.mt");
        addOutputVerificationTest("MYT-749 An Array As A Type Argument Without The Mark Of Its Elements",
                        passPath + "myt749ArrayArgumentWithoutMark.mt");
        addOutputVerificationTest("MYT-752 The Bindings Of A Nested Call",
                        passPath + "myt752NestedCallBindings.mt");
        addOutputVerificationTest("MYT-752 An Object Of An Unknown Type Argument",
                        passPath + "myt752ObjectOfUnknownArgument.mt");
        addMtcRoundTripTest("MYT-752 An Object Of An Unknown Type Argument (.mtc)",
                        passPath + "myt752ObjectOfUnknownArgument.mt");
        addOutputVerificationTest("MYT-752 A Target Binds An Open Parameter",
                        passPath + "myt752TargetBindsParameter.mt");
        addMtcRoundTripTest("MYT-752 A Target Binds An Open Parameter (.mtc)",
                        passPath + "myt752TargetBindsParameter.mt");
        addOutputVerificationTest("MYT-752 Type Arguments Of A Method Are Inferred",
                        passPath + "myt752MethodInference.mt");
        addMtcRoundTripTest("MYT-752 Type Arguments Of A Method Are Inferred (.mtc)",
                        passPath + "myt752MethodInference.mt");
        addOutputVerificationTest("MYT-752 A Generic Method Calls Itself",
                        passPath + "myt752RecursiveMethod.mt");
        addMtcRoundTripTest("MYT-752 A Generic Method Calls Itself (.mtc)",
                        passPath + "myt752RecursiveMethod.mt");
        for (const auto& [fixture, message] : std::vector<std::pair<std::string, std::string>>{
                 {"myt749NullableElementResult", "Cannot assign nullable value to non-nullable type 'Int'"},
                 {"myt749NullableElementArgument", "Cannot pass nullable value to non-nullable parameter 1 of 'take'"},
                 {"myt749NullableBoxResult", "Cannot assign nullable value to non-nullable type 'Int'"},
                 {"myt749NullableElementReturn", "Cannot return nullable value from function"},
                 {"myt749NullableElementMethod", "Cannot return nullable value from function"},
                 {"myt749NullableElementSuper", "Cannot return nullable value from function"},
                 {"myt752MethodResult", "Type mismatch: cannot assign Box<String> to Box<Int>"},
                 {"myt752MethodOpen", "Cannot infer type parameter(s) 'T' for method 'none'. Provide explicit type arguments like 'none<Type>(...)'"},
                 {"myt752TargetRefusesArgument", "Type parameter 'T' inferred as 'Box<Dog>' from arguments but expected type suggests 'Box<Animal>'"},
                 {"myt752TargetRefusesSecond", "Type parameter 'T' cannot be both 'Dog' and 'Rock'"},
                 {"myt752TargetOfNoUse", "Cannot infer type parameter(s) 'T' for function 'empty'"},
                 {"myt752ParamReturn", "Type mismatch: cannot assign Box<Num> to Box<T> (T is a type parameter of 'wrap' and may be any type)"},
                 {"myt752ParamAssignment", "Type mismatch: cannot assign U to T (T is a type parameter of 'second' and may be any type)"},
                 {"myt752ParamPrimitive", "Type mismatch: cannot assign primitive int to object type T (T is a type parameter of 'five' and may be any type)"},
                 {"myt752ParamFieldPrimitive", "Type mismatch: cannot assign primitive int to object type T (T is a type parameter of 'Cell' and may be any type)"},
                 {"myt752ParamField", "Type mismatch: cannot assign Box<Num> to Box<T> (T is a type parameter of 'chain' and may be any type)"},
                 {"myt752ParamMethodArg", "Method 'chain' parameter 1 expects Box<T> but got Box<Num> (T is a type parameter of 'chain' and may be any type)"},
                 {"myt752ParamMethodValue", "Method 'put' parameter 1 expects T but got Num (T is a type parameter of 'fill' and may be any type)"},
                 {"myt752ParamInterfaceArg", "Method 'take' parameter 1 expects Box<T> but got Box<Num> (T is a type parameter of 'pass' and may be any type)"},
                 {"myt752ParamOwnCall", "Method 'place' parameter 1 expects Box<T> but got Box<Num> (T is a type parameter of 'Shelf' and may be any type)"},
                 {"myt752ParamImplicitOwnCall", "Method 'place' parameter 1 expects Box<T> but got Box<Num> (T is a type parameter of 'Shelf' and may be any type)"},
                 {"myt752ParamSuperCall", "Method 'chain' parameter 1 expects Box<T> but got Box<Num> (T is a type parameter of 'Crate' and may be any type)"},
                 {"myt752ParamSuperConstructor", "Constructor parameter 1 expects Box<T> but got Box<Num> (T is a type parameter of 'Crate' and may be any type)"},
                 {"myt752ParamConstructor", "Constructor parameter 1 expects T but got Num (T is a type parameter of 'box' and may be any type)"},
                 {"myt752ParamFunctionArg", "Function 'same' parameter 1 expects Box<T> but got Box<Num> (T is a type parameter of 'wrap' and may be any type)"},
                 {"myt752ParamArrayArg", "Function 'sizeOf' parameter 1 expects T[] but got Num[] (T is a type parameter of 'count' and may be any type)"},
                 {"myt752ParamLambdaResult", "Type mismatch: cannot assign Box<Num> to Box<T> (T is a type parameter of 'maker' and may be any type)"},
                 {"myt752ParamConditional", "Type mismatch: cannot assign Box<Num> to Box<T> (T is a type parameter of 'pick' and may be any type)"},
                 {"myt752ParamSupertype", "Type mismatch: cannot assign Box<Num> to Source<T> (T is a type parameter of 'source' and may be any type)"},
                 {"myt752ParamBound", "Type mismatch: cannot assign Box<Animal> to Box<T> (T is a type parameter of 'wrap' and may be any Animal)"},
                 {"myt752ParamNarrowed", "Type mismatch: cannot assign T to Num (T is a type parameter of 'toNum' and may be any type)"},
                 {"myt752ParamPromise", "Type mismatch: cannot assign Promise<T> to Promise<Num> (T is a type parameter of 'loadNum' and may be any type)"},
                 {"myt752ParamBoundNull", "Cannot pass nullable value to non-nullable parameter 1 of 'same'"}})
        {
            addTestFromFile("MYT-752 Type Parameter: " + fixture, errorPath + fixture + ".mt",
                            TestType::ERROR_EXPECTED, message);
        }
        registerCallTypeArgumentTests();
    }

    void GenericsTestSuite::registerCallTypeArgumentTests()
    {
        for (const std::string fixture : {"myt752InterfaceInference", "myt43CallBounds", "myt750SeveralBounds",
                                          "myt752MethodOverloads", "myt752LiteralArguments", "myt752AwaitTarget",
                                          "myt755BoundIsBool", "myt752ThisInGenericClass", "myt752CallAsPart",
                                          "myt752NestedInterfaceCalls", "myt752NestedWithoutBoxes",
                                          "myt752LiteralOfUnknownElement", "myt752LambdaCallsInterface",
                                          "myt752NullableArgument", "myt752ObjectOfCall", "myt752ForEachOfCall",
                                          "myt752OpenLambdaResult", "myt752OpenValueStores",
                                          "myt752OpenValueOperands", "myt752OpenValueChains",
                                          "myt752OpenValueOfOther", "myt752OpenValueHot",
                                          "myt752Diamond", "myt752DiamondWidens",
                                          "myt752DiamondNulls"})
        {
            addOutputVerificationTest("Type Arguments Of A Call: " + fixture, passPath + fixture + ".mt");
            addMtcRoundTripTest("Type Arguments Of A Call: " + fixture + " (.mtc)", passPath + fixture + ".mt");
        }
        for (const auto& [fixture, message] : std::vector<std::pair<std::string, std::string>>{
                 {"myt752InterfaceResult", "Type parameter 'T' inferred as 'Dog' from arguments but expected type suggests 'Int'"},
                 {"myt752ThisOtherArgument", "Type mismatch: cannot assign Node<T> to Node<Int> (T is a type parameter of 'Node' and may be any type)"},
                 {"myt752InterfaceOpen", "Cannot infer type parameter(s) 'T' for method 'none'. Provide explicit type arguments like 'none<Type>(...)'"},
                 {"myt43CallBoundWritten", "Type argument 'String' of function 'count' does not satisfy 'T extends Animal'"},
                 {"myt43CallBoundInferred", "Type argument 'String' of function 'keep' does not satisfy 'T extends Animal'"},
                 {"myt43CallBoundPrimitive", "Type argument 'Int' of function 'keep' does not satisfy 'T extends Animal'"},
                 {"myt43CallBoundPrimitiveAlone", "Type argument 'String' of function 'keep' does not satisfy 'T extends Animal'"},
                 {"myt43CallBoundInScope", "Type argument 'U' of function 'keep' does not satisfy 'T extends Animal'"},
                 {"myt43CallBoundSelfBound", "Type argument 'Dog' of function 'larger' does not satisfy 'T extends Comparable<T>'"},
                 {"myt43CallBoundInherited", "Type argument 'Employee' of function 'larger' does not satisfy 'T extends Comparable<T>'"},
                 {"myt43CallBoundSameName", "Type argument 'String' of method 'add' does not satisfy 'T extends Animal'"},
                 {"myt752MethodOpenSameName", "Cannot infer type parameter(s) 'T' for method 'none'. Provide explicit type arguments like 'none<Type>(...)'"},
                 {"myt43CallBoundMethod", "Type argument 'String' of method 'keep' does not satisfy 'T extends Animal'"},
                 {"myt43CallBoundMethodWritten", "Type argument 'String' of method 'count' does not satisfy 'T extends Animal'"},
                 {"myt43CallBoundInterface", "Type argument 'String' of method 'keep' does not satisfy 'T extends Animal'"},
                 {"myt43CallBoundInterfaceWritten", "Type argument 'String' of method 'count' does not satisfy 'T extends Animal'"},
                 {"myt43CallBoundStatic", "Type argument 'String' of function 'Keeper::keep' does not satisfy 'T extends Animal'"},
                 {"myt43CallBoundClassParameter", "Type argument 'String' of method 'add' does not satisfy 'D extends Animal'"},
                 {"myt43CallBoundSuper", "Type argument 'String' of method 'keep' does not satisfy 'T extends Animal'"},
                 {"myt750SeveralBoundsNoneFits", "Method 'put' parameter 1 expects string but got object"},
                 {"myt752AwaitTargetMismatch", "Type parameter 'T' inferred as 'Dog' from arguments but expected type suggests 'Int'"},
                 {"myt752NullableResult", "Cannot assign nullable value to non-nullable type 'Animal'. Add a null check, or use 'Animal?' to make it nullable."},
                 {"myt752NullableNotMeant", "Cannot pass nullable value to non-nullable parameter 1 of 'box'. 'T' is 'Dog' in this call: add a null check, or write 'box<Dog?>(...)' where null is meant."},
                 {"myt752NullResult", "Cannot assign nullable value to non-nullable type 'Dog'. Add a null check, or use 'Dog?' to make it nullable."},
                 {"myt752LambdaWrongArgument", "Function 'bark' parameter 1 expects Dog but got Int"},
                 {"myt752ForEachElement", "For-each loop variable type 'Cat' is incompatible with iterator element type 'Dog'"},
                 {"myt752OpenValueUncaught", "Cannot cast Dog to int"},
                 {"myt752DiamondArgument", "Type parameter 'T' inferred as 'Rock' from arguments but expected type suggests 'Dog'"},
                 {"myt752DiamondRefusesSecond", "Type parameter 'T' cannot be both 'Dog' and 'Rock'"},
                 {"myt752DiamondNumberForObject", "Type parameter 'T' cannot be both 'Dog' and 'int'"},
                 {"myt752DiamondInvariant", "Type parameter 'T' inferred as 'K<Dog>' from arguments but expected type suggests 'K<Animal>'"},
                 {"myt752DiamondArray", "Type parameter 'T' inferred as 'Dog' from arguments but expected type suggests 'Animal'"},
                 {"myt752DiamondAsArgument", "Function 'take' parameter 1 expects K<Dog> but got K<Animal>"},
                 {"myt752DiamondResult", "Type mismatch: cannot assign K<Rock> to K<Dog>"},
                 {"myt752DiamondElement", "Array literal type mismatch: expected 'K<Dog>' but got 'K<Rock>' at index 1"},
                 {"myt752DiamondNull", "Cannot pass nullable value to non-nullable parameter 1 of 'new K'. 'T' is 'Dog' in this call: add a null check, or write 'new K<Dog?>(...)' where null is meant."},
                 {"myt752DiamondNullInBox", "Cannot pass nullable value to non-nullable parameter 1 of 'new Box'. 'T' is 'A' in this call: add a null check, or write 'new Box<A?>(...)' where null is meant."},
                {"myt752DiamondBound", "Type argument 'Rock' of 'Pet<Rock>' does not satisfy 'T extends Animal'"},
                 {"myt752DiamondTargetBound", "Type argument 'Rock' of 'Pets<Rock>' does not satisfy 'T extends Animal'"},
                 {"myt752CastOfOther", "Type parameter 'T' inferred as 'Dog' from arguments but expected type suggests 'Int'"},
                 {"myt755BoundIsBoolNullable", "The condition of '?:' may be null. Add a null check, or compare it with 'true'."},
                 {"myt755BoundIsNoBool", "The condition of '?:' must be a bool, not T. Use '!= null' to ask whether it is null."}})
        {
            addTestFromFile("Type Arguments Of A Call: " + fixture, errorPath + fixture + ".mt",
                            TestType::ERROR_EXPECTED, message);
        }
    }
}
