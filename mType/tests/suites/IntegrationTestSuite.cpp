#include "IntegrationTestSuite.hpp"

namespace tests::testSuite
{
    using namespace testFramework;

    void IntegrationTestSuite::setupTests()
    {
        addOutputVerificationTest("Pure oop",
                                  passPath + "phase4_complete.mt");
        addOutputVerificationTest("Conversion basic",
                                  passPath + "test_type_conversion_basic.mt");
        addOutputVerificationTest("Generics simple",
                                  passPath + "test_simple_generics.mt");
        addOutputVerificationTest("Arrays simple",
                                  passPath + "test_array_types.mt");
        addOutputVerificationTest("Error Handling comprehensive",
                                  passPath + "test_error_handling.mt");
        addOutputVerificationTest("OOP test 1",
                                  passPath + "test22_asyncFunctionalStreams.mt");
        addOutputVerificationTest("OOP test 2",
                                  passPath + "test23_advancedTypesReflectionFFN.mt");
        addOutputVerificationTest("OOP test 3",
                                  passPath + "test24_oopExceptionsAndLoops.mt");
        addOutputVerificationTest("OOP test 4",
                          passPath + "test21_dataAndControlFlowEdgeCases.mt");
        // Complex Feature Integration tests
        addOutputVerificationTest("Classes with Final Variables and Loops",
                                  passPath + "classesWithFinalVariablesAndLoops.mt");
        addOutputVerificationTest("Nested Namespaces with Static Methods",
                                  passPath + "nestedNamespacesWithStaticMethods.mt");
        addOutputVerificationTest("Control Flow with Class Members and Namespaces",
                                  passPath + "controlFlowWithClassMembersAndNamespaces.mt");
        addOutputVerificationTest("Imports with Namespaces and Classes",
                                  passPath + "importsWithNamespacesAndClasses.mt");
        addOutputVerificationTest("Complex Inheritance with Namespaces",
                                  passPath + "complexInheritanceWithNamespaces.mt");
        addOutputVerificationTest("Final Variables Across Namespaces and Classes",
                                  passPath + "finalVariablesAcrossNamespacesAndClasses.mt");
        addOutputVerificationTest("Loops with Class Creation and Namespaces",
                                  passPath + "loopsWithClassCreationAndNamespaces.mt");
        addOutputVerificationTest("Recursive Namespace Class Interactions",
                                  passPath + "recursiveNamespaceClassInteractions.mt");
        addOutputVerificationTest("Concurrent Namespace and Class Modifications",
                                  passPath + "concurrentNamespaceAndClassModifications.mt");
        addOutputVerificationTest("Return Types with Namespaces",
                                  passPath + "returnWithNamespace.mt");

        // Edge Cases and Potential Bugs tests
        addOutputVerificationTest("Circular Namespace References",
                                  passPath + "circularNamespaceReferences.mt");
        addOutputVerificationTest("Namespace Class Name Collisions",
                                  passPath + "namespaceClassNameCollisions.mt");
        addOutputVerificationTest("Deep Nesting Limits",
                                  passPath + "deepNestingLimits.mt");
        addOutputVerificationTest("Memory Leaks with Complex Objects",
                                  passPath + "memoryLeaksWithComplexObjects.mt");
        addOutputVerificationTest("Large Data Structures",
                                  passPath + "largeDataStructures.mt");

        // Object Destruction Order and Cleanup Tests
        addOutputVerificationTest("Object Destruction Order Basic",
                                  passPath + "objectDestructionOrderBasic.mt");
        addOutputVerificationTest("Complex Object Cleanup Scenarios",
                                  passPath + "complexObjectCleanupScenarios.mt");
        addOutputVerificationTest("Object Lifecycle Edge Cases",
                                  passPath + "objectLifecycleEdgeCases.mt");
        addOutputVerificationTest("Memory Leak Prevention",
                                  passPath + "memoryLeakPrevention.mt");
        addOutputVerificationTest("Resource Cleanup Patterns",
                                  passPath + "resourceCleanupPatterns.mt");
        addOutputVerificationTest("Type System Edge Cases",
                                  passPath + "typeSystemEdgeCases.mt");

        // Performance and Stress tests
        addOutputVerificationTest("Performance with Large Namespaces",
                                  passPath + "performanceWithLargeNamespaces.mt");
        addOutputVerificationTest("Stress Test with Many Classes",
                                  passPath + "stressTestWithManyClasses.mt");
        addOutputVerificationTest("Complex Control Flow Performance",
                                  passPath + "complexControlFlowPerformance.mt");
        addOutputVerificationTest("Memory Usage with Deep Nesting",
                                  passPath + "memoryUsageWithDeepNesting.mt");

        // Error Handling and Recovery tests
        addOutputVerificationTest("Error Recovery with Partial Failures",
                                  passPath + "errorRecoveryWithPartialFailures.mt");
        addOutputVerificationTest("Invalid Combinations Handling",
                                  passPath + "invalidCombinationsHandling.mt");
        addOutputVerificationTest("Corrupted State Recovery",
                                  passPath + "corruptedStateRecovery.mt");

        // Exception Handling tests
        addOutputVerificationTest("Exception Inheritance Hierarchy",
                                  passPath + "exceptionInheritanceHierarchy.mt");
        addOutputVerificationTest("Exception in Finally Block",
                                  passPath + "exceptionInFinally.mt");
        addOutputVerificationTest("Exception Memory Lifecycle",
                                  passPath + "exceptionMemoryLifecycle.mt");

        addOutputVerificationTest("complex generic substitution",
                                  passPath + "test_type_substitution_edge_cases.mt");

        addOutputVerificationTest("Class Generic Serialization",
                                  passPath + "classGenericSerialization.mt");
        addOutputVerificationTest("Collections As Data Members",
                                  passPath + "collectionsAsDataMembers.mt");
        addOutputVerificationTest("HashMap Remove Back-shift",
                                  passPath + "hashmapRemoveBackshift.mt");
        addOutputVerificationTest("Generic Class Compilation",
                                  passPath + "genericClassCompilation.mt");
        addOutputVerificationTest("Generic Import Serialization",
                                  passPath + "genericImportSerialization.mt");
        addOutputVerificationTest("Multi Type Generic Serialization",
                                  passPath + "multiTypeGenericSerialization.mt");
        addOutputVerificationTest("Static Generic Methods Serialization",
                                  passPath + "staticGenericMethodsSerialization.mt");
        addOutputVerificationTest("Switch Nested In Loops",
                                  passPath + "switchNestedInLoops.mt");
        addOutputVerificationTest("Test Import Main",
                                  passPath + "test_import_main.mt");

        // ====================================
        // NEW COMPREHENSIVE INTEGRATION TESTS
        // ====================================

        // Phase 1: Complex Feature Mix Tests
        addOutputVerificationTest("Test 01: Polymorphic Collections with Generics",
                                  passPath + "test01_polymorphicCollectionsWithGenerics.mt");
        addOutputVerificationTest("Test 02: Async Exception Handling with Inheritance",
                                  passPath + "test02_asyncExceptionHandlingWithInheritance.mt");
        addOutputVerificationTest("Test 03: Abstract Classes with Generic Constraints",
                                  passPath + "test03_abstractClassesWithGenericConstraints.mt");
        addOutputVerificationTest("Test 04: Lambda Closures with Auto-Boxing",
                                  passPath + "test04_lambdaClosuresWithAutoBoxing.mt");
        addOutputVerificationTest("Test 05: Imported Interfaces with Async Lambdas",
                                  passPath + "test05_importedInterfacesWithAsyncLambdas.mt");
        addOutputVerificationTest("Test 06: Complex Control Flow with Exceptions",
                                  passPath + "test06_complexControlFlowWithExceptions.mt");
        addOutputVerificationTest("Test 07: Polymorphic Calls with Final Classes",
                                  passPath + "test07_polymorphicCallsWithFinalClasses.mt");
        addOutputVerificationTest("Test 08: Multi-Dimensional Arrays with Generics",
                                  passPath + "test08_multiDimensionalArraysWithGenerics.mt");

        // Phase 2: Edge Case Tests
        addOutputVerificationTest("Test 09: Nested Generic Constraints Edge Cases",
                                  passPath + "test09_nestedGenericConstraintsEdgeCases.mt");
        addOutputVerificationTest("Test 10: Exception Hierarchy with Finally",
                                  passPath + "test10_exceptionHierarchyWithFinally.mt");
        addOutputVerificationTest("Test 11: Scoping Edge Cases with Lambdas",
                                  passPath + "test11_scopingEdgeCasesWithLambdas.mt");
        addOutputVerificationTest("Test 12: Auto-Boxing with Operator Overloading",
                                  passPath + "test12_autoBoxingWithOperatorOverloading.mt");
        addOutputVerificationTest("Test 13: Async/Await with Nested Try-Catch",
                                  passPath + "test13_asyncAwaitWithNestedTryCatch.mt");
        addOutputVerificationTest("Test 14: Interface Multiple Implementation Edge Cases",
                                  passPath + "test14_interfaceMultipleImplementationEdgeCases.mt");

        // Phase 3: Real-World Scenario Tests
        addOutputVerificationTest("Test 15: Repository Pattern with Generics",
                                  passPath + "test15_repositoryPatternWithGenerics.mt");
        addOutputVerificationTest("Test 16: Observer Pattern with Lambdas",
                                  passPath + "test16_observerPatternWithLambdas.mt");
        addOutputVerificationTest("Test 17: Builder Pattern with Method Chaining",
                                  passPath + "test17_builderPatternWithMethodChaining.mt");
        addOutputVerificationTest("Test 18: Strategy Pattern with Async Operations",
                                  passPath + "test18_strategyPatternWithAsyncOperations.mt");
        addOutputVerificationTest("Test 19: Factory Pattern with Imports",
                                  passPath + "test19_factoryPatternWithImports.mt");
        addOutputVerificationTest("Test 20: Decorator Pattern with Inheritance",
                                  passPath + "test20_decoratorPatternWithInheritance.mt");


        addOutputVerificationTest("Circular Namespace References",
                                  passPath + "circularNamespaceReferences.mt");
        addOutputVerificationTest("Classes With Final Variables And Loops",
                                  passPath + "classesWithFinalVariablesAndLoops.mt");
        addOutputVerificationTest("Class Generic Serialization",
                                  passPath + "classGenericSerialization.mt");
        addOutputVerificationTest("Collections As Data Members",
                                  passPath + "collectionsAsDataMembers.mt");
        addOutputVerificationTest("HashMap Remove Back-shift",
                                  passPath + "hashmapRemoveBackshift.mt");
        addOutputVerificationTest("Complex Control Flow Performance",
                                  passPath + "complexControlFlowPerformance.mt");
        addOutputVerificationTest("Complex Inheritance With Namespaces",
                                  passPath + "complexInheritanceWithNamespaces.mt");
        addOutputVerificationTest("Complex Object Cleanup Scenarios",
                                  passPath + "complexObjectCleanupScenarios.mt");
        addOutputVerificationTest("Concurrent Namespace And Class Modifications",
                                  passPath + "concurrentNamespaceAndClassModifications.mt");
        addOutputVerificationTest("Corrupted State Recovery",
                                  passPath + "corruptedStateRecovery.mt");
        addOutputVerificationTest("Deep Nesting Limits",
                                  passPath + "deepNestingLimits.mt");
        addOutputVerificationTest("Error Recovery With Partial Failures",
                                  passPath + "errorRecoveryWithPartialFailures.mt");
        addOutputVerificationTest("Exception In Finally",
                                  passPath + "exceptionInFinally.mt");
        addOutputVerificationTest("Exception Inheritance Hierarchy",
                                  passPath + "exceptionInheritanceHierarchy.mt");
        addOutputVerificationTest("Exception Memory Lifecycle",
                                  passPath + "exceptionMemoryLifecycle.mt");
        addOutputVerificationTest("Generic Import Serialization",
                                  passPath + "genericImportSerialization.mt");
        addOutputVerificationTest("Imports With Namespaces And Classes",
                                  passPath + "importsWithNamespacesAndClasses.mt");
        addOutputVerificationTest("Invalid Combinations Handling",
                                  passPath + "invalidCombinationsHandling.mt");
        addOutputVerificationTest("Large Data Structures",
                                  passPath + "largeDataStructures.mt");
        addOutputVerificationTest("Loops With Class Creation And Namespaces",
                                  passPath + "loopsWithClassCreationAndNamespaces.mt");
        addOutputVerificationTest("Memory Leak Prevention",
                                  passPath + "memoryLeakPrevention.mt");
        addOutputVerificationTest("Memory Leaks With Complex Objects",
                                  passPath + "memoryLeaksWithComplexObjects.mt");
        addOutputVerificationTest("Memory Usage With Deep Nesting",
                                  passPath + "memoryUsageWithDeepNesting.mt");
        addOutputVerificationTest("Multi Type Generic Serialization",
                                  passPath + "multiTypeGenericSerialization.mt");
        addOutputVerificationTest("Namespace Class Name Collisions",
                                  passPath + "namespaceClassNameCollisions.mt");
        addOutputVerificationTest("Nested Namespaces With Static Methods",
                                  passPath + "nestedNamespacesWithStaticMethods.mt");
        addOutputVerificationTest("Object Destruction Order Basic",
                                  passPath + "objectDestructionOrderBasic.mt");
        addOutputVerificationTest("Object Lifecycle Edge Cases",
                                  passPath + "objectLifecycleEdgeCases.mt");
        addOutputVerificationTest("Performance With Large Namespaces",
                                  passPath + "performanceWithLargeNamespaces.mt");
        addOutputVerificationTest("Recursive Namespace Class Interactions",
                                  passPath + "recursiveNamespaceClassInteractions.mt");
        addOutputVerificationTest("Resource Cleanup Patterns",
                                  passPath + "resourceCleanupPatterns.mt");
        addOutputVerificationTest("Return With Namespace",
                                  passPath + "returnWithNamespace.mt");
        addOutputVerificationTest("Static Generic Methods Serialization",
                                  passPath + "staticGenericMethodsSerialization.mt");
        addOutputVerificationTest("Stress Test With Many Classes",
                                  passPath + "stressTestWithManyClasses.mt");
        addOutputVerificationTest("Switch Nested In Loops",
                                  passPath + "switchNestedInLoops.mt");
        addOutputVerificationTest("Test Array Types",
                                  passPath + "test_array_types.mt");
        addOutputVerificationTest("Test Error Handling",
                                  passPath + "test_error_handling.mt");
        addOutputVerificationTest("Test Simple Generics",
                                  passPath + "test_simple_generics.mt");
        addOutputVerificationTest("Test Type Conversion Basic",
                                  passPath + "test_type_conversion_basic.mt");
        addOutputVerificationTest("Type System Edge Cases",
                                  passPath + "typeSystemEdgeCases.mt");

        // MYT-202: compile-time superinstruction fusion correctness.
        addOutputVerificationTest("Superinstruction Fusion",
                                  passPath + "superinstructionFusion.mt");

        // INT-specialized bitwise opcodes + trySpecializeBitwise promotion.
        addOutputVerificationTest("Bitwise Specialization",
                                  passPath + "bitwiseSpecialization.mt");

        // Per-scope NEW_STACK release (STACK_SCOPE_ENTER / STACK_SCOPE_LEAVE).
        // Validates that stack-promoted pool slots are returned at block-exit
        // so top-level hot loops don't saturate CallFrame::kStackObjectsCap.
        addOutputVerificationTest("Stack Scope: Loop Body",
                                  passPath + "stackScope_loopBody_pass.mt");
        addOutputVerificationTest("Stack Scope: Nested Blocks",
                                  passPath + "stackScope_nested_pass.mt");
        addOutputVerificationTest("Stack Scope: Break/Continue",
                                  passPath + "stackScope_breakContinue_pass.mt");
        addOutputVerificationTest("Stack Scope: Throw In Loop",
                                  passPath + "stackScope_throwInLoop_pass.mt");
        // MYT-352 follow-up: compile-time cap guard prevents desync past
        // CallFrame::kStackObjectScopeStackCap (8). Without the guard, d8
        // would alias one of the post-inner-block fresh allocations.
        addOutputVerificationTest("Stack Scope: Over-Cap Nesting",
                                  passPath + "stackScope_overCap_pass.mt");
        addOutputVerificationTest("MYT-327 Binary Call Argument Type Inference",
                                  passPath + "myt327BinaryCallArgTypeInference.mt");

        // Lazy re-boxing optimization tests
        addOutputVerificationTest("Lazy Reboxing Chained Arithmetic",
                                  passPath + "lazyReboxingChainedArithmetic.mt");
        addOutputVerificationTest("Lazy Reboxing Escape Points",
                                  passPath + "lazyReboxingEscapePoints.mt");
        addOutputVerificationTest("Lazy Reboxing Mixed Operands",
                                  passPath + "lazyReboxingMixedOperands.mt");

        // MYT-292: emitLoadLocal must mirror the unboxed primitive payload
        // to stackBase for boxed-slot locals so JUMP_IF_FALSE sees the
        // right value after a call return is round-tripped through a local.
        addOutputVerificationTest("JIT bool after call",
                                  passPath + "myt292JitBoolAfterCall.mt");

        // MYT-163 Phase F-a: speculative JIT inlining tests.
        addOutputVerificationTest("Inline Basic MONO",
                                  passPath + "inlining/inline_basic.mt");
        addOutputVerificationTest("Inline Arithmetic Hot Loop",
                                  passPath + "inlining/inline_arithmetic.mt");
        addOutputVerificationTest("Inline Monomorphic Acceptance",
                                  passPath + "inlining/inline_monomorphic.mt");
        addOutputVerificationTest("Inline Self-Recursive Guard",
                                  passPath + "inlining/inline_recursive_guard.mt");
        // MYT-167 Phase F-e: value-object receivers inline for read-only methods;
        // write-containing callees originally fell through (now materialise — see
        // MYT-346 below). MYT-631: the three write fixtures print two lines, the
        // call on a variable (written back) and the call through an interface
        // (the materialised copy these were written for).
        addOutputVerificationTest("Inline Value Object Read-Only",
                                  passPath + "inlining/inline_value_object_readonly.mt");
        addOutputVerificationTest("Inline Value Object Write Skip",
                                  passPath + "inlining/inline_value_object_write_skip.mt");
        // MYT-346: value-class write methods now inline via a materialised
        // temp ObjectInstance in local-0. _osr exercises the MONO path past
        // the OSR threshold; _poly exercises the per-arm materialise in the
        // POLYMORPHIC inliner.
        addOutputVerificationTest("Inline Value Object Write OSR",
                                  passPath + "inlining/inline_value_object_write_osr.mt");
        addOutputVerificationTest("Inline Value Object Write Poly",
                                  passPath + "inlining/inline_value_object_write_poly.mt");

        // MYT-628: a peephole pair whose second instruction a jump lands on
        // was removed when an earlier rewrite in the same pass had shortened
        // the program (the pass's jump-target analysis was stale).
        addOutputVerificationTest("MYT-628 Peephole Keeps A Jump Target After A Shrinking Rewrite",
                                  passPath + "myt628PeepholeJumpTargetAfterShrink.mt");

        // MYT-164 Phase F-b: internal jumps + nested inlining.
        addOutputVerificationTest("Inline With If/Else Branches",
                                  passPath + "inlining/inline_with_if.mt");
        addOutputVerificationTest("Inline With While Loop",
                                  passPath + "inlining/inline_with_loop.mt");
        addOutputVerificationTest("Inline Nested Depth-2",
                                  passPath + "inlining/inline_nested.mt");

        // MYT-251: 500k-iteration depth-2 chain — exercises speculative
        // method inlining inside an OSR-compiled hot loop body. Regression
        // guard for the silent-exit failure mode of MYT-248/249/250.
        addOutputVerificationTest("Inline OSR Hot-Loop Stress",
                                  passPath + "inlining/inline_osr_stress.mt");
        addOutputVerificationTest("Inline OSR Bool Value Chain",
                                  passPath + "inlining/inline_osr_bool_value_chain.mt");
        addOutputVerificationTest("OSR Return Value Loop Bailout",
                                  passPath + "osr_return_value_loop_bailout.mt");
        addOutputVerificationTest("MYT-324 JIT Combat Tick Registry Loop",
                                  passPath + "myt324JitCombatTickRegistryLoop.mt");

        // MYT-259: OSR-emitted RETURN_VALUE on a freshly-allocated boxed
        // object returned from inside a hot inner loop. Guards both the
        // boxed branch of emitOsrPushReturnValueToInterpStack and EA's
        // decision to keep escaping objects on the heap.
        addOutputVerificationTest("OSR Return Boxed Object",
                                  passPath + "inlining/osr_return_boxed_object.mt");

        // MYT-165 Phase F-c: polymorphic inlining with chained shape guards.
        addOutputVerificationTest("Inline Polymorphic Chained Guards",
                                  passPath + "inlining/inline_poly.mt");
        addOutputVerificationTest("Inline MEGA Fallback",
                                  passPath + "inlining/inline_mega_fallback.mt");

        // MYT-168: regression guard for MONO->POLY IC transition in JIT'd code.
        addOutputVerificationTest("Inline MONO to POLY Transition",
                                  passPath + "inlining/inline_mono_to_poly.mt");

        // MYT-210: plain-CALL / CALL_FAST inlining.
        addOutputVerificationTest("Inline Function Basic",
                                  passPath + "inlining/inline_function_basic.mt");
        addOutputVerificationTest("Inline Function Chain Depth-2",
                                  passPath + "inlining/inline_function_chain.mt");
        addOutputVerificationTest("Inline Function Recursion Bailout",
                                  passPath + "inlining/inline_function_recursion_bailout.mt");
        addOutputVerificationTest("Inline Function Arg Types",
                                  passPath + "inlining/inline_function_arg_types.mt");
        addOutputVerificationTest("Inline Function Object Args",
                                  passPath + "inlining/inline_function_object_args.mt");

        // MYT-316: plain-CALL / CALL_FAST inlining wired into emitCallOp /
        // emitCallFastOp (MYT-210 landed the eligibility check + counter
        // scaffolding; MYT-316 plumbs the actual emit path and adds the
        // reverse-edge invalidation index on JitCodeCache).
        addOutputVerificationTest("Inline Function Boxed Return",
                                  passPath + "inlining/inline_function_boxed_return.mt");
        addOutputVerificationTest("Inline Function Hot Loop",
                                  passPath + "inlining/inline_function_hot_loop.mt");
        addOutputVerificationTest("Inline Function Deny List (try/catch)",
                                  passPath + "inlining/inline_function_deny_list.mt");

        // MYT-173: CALL_METHOD_CACHED promotion + sticky deopt.
        addOutputVerificationTest("CALL_METHOD_CACHED Monomorphic Promote",
                                  passPath + "ic/call_method_cached_mono.mt");
        addOutputVerificationTest("CALL_METHOD_CACHED Deopt Sticky",
                                  passPath + "ic/call_method_cached_deopt.mt");

        // MYT-203: CALL_METHOD_POLY_CACHED promotion across MONO->POLY +
        // POLY->MEGA deopt with independent sticky polyCachedDeoptCount.
        addOutputVerificationTest("CALL_METHOD_POLY_CACHED Polymorphic Promote",
                                  passPath + "ic/call_method_poly_cached_promote.mt");
        addOutputVerificationTest("CALL_METHOD_POLY_CACHED MEGA Deopt",
                                  passPath + "ic/call_method_poly_cached_mega_deopt.mt");

        // MYT-194: GET_FIELD_CACHED / SET_FIELD_CACHED promotion + sticky deopt.
        addOutputVerificationTest("GET_FIELD_CACHED Monomorphic Promote",
                                  passPath + "ic/get_field_cached_mono.mt");
        addOutputVerificationTest("SET_FIELD_CACHED Monomorphic Promote",
                                  passPath + "ic/set_field_cached_mono.mt");
        addOutputVerificationTest("GET_FIELD_CACHED Deopt Sticky",
                                  passPath + "ic/get_field_cached_deopt.mt");
        addOutputVerificationTest("SET_FIELD_CACHED Deopt Sticky",
                                  passPath + "ic/set_field_cached_deopt.mt");

        // MYT-211 regression: arithmetic operator with an inline function-call
        // return value as the right operand exercises the JIT path that
        // previously corrupted stackBase across the inlined CALL emit.
        addOutputVerificationTest("Arithmetic After Call Return",
                                  passPath + "ic/arith_after_call_return.mt");

        // MYT-204: LOAD_VAR_CACHED / STORE_VAR_CACHED promote on stable
        // global-resolution + correctness under post-init mutation.
        addOutputVerificationTest("LOAD_VAR_CACHED Monomorphic Promote",
                                  passPath + "ic/load_var_cached_promote.mt");
        addOutputVerificationTest("STORE_VAR_CACHED Mutation Reflects",
                                  passPath + "ic/store_var_cached_mutate.mt");

        // MYT-199: type-quickened LOAD_LOCAL / STORE_LOCAL. Four mono tests
        // drive each specialized variant through its fast path; sticky-deopt
        // is exercised indirectly by any pre-existing test whose locals hold
        // heterogeneous tags (e.g. nullable slots), which re-enter the
        // generic path after one miss.
        addOutputVerificationTest("LOAD_LOCAL_INT Monomorphic Promote",
                                  passPath + "ic/load_local_int_mono.mt");
        addOutputVerificationTest("LOAD_LOCAL_FLOAT Monomorphic Promote",
                                  passPath + "ic/load_local_float_mono.mt");
        addOutputVerificationTest("LOAD_LOCAL_BOOL Monomorphic Promote",
                                  passPath + "ic/load_local_bool_mono.mt");
        addOutputVerificationTest("LOAD_LOCAL_BOXED_INST Monomorphic Promote",
                                  passPath + "ic/load_local_boxed_mono.mt");

        // MYT-198: superinstruction fusion of adjacent CACHED / ADD_INT pairs.
        addOutputVerificationTest("LOAD_LOCAL_CALL_CACHED Fusion",
                                  passPath + "ic/load_local_call_cached_fuse.mt");
        addOutputVerificationTest("LOAD_LOCAL_GET_FIELD_CACHED Fusion",
                                  passPath + "ic/load_local_get_field_cached_fuse.mt");
        addOutputVerificationTest("ADD_INT_CONST Fusion",
                                  passPath + "ic/add_int_const_fuse.mt");
        addOutputVerificationTest("Fused Pair Deopt Unfuse",
                                  passPath + "ic/fused_deopt.mt");
        addOutputVerificationTest("Fusion Skipped In Lambda Frame",
                                  passPath + "ic/fused_lambda_safe.mt");
        addOutputVerificationTest("Fusion Skipped At Jump Target",
                                  passPath + "ic/fused_jump_target.mt");

        // d9c5d3c6: hashCode()/equals() primitive protocol fast path —
        // wrapper.hashCode()/equals() bypasses the user method body and
        // computes via field-0 + std::hash / ==. Drift detector compares
        // warm-IC fast-path results against the ground-truth global
        // hashCode(primitive) / direct primitive ==.
        addOutputVerificationTest("Protocol Fast Path Drift",
                                  passPath + "protocolFastPathDrift.mt");

        // ====================================
        // CROSS-FEATURE COMBO TESTS
        // ====================================

        addOutputVerificationTest("Combo 01: Value Class + Generics + Stream",
                                  passPath + "combo01_valueClassGenericStream.mt");
        addOutputVerificationTest("Combo 02: Pattern Match + Lambda + Async",
                                  passPath + "combo02_patternMatchLambdaAsync.mt");
        addOutputVerificationTest("Combo 03: Import Alias + Generics + Interface",
                                  passPath + "combo03_importAliasGenericsInterface.mt");
        addOutputVerificationTest("Combo 04: Annotation + Async + Reflection",
                                  passPath + "combo04_annotationAsyncReflection.mt");
        addOutputVerificationTest("Combo 05: Switch + Pattern Match + Cast in Loops",
                                  passPath + "combo05_switchPatternCastLoop.mt");
        addOutputVerificationTest("Combo 06: Interpolation + Lambda + Collections",
                                  passPath + "combo06_interpolationLambdaCollections.mt");
        addOutputVerificationTest("Combo 07: Value Class + Interface + Cast + Match",
                                  passPath + "combo07_valueClassInterfaceCastMatch.mt");
        addOutputVerificationTest("Combo 08: ForEach + Generics + TryCatch + Lambda",
                                  passPath + "combo08_forEachGenericTryCatchLambda.mt");
        addOutputVerificationTest("Combo 09: Recursive + Async + Generics + Error",
                                  passPath + "combo09_recursiveAsyncGenericError.mt");
        addOutputVerificationTest("Combo 10: Final + Lambda Capture + Async",
                                  passPath + "combo10_finalLambdaCaptureAsync.mt");
        addOutputVerificationTest("Combo 11: Static + Overload + Generics + Inherit",
                                  passPath + "combo11_staticOverloadGenericInherit.mt");
        addOutputVerificationTest("Combo 12: Box Classes + Stream + Lambda Pipeline",
                                  passPath + "combo12_boxStreamLambdaPipeline.mt");
        addOutputVerificationTest("Combo 13: Abstract + Async + Generic Constraint + Error",
                                  passPath + "combo13_abstractAsyncGenericError.mt");
        addOutputVerificationTest("Combo 14: Reflection + Value Class + Annotation",
                                  passPath + "combo14_reflectionValueClassAnnotation.mt");
        addOutputVerificationTest("Combo 15: Grand Feature Showcase",
                                  passPath + "combo15_allFeatureShowcase.mt");

        // ====================================
        // PHASE 4: ADDITIONAL CROSS-FEATURE COMBO TESTS
        // ====================================
        addOutputVerificationTest("Combo 16: Reflection + Lambda Introspection",
                                  passPath + "combo16_reflectionLambdaIntrospection.mt");
        addOutputVerificationTest("Combo 17: Async + String Interpolation",
                                  passPath + "combo17_asyncStringInterpolation.mt");
        addOutputVerificationTest("Combo 18: Generics + Switch + Pattern Match",
                                  passPath + "combo18_genericsSwitchPattern.mt");
        addOutputVerificationTest("Combo 19: Annotations + Abstract Methods",
                                  passPath + "combo19_annotationsAbstractMethods.mt");
        addOutputVerificationTest("Combo 20: HashSet + Lambda + Stream",
                                  passPath + "combo20_hashSetLambdaStream.mt");
        addOutputVerificationTest("Combo 21: Pattern Match + Annotation",
                                  passPath + "combo21_patternMatchAnnotation.mt");
        addOutputVerificationTest("Combo 22: Static + Generic + Lambda Overload",
                                  passPath + "combo22_staticGenericLambdaOverload.mt");
        addOutputVerificationTest("Combo 23: Value Class + Reflection",
                                  passPath + "combo23_valueClassReflection.mt");
        addOutputVerificationTest("Combo 24: Inheritance + Async Super Call",
                                  passPath + "combo24_inheritanceAsyncSuperCall.mt");
        addOutputVerificationTest("Combo 25: Collections + Try/Finally + Lambda",
                                  passPath + "combo25_collectionsTryFinallyLambda.mt");
        addOutputVerificationTest("Combo 26: Import Alias + Generics + Lambda",
                                  passPath + "combo26_importAliasGenericsLambda.mt");
         addOutputVerificationTest("Combo 27: Recursive + Generic + Lambda",
                                  passPath + "combo27_recursiveGenericLambda.mt");
        addOutputVerificationTest("Combo 28: Stream + Switch + Pattern Match",
                                  passPath + "combo28_streamSwitchPatternMatch.mt");
        addOutputVerificationTest("Combo 29: Array + Casting + Generics",
                                  passPath + "combo29_arrayCastingGenerics.mt");
        addOutputVerificationTest("Combo 30: ForEach + Generic + Try/Catch",
                                  passPath + "combo30_forEachGenericTryCatch.mt");
        addOutputVerificationTest("Combo 31: Final + Overload Resolution",
                                  passPath + "combo31_finalOverloadResolution.mt");
        addOutputVerificationTest("Combo 32: Boxed + Switch Unbox",
                                  passPath + "combo32_boxedSwitchUnbox.mt");
        addOutputVerificationTest("Combo 33: Nested Generics + Lambda Pipeline",
                                  passPath + "combo33_nestedGenericLambdaPipeline.mt");
        addOutputVerificationTest("Combo 34: Reflection + Overload Enumeration",
                                  passPath + "combo34_reflectionOverloadEnumeration.mt");
        addOutputVerificationTest("Combo 35: Lambda In Static Initializer",
                                  passPath + "combo35_lambdaInStaticInitializer.mt");

        // ====================================
        // MYT-259: BENCHMARK JIT-CORRECTNESS REGRESSION TESTS
        // ====================================
        // Each benchmark has a sibling .expected captured from a `--no-jit`
        // reference run. Running with JIT on must produce the same output.
        // Drives BOTH the JIT-on default `--tests` pass and the `--tests
        // --no-jit` regression pass (added for the OSR HashMap bug, MYT-259).
        addOutputVerificationTest("Benchmark: abstract_dispatch_hot",
                                  benchmarkPath + "abstract_dispatch_hot.mt");
        addOutputVerificationTest("Benchmark: arithmetic_tight_loop",
                                  benchmarkPath + "arithmetic_tight_loop.mt");
        addOutputVerificationTest("Benchmark: array_multi_alloc",
                                  benchmarkPath + "array_multi_alloc.mt");
        addOutputVerificationTest("Benchmark: array_multi_get",
                                  benchmarkPath + "array_multi_get.mt");
        addOutputVerificationTest("Benchmark: async_await_chain",
                                  benchmarkPath + "async_await_chain.mt");
        addOutputVerificationTest("Benchmark: async_await_fanout",
                                  benchmarkPath + "async_await_fanout.mt");
        addOutputVerificationTest("Benchmark: async_await_pending_chain",
                                  benchmarkPath + "async_await_pending_chain.mt");
        addOutputVerificationTest("Benchmark: async_await_settled_callee_hot",
                                  benchmarkPath + "async_await_settled_callee_hot.mt");
        addOutputVerificationTest("Benchmark: async_await_tight_loop",
                                  benchmarkPath + "async_await_tight_loop.mt");
        addOutputVerificationTest("Benchmark: bitwise_tight_loop",
                                  benchmarkPath + "bitwise_tight_loop.mt");
        addOutputVerificationTest("Benchmark: box_unbox_hot",
                                  benchmarkPath + "box_unbox_hot.mt");
        addOutputVerificationTest("Benchmark: boxed_bool_dispatch_hot",
                                  benchmarkPath + "boxed_bool_dispatch_hot.mt");
        addOutputVerificationTest("Benchmark: boxed_primitive_dispatch_hot",
                                  benchmarkPath + "boxed_primitive_dispatch_hot.mt");
        addOutputVerificationTest("Benchmark: boxed_string_dispatch_hot",
                                  benchmarkPath + "boxed_string_dispatch_hot.mt");
        addOutputVerificationTest("Benchmark: cast_hot",
                                  benchmarkPath + "cast_hot.mt");
        addOutputVerificationTest("Benchmark: collections_hash_hot",
                                  benchmarkPath + "collections_hash_hot.mt");
        addOutputVerificationTest("Benchmark: collections_hash_user_class_hot",
                                  benchmarkPath + "collections_hash_user_class_hot.mt");
        addOutputVerificationTest("Benchmark: collections_hashset_hot",
                                  benchmarkPath + "collections_hashset_hot.mt");
        addOutputVerificationTest("Benchmark: field_read_hot",
                                  benchmarkPath + "field_read_hot.mt");
        addOutputVerificationTest("Benchmark: field_write_hot",
                                  benchmarkPath + "field_write_hot.mt");
        addOutputVerificationTest("Benchmark: polymorphic_field_hot",
                                  benchmarkPath + "polymorphic_field_hot.mt");
        addOutputVerificationTest("Benchmark: for_each_loop",
                                  benchmarkPath + "for_each_loop.mt");
        addOutputVerificationTest("Benchmark: function_call_hot",
                                  benchmarkPath + "function_call_hot.mt");
        // MYT-322: free-function direct JIT-to-JIT dispatch coverage.
        // mediumCompute is a ~48-instruction callee — above the size gate
        // — so once function-entry tiering JIT-compiles it the lazy
        // refresh in jit_call_function_ic picks up the pointer and routes
        // through jit_call_function_direct. The four existing function/
        // static-call benchmarks all have callees ≤ 4 instructions and
        // exercise only the mini-interpret fallback; this is the
        // dedicated correctness check for the direct-dispatch path.
        addOutputVerificationTest("Benchmark: function_call_medium_hot",
                                  benchmarkPath + "function_call_medium_hot.mt");
        addOutputVerificationTest("Benchmark: generic_dispatch_hot",
                                  benchmarkPath + "generic_dispatch_hot.mt");
        addOutputVerificationTest("Benchmark: generic_instance_dispatch_hot",
                                  benchmarkPath + "generic_instance_dispatch_hot.mt");
        addOutputVerificationTest("Benchmark: inline_branching",
                                  benchmarkPath + "inline_branching.mt");
        addOutputVerificationTest("Benchmark: inline_monomorphic",
                                  benchmarkPath + "inline_monomorphic.mt");
        addOutputVerificationTest("Benchmark: inline_polymorphic",
                                  benchmarkPath + "inline_polymorphic.mt");
        // MYT-173 follow-up: mixed-inlineability POLY-4 site (3 small + 1
        // oversized callee). JIT-on output must match the --no-jit reference
        // — the per-shape helper routing for Big must produce the same
        // accumulator sum as full-helper dispatch.
        addOutputVerificationTest("Benchmark: inline_polymorphic_mixed",
                                  benchmarkPath + "inline_polymorphic_mixed.mt");
        addOutputVerificationTest("Benchmark: inline_value_object_hot",
                                  benchmarkPath + "inline_value_object_hot.mt");
        addOutputVerificationTest("Benchmark: lambda_call_hot",
                                  benchmarkPath + "lambda_call_hot.mt");
        addOutputVerificationTest("Benchmark: lambda_closure_hot",
                                  benchmarkPath + "lambda_closure_hot.mt");
        // lexer_stress skipped: --no-jit reference run exits non-zero;
        // needs separate investigation before it can be a regression test.
        // list_sort_sorted_probe skipped too (MYT-568): it overflows the VM
        // call stack by design; see the MYT-568 block below.
        addOutputVerificationTest("Benchmark: linked_list_nested_hot",
                                  benchmarkPath + "linked_list_nested_hot.mt");
        // MYT-173 follow-up: 6 subclasses overflow IC_MAX_POLYMORPHIC_ENTRIES.
        // MEGA-path correctness check — every dispatch goes through
        // jit_call_method_ic; output must match the --no-jit reference.
        addOutputVerificationTest("Benchmark: megamorphic_dispatch",
                                  benchmarkPath + "megamorphic_dispatch.mt");
        addOutputVerificationTest("Benchmark: method_chain_hot",
                                  benchmarkPath + "method_chain_hot.mt");
        addOutputVerificationTest("Benchmark: method_dispatch",
                                  benchmarkPath + "method_dispatch.mt");
        addOutputVerificationTest("Benchmark: null_guard_clause_hot",
                                  benchmarkPath + "null_guard_clause_hot.mt");
        addOutputVerificationTest("Benchmark: null_narrowing_hot",
                                  benchmarkPath + "null_narrowing_hot.mt");
        addOutputVerificationTest("Benchmark: null_narrowing_while_hot",
                                  benchmarkPath + "null_narrowing_while_hot.mt");
        addOutputVerificationTest("Benchmark: object_alloc",
                                  benchmarkPath + "object_alloc.mt");
        addOutputVerificationTest("Benchmark: object_alloc_nested",
                                  benchmarkPath + "object_alloc_nested.mt");
        addOutputVerificationTest("Benchmark: gc_cycle_churn",
                                  benchmarkPath + "gc_cycle_churn.mt");
        addOutputVerificationTest("Benchmark: overload_dispatch_hot",
                                  benchmarkPath + "overload_dispatch_hot.mt");
        addOutputVerificationTest("Benchmark: pattern_match_hot",
                                  benchmarkPath + "pattern_match_hot.mt");
        addOutputVerificationTest("Benchmark: primitive_method_dispatch",
                                  benchmarkPath + "primitive_method_dispatch.mt");
        addOutputVerificationTest("Benchmark: recursive",
                                  benchmarkPath + "recursive.mt");
        // MYT-539: reflection invoke, construction, field access, getClass and
        // discovery (the static-invoke and newInstance entries follow lookup_hot).
        addOutputVerificationTest("Benchmark: reflection_array_getset_hot",
                                  benchmarkPath + "reflection_array_getset_hot.mt");
        addOutputVerificationTest("Benchmark: reflection_discovery_scan",
                                  benchmarkPath + "reflection_discovery_scan.mt");
        addOutputVerificationTest("Benchmark: json_deserialize_hot",
                                  benchmarkPath + "json_deserialize_hot.mt");
        addOutputVerificationTest("Benchmark: reflection_handle_direct_hot",
                                  benchmarkPath + "reflection_handle_direct_hot.mt");
        addOutputVerificationTest("Benchmark: reflection_handle_invoke_hot",
                                  benchmarkPath + "reflection_handle_invoke_hot.mt");
        addOutputVerificationTest("Benchmark: reflection_handle_bound_hot",
                                  benchmarkPath + "reflection_handle_bound_hot.mt");
        addOutputVerificationTest("Benchmark: reflection_handle_lambda_hot",
                                  benchmarkPath + "reflection_handle_lambda_hot.mt");
        addOutputVerificationTest("Benchmark: reflection_field_getset_hot",
                                  benchmarkPath + "reflection_field_getset_hot.mt");
        addOutputVerificationTest("Benchmark: reflection_getclass_hot",
                                  benchmarkPath + "reflection_getclass_hot.mt");
        // MYT-650: the same native Object methods with and without a class of
        // 300 methods (the cost no longer grows with the program).
        addOutputVerificationTest("Benchmark: object_native_methods_hot",
                                  benchmarkPath + "object_native_methods_hot.mt");
        addOutputVerificationTest("Benchmark: object_native_methods_filler_hot",
                                  benchmarkPath + "object_native_methods_filler_hot.mt");
        addOutputVerificationTest("Benchmark: reflection_invoke_hot",
                                  benchmarkPath + "reflection_invoke_hot.mt");
        addOutputVerificationTest("Benchmark: reflection_lookup_hot",
                                  benchmarkPath + "reflection_lookup_hot.mt");
        addOutputVerificationTest("Benchmark: reflection_newinstance_hot",
                                  benchmarkPath + "reflection_newinstance_hot.mt");
        addOutputVerificationTest("Benchmark: reflection_static_invoke_hot",
                                  benchmarkPath + "reflection_static_invoke_hot.mt");
        addOutputVerificationTest("Benchmark: short_circuit_chain",
                                  benchmarkPath + "short_circuit_chain.mt");
        addOutputVerificationTest("Benchmark: static_call_hot",
                                  benchmarkPath + "static_call_hot.mt");
        addOutputVerificationTest("Benchmark: stream_pipeline_hot",
                                  benchmarkPath + "stream_pipeline_hot.mt");
        addOutputVerificationTest("Benchmark: string_interpolation_hot",
                                  benchmarkPath + "string_interpolation_hot.mt");
        addOutputVerificationTest("Benchmark: string_build_call_hot",
                                  benchmarkPath + "string_build_call_hot.mt");
        addOutputVerificationTest("Benchmark: string_ops",
                                  benchmarkPath + "string_ops.mt");
        addOutputVerificationTest("Benchmark: switch_dispatch_hot",
                                  benchmarkPath + "switch_dispatch_hot.mt");
        addOutputVerificationTest("Benchmark: try_catch_finally_hot",
                                  benchmarkPath + "try_catch_finally_hot.mt");

        // ====================================
        // Phase 1: additional benchmark coverage for runtime-perf work
        //   - deep_inheritance_hot          : 6-level chain, inherited-method dispatch
        //   - interface_dispatch_collections_hot : interface dispatch through ArrayList iterator
        //   - cast_miss_hot                 : isClassOf failure path
        //   - exception_throw_hot           : throw-dominant try/catch loop
        //   - ic_transition_hot             : mono -> poly -> mega IC promotion at one site
        //   - switch_on_string_hot          : string-keyed switch dispatch
        //   - substring_hot                 : substring allocation hot path
        //   - gc_churn_intense_hot          : sustained allocation pressure
        //   - array_literal_alloc_hot       : NEW_ARRAY literal inside loop body
        //   - value_class_mut_hot           : value-class write-skip path
        //   - int_only_arith_hot            : pure-INT arithmetic (companion to mixed loop)
        //
        // MYT-346: value_class_mut_hot is a regression canary for the fixed
        // OSR divergence on value-class write methods (JIT once printed
        // total=500 against the interpreter's total=2000000). MYT-631: the
        // receiver is written back now, so the total is 1 + 2 + ... + N.
        // ====================================
        addOutputVerificationTest("Benchmark: deep_inheritance_hot",
                                  benchmarkPath + "deep_inheritance_hot.mt");
        addOutputVerificationTest("Benchmark: interface_dispatch_collections_hot",
                                  benchmarkPath + "interface_dispatch_collections_hot.mt");
        addOutputVerificationTest("Benchmark: cast_miss_hot",
                                  benchmarkPath + "cast_miss_hot.mt");
        addOutputVerificationTest("Benchmark: exception_throw_hot",
                                  benchmarkPath + "exception_throw_hot.mt");
        addOutputVerificationTest("Benchmark: ic_transition_hot",
                                  benchmarkPath + "ic_transition_hot.mt");
        addOutputVerificationTest("Benchmark: switch_on_string_hot",
                                  benchmarkPath + "switch_on_string_hot.mt");
        addOutputVerificationTest("Benchmark: substring_hot",
                                  benchmarkPath + "substring_hot.mt");
        addOutputVerificationTest("Benchmark: gc_churn_intense_hot",
                                  benchmarkPath + "gc_churn_intense_hot.mt");
        addOutputVerificationTest("Benchmark: array_literal_alloc_hot",
                                  benchmarkPath + "array_literal_alloc_hot.mt");
        addOutputVerificationTest("Benchmark: value_class_mut_hot",
                                  benchmarkPath + "value_class_mut_hot.mt");
        addOutputVerificationTest("Benchmark: int_only_arith_hot",
                                  benchmarkPath + "int_only_arith_hot.mt");
        // MYT-611: boxed field vs raw primitive comparisons.
        addOutputVerificationTest("Benchmark: field_compare_hot",
                                  benchmarkPath + "field_compare_hot.mt");
        // MYT-612: value-class element-field writes.
        addOutputVerificationTest("Benchmark: value_class_array_field_write",
                                  benchmarkPath + "value_class_array_field_write.mt");
        addOutputVerificationTest("Benchmark: value_receiver_argument_hot",
                                  benchmarkPath + "value_receiver_argument_hot.mt");
        // MYT-655: element fields of an object array of 16+ elements.
        addOutputVerificationTest("Benchmark: object_array_field_hot",
                                  benchmarkPath + "object_array_field_hot.mt");
        // MYT-568: collection/stream baseline before the MYT-573 refactor.
        // list_sort_sorted_probe is intentionally unregistered: it sorts an
        // already-sorted list deeper than the VM call-depth limit and fails
        // with a stack overflow by design (see docs/bench-baseline.md).
        addOutputVerificationTest("Benchmark: collection_foreach_lambda_hot",
                                  benchmarkPath + "collection_foreach_lambda_hot.mt");
        addOutputVerificationTest("Benchmark: list_sort_hot",
                                  benchmarkPath + "list_sort_hot.mt");
        addOutputVerificationTest("Benchmark: stream_distinct_hot",
                                  benchmarkPath + "stream_distinct_hot.mt");
        addOutputVerificationTest("Benchmark: map_iteration_hot",
                                  benchmarkPath + "map_iteration_hot.mt");
        addOutputVerificationTest("Benchmark: stream_collect_hot",
                                  benchmarkPath + "stream_collect_hot.mt");
        addOutputVerificationTest("Benchmark: list_iface_iteration_hot",
                                  benchmarkPath + "list_iface_iteration_hot.mt");
        addOutputVerificationTest("Benchmark: list_iface_foreach_hot",
                                  benchmarkPath + "list_iface_foreach_hot.mt");
        // MYT-584: one FIFO workload through Queue<Int> per implementation.
        addOutputVerificationTest("Benchmark: queue_arraydeque_hot",
                                  benchmarkPath + "queue_arraydeque_hot.mt");
        addOutputVerificationTest("Benchmark: queue_arrayqueue_hot",
                                  benchmarkPath + "queue_arrayqueue_hot.mt");
        addOutputVerificationTest("Benchmark: queue_linkedlist_hot",
                                  benchmarkPath + "queue_linkedlist_hot.mt");
        // MYT-585: one Int-keyed map workload per implementation.
        addOutputVerificationTest("Benchmark: map_hashmap_int_hot",
                                  benchmarkPath + "map_hashmap_int_hot.mt");
        addOutputVerificationTest("Benchmark: map_linkedhashmap_int_hot",
                                  benchmarkPath + "map_linkedhashmap_int_hot.mt");
        for (auto& test : testCases)  // up to 13 s with --no-jit
        {
            if (test.getName().starts_with("Benchmark: ")) test.setTimeLimit(TestDeadline::kLongLimit);
        }

        // ====================================
        // COMMENTED OUT - Test files were not created
        // ====================================
        /*
        addOutputVerificationTest("Await Lambda Basic",
                        passPath + "awaitLambdaBasic.mt");
        addOutputVerificationTest("Await Lambda Chain",
                        passPath + "awaitLambdaChain.mt");
        addOutputVerificationTest("Await Lambda Closure",
                        passPath + "awaitLambdaClosure.mt");
        addOutputVerificationTest("Await Lambda Generic",
                        passPath + "awaitLambdaGeneric.mt");
        addOutputVerificationTest("Await Lambda Parallel",
                        passPath + "awaitLambdaParallel.mt");
        addOutputVerificationTest("Await Lambda Nested",
                        passPath + "awaitLambdaNested.mt");
        addOutputVerificationTest("Await Lambda Composition",
                        passPath + "awaitLambdaComposition.mt");
        addOutputVerificationTest("Interface Generics Import Basic",
                        passPath + "interfaceGenericsImportBasic.mt");
        addOutputVerificationTest("Interface Generics Import Complex",
                        passPath + "interfaceGenericsImportComplex.mt");
        addOutputVerificationTest("Interface Generics Import Chain",
                        passPath + "interfaceGenericsImportChain.mt");
        addOutputVerificationTest("Interface Generics Import Diamond",
                        passPath + "interfaceGenericsImportDiamond.mt");
        addOutputVerificationTest("Interface Generics Import Wildcard",
                        passPath + "interfaceGenericsImportWildcard.mt");
        addOutputVerificationTest("Interface Generics Import Nested",
                        passPath + "interfaceGenericsImportNested.mt");
        addTestFromFile("Interface Generics Import Mismatch Error",
                        passPath + "interfaceGenericsImportMismatch.mt",
                        TestType::ERROR_EXPECTED);
        addOutputVerificationTest("Lambda Interface Generics Basic",
                        passPath + "lambdaInterfaceGenericsBasic.mt");
        addOutputVerificationTest("Lambda Interface Generics Functional",
                        passPath + "lambdaInterfaceGenericsFunctional.mt");
        addOutputVerificationTest("Lambda Interface Generics Chain",
                        passPath + "lambdaInterfaceGenericsChain.mt");
        addOutputVerificationTest("Lambda Interface Generics Composition",
                        passPath + "lambdaInterfaceGenericsComposition.mt");
        addOutputVerificationTest("Lambda Interface Generics Type Inference",
                        passPath + "lambdaInterfaceGenericsTypeInference.mt");
        addOutputVerificationTest("Lambda Interface Generics Bounded",
                        passPath + "lambdaInterfaceGenericsBounded.mt");
        addOutputVerificationTest("Await Interface Basic",
                        passPath + "awaitInterfaceBasic.mt");
        addOutputVerificationTest("Await Interface Generic",
                        passPath + "awaitInterfaceGeneric.mt");
        addOutputVerificationTest("Await Interface Polymorphism",
                        passPath + "awaitInterfacePolymorphism.mt");
        addOutputVerificationTest("Await Interface Chain",
                        passPath + "awaitInterfaceChain.mt");
        addOutputVerificationTest("Await Interface Parallel",
                        passPath + "awaitInterfaceParallel.mt");
        addOutputVerificationTest("All Features Basic",
                        passPath + "allFeaturesBasic.mt");
        addOutputVerificationTest("All Features Complex",
                        passPath + "allFeaturesComplex.mt");
        addOutputVerificationTest("All Features Event System",
                        passPath + "allFeaturesEventSystem.mt");
        addOutputVerificationTest("All Features Data Pipeline",
                        passPath + "allFeaturesDataPipeline.mt");
        addOutputVerificationTest("All Features State Machine",
                        passPath + "allFeaturesStateMachine.mt");
        addOutputVerificationTest("Integration Safe Cast Pattern",
                        passPath + "integrationSafeCastPattern_pass.mt");
        addOutputVerificationTest("Integration Cast Cleanup Failed",
                        passPath + "integrationCastCleanupFailed_pass.mt");
        addOutputVerificationTest("Integration Cast Retry",
                        passPath + "integrationCastRetry_pass.mt");
        addOutputVerificationTest("Integration Cast Finally",
                        passPath + "integrationCastFinally_pass.mt");
        addOutputVerificationTest("Integration Type Narrowing Control",
                        passPath + "integrationTypeNarrowingControl_pass.mt");
        addOutputVerificationTest("Integration Loop Type Inference",
                        passPath + "integrationLoopTypeInference_pass.mt");
        addOutputVerificationTest("Integration Switch Type Guard",
                        passPath + "integrationSwitchTypeGuard_pass.mt");
        addOutputVerificationTest("Integration Polymorphic Dispatch",
                        passPath + "integrationPolymorphicDispatch_pass.mt");
        addOutputVerificationTest("Integration Lambda Type Flow",
                        passPath + "integrationLambdaTypeFlow_pass.mt");
        addOutputVerificationTest("Integration Cast In Loop",
                        passPath + "integrationCastInLoop_pass.mt");
        addOutputVerificationTest("Integration Cast In Conditional",
                        passPath + "integrationCastInConditional_pass.mt");
        addOutputVerificationTest("Integration Cast In Recursion",
                        passPath + "integrationCastInRecursion_pass.mt");
        addOutputVerificationTest("Integration Cast In Async",
                        passPath + "integrationCastInAsync_pass.mt");
        addOutputVerificationTest("Integration All Generic Control",
                        passPath + "integrationAllGenericControl_pass.mt");
        addOutputVerificationTest("Integration All Async Casting",
                        passPath + "integrationAllAsyncCasting_pass.mt");
        addOutputVerificationTest("Integration All Type Safe Error",
                        passPath + "integrationAllTypeSafeError_pass.mt");
        addOutputVerificationTest("Integration All Feature Showcase",
                        passPath + "integrationAllFeatureShowcase_pass.mt");
        */
        ;

        // MYT-291: regression guard for the asmjit cc.finalize crash on a
        // regular loop containing a 3+ JUMP_IF_*_OR_POP short-circuit
        // chain (JsonCursor::skipWs shape). MYT-738: the JIT compiles it.
        addOutputVerificationTest("MYT-291 JIT OR-chain in loop",
                        passPath + "jitOrChainInLoop_pass.mt");
        addOutputVerificationTest("MYT-291 code-editor JSON LSP startup",
                        passPath + "jitJsonLspStartup_pass.mt");

        // MYT-300 regression: chained float `&&` misbehaves under JIT.
        // Pins two patterns from rts_step2.mt — selection-store (bool field
        // on SoA object array) and edge-pan guard with `(float)int` cast.
        addOutputVerificationTest("MYT-300 JIT chained float AND",
                        passPath + "myt300JitFloatAndChain.mt");

        // MYT-302 regression: SoA bool alias-snapshot under JIT must not
        // silently exit. Snapshot pattern `Unit u = arr[i]` (materializeInstance)
        // followed by `if (u.bool_field)` in a hot OSR loop — distinct from
        // MYT-300 which covered the fused `arr[i].field` direct path.
        addOutputVerificationTest("MYT-302 JIT SoA bool alias snapshot",
                        passPath + "myt302JitBoolAliasSnapshot.mt");
        // MYT-302 ticket-repro variant: verbatim script from the bug report
        // (512-element array, 20 initialized units all selected=false). Pins
        // the exact pattern users hit so a regression that breaks only the
        // sparsely-populated / large-array shape also gets caught.
        addOutputVerificationTest("MYT-302 JIT bool alias ticket repro",
                        passPath + "myt302JitBoolAliasTicketRepro.mt");
        addOutputVerificationTest("MYT-302 JIT bool alias void call",
                        passPath + "myt302JitBoolAliasVoidCall.mt");

        // MYT-308 regression: hot heap loop with int-array accesses plus a
        // dead-store + sentinel break pattern must not crash under JIT.
        addOutputVerificationTest("MYT-308 JIT heap dead-store sentinel",
                        passPath + "myt308JitHeapDeadStoreSentinel.mt");
        // MYT-308 follow-up: same heap-over-global-arrays shape *without*
        // the dead-store sentinel (the variant rts_step13.mt actually uses).
        // Back-edge tier-up compiled the inner while and crashed after ~3s of
        // demo runtime. MYT-738: both functions and their loops are compiled.
        addOutputVerificationTest("MYT-308 JIT heap global-array OSR",
                        passPath + "myt308JitHeapGlobalArrayOsr.mt");
        // MYT-738: the program that the JIT's refusals of loop shapes were
        // made for, with a scripted user.
        addOutputVerificationTest("MYT-738 Code Editor Without A Window",
                        passPath + "headlessEditor/headlessEditor.mt");

        // MYT-314 regression: a hot non-looping leaf function must tier up
        // via PROFILE_ENTER -> JitProfiler::recordEntry -> JitCompiler::
        // compile. Pre-fix the only tier-up path was OSR (loop-only), so
        // recursive/leaf-call hotness silently stayed in the interpreter.
        addOutputVerificationTest("MYT-314 JIT function-entry tier",
                        passPath + "myt314JitFunctionEntryTier_pass.mt");

        // MYT-322 regression: free-function direct JIT-to-JIT dispatch.
        // Warms two function callees — one above MIN_DIRECT_CALL_INSTRUCTION_
        // COUNT (routes through jit_call_function_direct's pre-cached IC
        // fields), one below (stays on the cheaper callFunctionFromJit
        // mini-interpret path). Also exercises pendingException propagation
        // across the direct-dispatch boundary by throwing from a large
        // callee. Result correctness is the signal — perf is covered by the
        // benchmark suite.
        addOutputVerificationTest("MYT-322 JIT direct function dispatch",
                        passPath + "jitDirectFunctionDispatch_pass.mt");

        // Programs that use generics, overloads, lambdas and promises together.
        for (const std::string program : {"programOrders", "programLoader", "programCacheOverloads"})
        {
            addOutputVerificationTest(program, passPath + program + ".mt");
            addMtcRoundTripTest(program + " (.mtc)", passPath + program + ".mt");
        }

        setupMyt646Tests();
        setupMyt745Tests();
        setupLargeFrameTests();
        setupCallArgumentTests();
        setupHostFunctionTests();
    }
}
