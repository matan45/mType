#include "AnnotationTestSuite.hpp"

namespace tests::testSuite
{
    using namespace testFramework;

    void AnnotationTestSuite::setupTests()
    {
        // ===== USER-DEFINED ANNOTATIONS (MYT-108) - PASS TESTS =====

        addOutputVerificationTest("Annotation Declaration - Empty Body",
                                  passPath + "annotation_declare_empty_pass.mt");

        addOutputVerificationTest("Annotation Declaration - Int Param + Reflection",
                                  passPath + "annotation_declare_int_pass.mt");

        addOutputVerificationTest("Annotation Declaration - String Positional Shorthand",
                                  passPath + "annotation_declare_string_pass.mt");

        addOutputVerificationTest("Annotation Declaration - Partial Defaults",
                                  passPath + "annotation_defaults_partial_pass.mt");

        addOutputVerificationTest("Annotation On Field (instance + static)",
                                  passPath + "annotation_on_field_pass.mt");

        addOutputVerificationTest("Annotation On Constructor",
                                  passPath + "annotation_on_constructor_pass.mt");

        addOutputVerificationTest("Annotation On Top-Level Function",
                                  passPath + "annotation_on_top_function_pass.mt");

        addOutputVerificationTest("Annotation Arrays and Nullable Params",
                                  passPath + "annotation_array_params_pass.mt");

        // ===== USER-DEFINED ANNOTATIONS (MYT-108) - ERROR TESTS =====

        addTestFromFile("Annotation Usage - Unknown Annotation",
                        errorPath + "unknown_annotation_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Unknown annotation");

        addTestFromFile("Annotation Usage - Wrong Param Type",
                        errorPath + "wrong_param_type_error.mt",
                        TestType::ERROR_EXPECTED,
                        "expects int");

        addTestFromFile("Annotation Usage - Missing Required Param",
                        errorPath + "missing_required_param_error.mt",
                        TestType::ERROR_EXPECTED,
                        "missing required parameter");

        addTestFromFile("Annotation Usage - Unknown Param Name",
                        errorPath + "unknown_param_name_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Unknown parameter");

        addTestFromFile("Annotation Usage - Unknown Annotation On Function",
                        errorPath + "unknown_annotation_on_function_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Unknown annotation");

        addTestFromFile("Annotation Array - Wrong Element Type",
                        errorPath + "array_wrong_element_type_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Expected numeric literal");

        addTestFromFile("Annotation Array - Missing Required Param",
                        errorPath + "array_missing_required_param_error.mt",
                        TestType::ERROR_EXPECTED,
                        "missing required parameter");

        addTestFromFile("Annotation Array - Invalid Default",
                        errorPath + "array_invalid_default_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Expected integer literal");

        addTestFromFile("Annotation Param - Unsupported Object",
                        errorPath + "unsupported_object_annotation_param_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Annotation parameter type");

        addTestFromFile("Annotation Param - Nullable Primitive",
                        errorPath + "nullable_primitive_annotation_param_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Primitive annotation parameters cannot be nullable");

        // ===== MYT-375: FORGIVING CONVERSIONS - PASS TESTS =====
        // Validator isAssignable/coerceValue widening + shorthand acceptance.

        addOutputVerificationTest("Annotation Class-ref Wrapped Into Class[]",
                                  passPath + "annotation_class_ref_single_wrap_pass.mt");

        addOutputVerificationTest("Annotation int[] Widened To float[]",
                                  passPath + "annotation_int_array_to_float_array_pass.mt");

        addOutputVerificationTest("Annotation Empty Array Literal",
                                  passPath + "annotation_empty_array_pass.mt");

        addOutputVerificationTest("Annotation int Widened To float",
                                  passPath + "annotation_int_to_float_widen_pass.mt");

        addOutputVerificationTest("Annotation Nullable Ref With Non-null Value",
                                  passPath + "annotation_nullable_ref_nonnull_pass.mt");

        // ===== MYT-375: FORGIVING CONVERSIONS / SHORTHAND - ERROR TESTS =====

        addTestFromFile("Annotation Null On Non-nullable Reference",
                        errorPath + "null_on_nonnullable_ref_error.mt",
                        TestType::ERROR_EXPECTED,
                        "is not nullable but received null");

        addTestFromFile("Annotation Positional Shorthand On Multi-param",
                        errorPath + "positional_shorthand_multi_param_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Positional shorthand only allowed");

        // ===== MYT-376: COMPILE-TIME CONSTANT-FOLDED ARGUMENTS - PASS TESTS =====

        addOutputVerificationTest("Annotation Const - Arithmetic Expression",
                                  passPath + "annotation_const_arithmetic_pass.mt");

        addOutputVerificationTest("Annotation Const - String Concatenation",
                                  passPath + "annotation_const_string_concat_pass.mt");

        addOutputVerificationTest("Annotation Const - Unary / Logical-not / Ternary",
                                  passPath + "annotation_const_unary_ternary_pass.mt");

        addOutputVerificationTest("Annotation Const - Primitive Cast",
                                  passPath + "annotation_const_cast_pass.mt");

        addOutputVerificationTest("Annotation Const - Named Class::FIELD Constant",
                                  passPath + "annotation_named_const_scoped_pass.mt");

        addOutputVerificationTest("Annotation Const - Constant Referencing Constant",
                                  passPath + "annotation_const_refs_const_pass.mt");

        addOutputVerificationTest("Annotation Const - int[] Per-element Folding",
                                  passPath + "annotation_const_int_array_pass.mt");

        addOutputVerificationTest("Annotation Const - float[] Promotion From Folded Elements",
                                  passPath + "annotation_const_float_array_promote_pass.mt");

        addOutputVerificationTest("Annotation Const - string[] Per-element Folding",
                                  passPath + "annotation_const_string_array_scoped_pass.mt");

        addOutputVerificationTest("Annotation Const - Imported Class::FIELD Constant",
                                  passPath + "annotation_const_imported_pass.mt");

        addOutputVerificationTest("Annotation Const - Folded int Widened To float Param",
                                  passPath + "annotation_const_expr_float_widen_pass.mt");

        addOutputVerificationTest("Annotation Const - bool[] Per-element Folding",
                                  passPath + "annotation_const_bool_array_pass.mt");

        addOutputVerificationTest("Annotation Const - bool From Comparison/Logical Expr",
                                  passPath + "annotation_const_bool_expr_pass.mt");

        addOutputVerificationTest("Annotation Const - Casts To float/String/bool",
                                  passPath + "annotation_const_cast_widen_pass.mt");

        addOutputVerificationTest("Annotation Const - Modulo Expression",
                                  passPath + "annotation_const_modulo_pass.mt");

        addOutputVerificationTest("Annotation Const - Folded Arg On Method",
                                  passPath + "annotation_const_on_method_pass.mt");

        for (const std::string fixture : {"arithmetic", "string_concat", "unary_ternary", "refs_const", "string_array_scoped",
                                          "imported", "expr_float_widen", "on_method"})
        {
            addMtcRoundTripTest("Annotation Const - " + fixture + " (.mtc)",
                                passPath + "annotation_const_" + fixture + "_pass.mt");
        }

        addOutputVerificationTest("Annotation DI - Reflection Field Injection + Qualifier Constant",
                                  passPath + "di_field_injection_pass.mt");

        // ===== MYT-376: COMPILE-TIME CONSTANT-FOLDED ARGUMENTS - ERROR TESTS =====
        // The boundary stays precise: only compile-time constants fold; genuine
        // runtime forms still error.

        addTestFromFile("Annotation Const - New Construction Rejected",
                        errorPath + "annotation_const_new_error.mt",
                        TestType::ERROR_EXPECTED,
                        "not a compile-time constant");

        addTestFromFile("Annotation Const - Method Call Rejected",
                        errorPath + "annotation_const_method_call_error.mt",
                        TestType::ERROR_EXPECTED,
                        "not a compile-time constant");

        addTestFromFile("Annotation Const - Non-final Field Rejected",
                        errorPath + "annotation_const_nonfinal_field_error.mt",
                        TestType::ERROR_EXPECTED,
                        "must reference a 'static final' field");

        addTestFromFile("Annotation Const - Non-foldable Initializer Rejected",
                        errorPath + "annotation_const_nonfoldable_init_error.mt",
                        TestType::ERROR_EXPECTED,
                        "not a compile-time constant");

        addTestFromFile("Annotation Const - Unknown Field Rejected",
                        errorPath + "annotation_const_unknown_field_error.mt",
                        TestType::ERROR_EXPECTED,
                        "no static final field");

        addTestFromFile("Annotation Const - Cyclic Dependency Rejected",
                        errorPath + "annotation_const_cyclic_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Cyclic compile-time constant dependency");

        addTestFromFile("Annotation Const - Division By Zero Not Folded",
                        errorPath + "annotation_const_div_zero_error.mt",
                        TestType::ERROR_EXPECTED,
                        "could not be folded");

        addTestFromFile("Annotation Const - Heterogeneous Folded Array Rejected",
                        errorPath + "annotation_const_hetero_array_error.mt",
                        TestType::ERROR_EXPECTED,
                        "element type mismatch");

        addTestFromFile("Annotation Const - Runtime Value Param Canary",
                        errorPath + "runtime_value_param_error.mt",
                        TestType::ERROR_EXPECTED,
                        "not a compile-time constant");

        addTestFromFile("Annotation Const - Non-bool Ternary Condition Rejected",
                        errorPath + "annotation_const_ternary_nonbool_error.mt",
                        TestType::ERROR_EXPECTED,
                        "ternary condition must fold to a boolean");

        addTestFromFile("Annotation Const - Cast To Non-primitive Rejected",
                        errorPath + "annotation_const_cast_nonprimitive_error.mt",
                        TestType::ERROR_EXPECTED,
                        "must target a primitive type");

        // ===== MYT-108: DECLARATION SYMMETRY (bool / float / Class) - PASS TESTS =====

        addOutputVerificationTest("Annotation Declaration - Bool Param + Reflection",
                                  passPath + "annotation_declare_bool_pass.mt");

        addOutputVerificationTest("Annotation Declaration - Float Param + Reflection",
                                  passPath + "annotation_declare_float_pass.mt");

        addOutputVerificationTest("Annotation Declaration - Class Param + Reflection",
                                  passPath + "annotation_declare_class_param_pass.mt");

        // ===== @Override ANNOTATION - PASS TESTS =====
        // Tests for valid @Override usage with parent classes and interfaces

        addOutputVerificationTest("Override Parent Class Method",
                                  passPath + "override_parent_class_pass.mt");

        addOutputVerificationTest("Override Interface Method",
                                  passPath + "override_interface_pass.mt");

        addOutputVerificationTest("Override Grandparent Method",
                                  passPath + "override_grandparent_pass.mt");

        // ===== @Script ANNOTATION - PASS TESTS =====
        // Tests for @Script annotation marking classes for C++ binding

        addOutputVerificationTest("Script Annotation on Classes",
                                  passPath + "script_annotation_pass.mt");

        addOutputVerificationTest("Script Annotation Valid Requirements",
                                  passPath + "script_annotation_valid.mt");

        // ===== @Script C++ INTEROP - PASS TESTS =====
        // Tests createObject + callMethod path (reproduces MYT-25 regression)

        addInteropTest("Script C++ Interop - createObject + callMethod",
                       passPath + "script_callmethod_test.mt");

        addInteropTest("Script C++ Interop - Native String Comparison",
                       passPath + "script_native_string_compare_test.mt");

        addInteropTest("Script C++ Interop - Async callMethod",
                       passPath + "script_async_callmethod_test.mt");

        // ===== @EntryPoint ANNOTATION - PASS TESTS =====
        // Tests for @EntryPoint annotation marking classes as executable entry points

        addOutputVerificationTest("EntryPoint Annotation on Class",
                                  passPath + "entrypoint_annotation_pass.mt");

        addOutputVerificationTest("EntryPoint Print Args",
                                  passPath + "entrypoint_print_args_pass.mt");

        addOutputVerificationTest("EntryPoint Async Main (MYT-699)",
                                  passPath + "entrypoint_async_main_pass.mt");
        addMtcRoundTripTest("EntryPoint Async Main (.mtc, MYT-699)",
                            passPath + "entrypoint_async_main_pass.mt");

        // ===== MULTIPLE ANNOTATIONS - PASS TESTS =====
        // Tests for using multiple annotations together

        addOutputVerificationTest("Multiple Annotations Combined",
                                  passPath + "multiple_annotations_pass.mt");

        // ===== @Throw ANNOTATION - PASS TESTS =====
        // Tests for valid @Throw usage with exception declarations

        addOutputVerificationTest("Throw Single Exception",
                                  passPath + "single_exception_pass.mt");

        addOutputVerificationTest("Throw Multiple Exceptions",
                                  passPath + "multiple_exceptions_pass.mt");

        addOutputVerificationTest("Throw on Method",
                                  passPath + "method_throw_pass.mt");

        addOutputVerificationTest("Throw Combined with Override",
                                  passPath + "combined_annotations_pass.mt");

        // ===== @Override ANNOTATION - ERROR TESTS =====
        // Tests for invalid @Override usage that should fail compilation

        addTestFromFile("Override Without Parent Method",
                        errorPath + "override_no_parent_method_error.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Override With Wrong Signature",
                        errorPath + "override_wrong_signature_error.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Override With Wrong Parameter Count",
                        errorPath + "override_wrong_param_count_error.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Override Without Parent Class",
                        errorPath + "override_no_parent_error.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Override With Wrong Return Type",
                        errorPath + "override_wrong_return_type_error.mt",
                        TestType::ERROR_EXPECTED);

        // ===== @Script ANNOTATION - ERROR TESTS =====
        // Tests for invalid @Script usage that should fail compilation

        addTestFromFile("Script on Abstract Class",
                        errorPath + "script_annotation_abstract_error.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Script Without Default Constructor",
                        errorPath + "script_annotation_no_default_constructor_error.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Script Without Update Method",
                        errorPath + "script_annotation_no_update_method_error.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Script With Wrong Update Signature",
                        errorPath + "script_annotation_wrong_update_signature_error.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Script Without Start Method",
                        errorPath + "script_annotation_no_start_method_error.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Script Without Clean Method",
                        errorPath + "script_annotation_no_clean_method_error.mt",
                        TestType::ERROR_EXPECTED);

        // ===== @EntryPoint ANNOTATION - ERROR TESTS =====
        // Tests for invalid @EntryPoint usage that should fail compilation

        addTestFromFile("EntryPoint on Abstract Class",
                        errorPath + "entrypoint_abstract_error.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("EntryPoint Without Main Method",
                        errorPath + "entrypoint_no_main_error.mt",
                        TestType::ERROR_EXPECTED);

        for (const char* fixture : {"entrypoint_async_main_no_args_error.mt", "entrypoint_async_main_result_error.mt",
                                    "entrypoint_async_main_private_error.mt", "entrypoint_promise_main_error.mt",
                                    "entrypoint_main_int_error.mt", "entrypoint_main_boxes_error.mt",
                                    "entrypoint_main_object_error.mt"})
        {
            addTestFromFile(std::string("MYT-699 ") + fixture, errorPath + fixture, TestType::ERROR_EXPECTED,
                            "public static function async main(string[] args): Promise<void>");
        }

        setupLoadedEntryPointTests();

        // ===== @Throw ANNOTATION - ERROR TESTS =====
        // Tests for invalid @Throw usage that should fail compilation

        addTestFromFile("Throw Invalid Exception Class",
                        errorPath + "invalid_exception_class_error.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Throw Non-Exception Class",
                        errorPath + "non_exception_class_error.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Throw Empty Parameter List",
                        errorPath + "empty_throw_error.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Throw On Field Rejected",
                        errorPath + "throw_on_field_error.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot be applied to");

        addTestFromFile("Throw On Constructor Rejected",
                        errorPath + "throw_on_constructor_error.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot be applied to");

        addTestFromFile("Throw On Method Parameter Rejected",
                        errorPath + "throw_on_parameter_error.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot be applied to");

        addTestFromFile("Throw On Class Declaration Rejected",
                        errorPath + "throw_on_class_error.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot be applied to");

        addTestFromFile("Throw Wrong Parameter Name",
                        errorPath + "throw_wrong_param_name_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Unknown parameter");

        addTestFromFile("Throw Empty Array Literal",
                        errorPath + "throw_empty_array_error.mt",
                        TestType::ERROR_EXPECTED,
                        "at least one exception class");

        addTestFromFile("Throw Duplicate Annotation On Method",
                        errorPath + "throw_duplicate_annotation_error.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Script On Function Rejected",
                        errorPath + "script_on_function_error.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot be applied to");

        addOutputVerificationTest("Throw Duplicate Exception In List (current behavior)",
                                  passPath + "throw_duplicate_in_list_pass.mt");

        addOutputVerificationTest("Throw Override Widens Exception Set (current behavior)",
                                  passPath + "throw_override_widens_pass.mt");

        addOutputVerificationTest("Throw Override Drops Annotation (current behavior)",
                                  passPath + "throw_override_dropped_pass.mt");

        addOutputVerificationTest("Throw DCE Preserves Unused Function",
                                  passPath + "throw_dce_preserves_function_pass.mt");

        addOutputVerificationTest("Throw DCE Preserves Unused Method",
                                  passPath + "throw_dce_preserves_method_pass.mt");

        // ===== MYT-109 (3a): META-ANNOTATIONS - PASS TESTS =====

        addOutputVerificationTest("Meta-annotation Declaration Parses",
                                  passPath + "meta_annotation_decl_pass.mt");

        addOutputVerificationTest("Meta-annotation @Retention(SOURCE) Stripped",
                                  passPath + "meta_retention_source_stripped_pass.mt");

        addOutputVerificationTest("Constructor Annotation Reflection",
                                  passPath + "annotation_on_ctor_reflection_pass.mt");

        addOutputVerificationTest("Annotations End-to-End Demo",
                                  passPath + "annotations_demo_pass.mt");

        // ===== MYT-109 (3a): META-ANNOTATIONS - ERROR TESTS =====

        addTestFromFile("Meta-annotation @Target Violation",
                        errorPath + "meta_target_violation_error.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot be applied to");

        // ===== MYT-110: PARAMETER-LEVEL ANNOTATIONS - PASS TESTS =====

        addOutputVerificationTest("Parameter Annotation On Method",
                                  passPath + "annotation_on_parameter_pass.mt");

        addOutputVerificationTest("Parameter Annotation On Constructor",
                                  passPath + "annotation_on_ctor_parameter_pass.mt");

        addOutputVerificationTest("Parameter Annotation On Static Method + getAnnotations()",
                                  passPath + "annotation_on_static_parameter_pass.mt");

        addOutputVerificationTest("Parameter @Retention(SOURCE) Stripped",
                                  passPath + "parameter_retention_source_stripped_pass.mt");

        // ===== MYT-110: PARAMETER-LEVEL ANNOTATIONS - ERROR TESTS =====

        addTestFromFile("Parameter @Target Violation (method)",
                        errorPath + "parameter_target_violation_error.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot be applied to");

        addTestFromFile("Parameter @Target Violation (top-level function)",
                        errorPath + "function_parameter_target_violation_error.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot be applied to");

        // === EDGE CASE TESTS - marker / generic method param ===
        addOutputVerificationTest("Marker Annotation No Args",
                        passPath + "markerAnnotationNoArgs.mt");
        addOutputVerificationTest("Annotation On Generic Method Param",
                        passPath + "annotationOnGenericMethodParam.mt");

        // ===== VK-1458: @Script LIFECYCLE HOOKS INHERITED FROM A BASE CLASS =====

        addOutputVerificationTest("@Script Inherited Lifecycle Hooks (Behaviour-style base)",
                                  passPath + "script_inherited_lifecycle_pass.mt");

        addTestFromFile("@Script Inherited Hooks - onUpdate Still Required",
                        errorPath + "script_inherited_missing_update_error.mt",
                        TestType::ERROR_EXPECTED,
                        "required onUpdate method");

        // ===== MYT-545: ANNOTATIONS ON AN INTERFACE DECLARATION =====

        addOutputVerificationTest("MYT-545 Interface Annotations Parse",
                                  passPath + "myt545InterfaceAnnotationParses.mt");
        addTestFromFile("MYT-545 Interface @Script Rejected",
                        errorPath + "myt545InterfaceScriptAnnotation.mt",
                        TestType::ERROR_EXPECTED,
                        "@Script cannot be applied to interface 'Behaviour'");
        addTestFromFile("MYT-545 Interface Duplicate Annotation",
                        errorPath + "myt545InterfaceDuplicateAnnotation.mt",
                        TestType::ERROR_EXPECTED,
                        "Duplicate annotation '@Tagged' on interface");
        addTestFromFile("MYT-545 Interface Unknown Annotation",
                        errorPath + "myt545InterfaceUnknownAnnotation.mt",
                        TestType::ERROR_EXPECTED,
                        "Unknown annotation '@Nope'");

        // ===== MYT-651: ANNOTATIONS ON AN INTERFACE METHOD AND ITS PARAMETERS =====

        addOutputVerificationTest("MYT-651 Interface Method Annotations Parse",
                                  passPath + "myt651InterfaceMethodAnnotationsParse.mt");
        addOutputVerificationTest("MYT-651 Interface Method Constant Argument",
                                  passPath + "myt651InterfaceMethodConstantArgument.mt");
        addMtcRoundTripTest("MYT-651 Interface Method Constant Argument (.mtc)",
                            passPath + "myt651InterfaceMethodConstantArgument.mt");
        addOutputVerificationTest("MYT-651 Interface Method @Override",
                                  passPath + "myt651InterfaceMethodOverride.mt");
        addTestFromFile("MYT-750 overrideInterfaceOtherTypes", errorPath + "overrideInterfaceOtherTypes.mt",
                        TestType::ERROR_EXPECTED, "Method 'f' in class 'C' is marked with @Override");
        addTestFromFile("MYT-750 @Override Of A Private Method", errorPath + "overridePrivateMethod.mt",
                        TestType::ERROR_EXPECTED,
                        "'f' of 'Base' is private; declare it public or protected");
        addOutputVerificationTest("MYT-651 Interface Method @Throw",
                                  passPath + "myt651InterfaceMethodThrow.mt");

        addTestFromFile("MYT-651 Interface Method Unknown Annotation",
                        errorPath + "myt651InterfaceMethodUnknownAnnotation.mt",
                        TestType::ERROR_EXPECTED,
                        "Unknown annotation '@Nope'");
        addTestFromFile("MYT-651 Interface Method Target Mismatch",
                        errorPath + "myt651InterfaceMethodTargetMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Annotation '@FieldOnly' cannot be applied to a METHOD");
        addTestFromFile("MYT-651 Interface Parameter Target Mismatch",
                        errorPath + "myt651InterfaceParameterTargetMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Annotation '@MethodOnly' cannot be applied to a PARAMETER");
        addTestFromFile("MYT-651 Interface Method Duplicate Annotation",
                        errorPath + "myt651InterfaceMethodDuplicateAnnotation.mt",
                        TestType::ERROR_EXPECTED,
                        "Duplicate annotation '@Tagged' on method");
        addTestFromFile("MYT-651 Interface Parameter Duplicate Annotation",
                        errorPath + "myt651InterfaceParameterDuplicateAnnotation.mt",
                        TestType::ERROR_EXPECTED,
                        "Duplicate annotation '@Tagged' on parameter");
        addTestFromFile("MYT-651 Interface Method Missing Required Parameter",
                        errorPath + "myt651InterfaceMethodMissingRequired.mt",
                        TestType::ERROR_EXPECTED,
                        "Annotation '@Named' is missing required parameter 'label'");
        addTestFromFile("MYT-651 Interface Dangling Annotation",
                        errorPath + "myt651InterfaceDanglingAnnotation.mt",
                        TestType::ERROR_EXPECTED,
                        "Annotations must precede an interface method signature");
        addTestFromFile("MYT-651 Interface @Override Without Parent Method",
                        errorPath + "myt651InterfaceOverrideWithoutParent.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'run' in interface 'Derived' is marked with @Override but no interface it extends declares 'run' with 1 parameter(s)");
        addTestFromFile("MYT-651 Interface @Throw Unknown Class",
                        errorPath + "myt651InterfaceThrowUnknownClass.mt",
                        TestType::ERROR_EXPECTED,
                        "Exception class 'NoSuchFailure' in @Throw annotation does not exist");

        // === MYT-742: @Override on a method of an interface further up ===
        addOutputVerificationTest("MYT-742 @Override Through Extended Interfaces",
                                  passPath + "myt742OverrideThroughInterfaces.mt");
        addMtcRoundTripTest("MYT-742 @Override Through Extended Interfaces (.mtc)",
                            passPath + "myt742OverrideThroughInterfaces.mt");
        addTestFromFile("MYT-742 @Override In No Extended Interface",
                        errorPath + "myt742OverrideInNoInterface.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'next' in class 'Counter' is marked with @Override but does not override");

        // === MYT-719: annotations of a .mtc are checked once every class and interface is registered ===
        for (const std::string name : {"myt719OverrideInterfaceMethodMtc", "myt719OverrideParentDeclaredLaterMtc",
                                       "myt719ThrowTypeDeclaredLaterMtc"})
        {
            addOutputVerificationTest("MYT-719 " + name + " (source)", passPath + name + ".mt");
            addMtcRoundTripTest("MYT-719 " + name + " (.mtc)", passPath + name + ".mt");
        }
    }
}
