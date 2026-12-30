#include "LombokTestSuite.hpp"

#include <stdexcept>
#include <string>

#include "../../services/ScriptInterpreter.hpp"

namespace tests::testSuite
{
    using namespace testFramework;

    void LombokTestSuite::setupTests()
    {
        // ===== PASS TESTS =====

        addOutputVerificationTest("Getter + AllArgsConstructor",
                                  passPath + "getter_allargs_pass.mt");

        addOutputVerificationTest("Setter + NoArgsConstructor",
                                  passPath + "setter_pass.mt");

        addOutputVerificationTest("Getter + Setter only (default ctor still auto-generated)",
                                  passPath + "getter_setter_only_pass.mt");

        addOutputVerificationTest("ToString",
                                  passPath + "tostring_pass.mt");

        addOutputVerificationTest("Data (getters/toString + structural equals/hashCode)",
                                  passPath + "data_pass.mt");

        addOutputVerificationTest("Builder fluent chain",
                                  passPath + "builder_pass.mt");

        addOutputVerificationTest("Builder setters are order-independent (int/string/bool)",
                                  passPath + "builder_reorder_pass.mt");

        addOutputVerificationTest("Builder over inheritance (mirrors inherited + own fields)",
                                  passPath + "builder_inheritance_pass.mt");

        addOutputVerificationTest("Builder reuse — independent instances",
                                  passPath + "builder_reuse_pass.mt");

        addOutputVerificationTest("Builder reuses a user-defined constructor (no duplicate)",
                                  passPath + "builder_explicit_ctor_pass.mt");

        addOutputVerificationTest("Builder with a nested @Builder object field",
                                  passPath + "builder_nested_pass.mt");

        addOutputVerificationTest("EqualsAndHashCode (structural equals + hash consistency)",
                                  passPath + "equals_hashcode_pass.mt");

        addOutputVerificationTest("Getter on final field",
                                  passPath + "getter_final_pass.mt");

        addOutputVerificationTest("AllArgsConstructor inheritance (super forwarding)",
                                  passPath + "allargs_inheritance_pass.mt");

        addOutputVerificationTest("Object-typed getters + nested toString",
                                  passPath + "object_fields_pass.mt");

        addOutputVerificationTest("ToString renders a null object field as \"null\"",
                                  passPath + "tostring_null_object_pass.mt");

        addOutputVerificationTest("Data with a string field — structural equals/hashCode",
                                  passPath + "data_string_equals_pass.mt");

        addOutputVerificationTest("EqualsAndHashCode over object fields (recursive equals)",
                                  passPath + "equals_hashcode_object_pass.mt");

        addOutputVerificationTest("Field-level @Getter — only annotated fields get accessors",
                                  passPath + "field_level_getter_pass.mt");

        addOutputVerificationTest("Data with only non-final fields (no-arg ctor)",
                                  passPath + "noargs_data_combo_pass.mt");

        addOutputVerificationTest("Skip-if-exists: user getter not overwritten",
                                  passPath + "skip_existing_getter_pass.mt");

        addOutputVerificationTest("ToString over all primitive field types",
                                  passPath + "tostring_primitives_pass.mt");

        addOutputVerificationTest("Getter over an array-typed field",
                                  passPath + "getter_array_pass.mt");

        addOutputVerificationTest("NoArgsConstructor chains to parent (super())",
                                  passPath + "noargs_inheritance_pass.mt");

        addOutputVerificationTest("Skip-if-exists: user toString not overwritten",
                                  passPath + "skip_existing_tostring_pass.mt");

        addOutputVerificationTest("Skip-if-exists: user setter not overwritten",
                                  passPath + "skip_existing_setter_pass.mt");

        // --- JIT / OSR over synthesized methods ---

        addOutputVerificationTest("Synthesized getter/setter in a hot loop (JIT/OSR)",
                                  passPath + "getter_setter_hotloop_pass.mt");

        // --- MYT-652: a class declared in an imported file ---
        // (synthesis walked the root file only: an imported class had no Lombok
        // members, no builder and no structural equals/hashCode). The helper
        // modules live in pass/imported/ and are not tests themselves.

        addOutputVerificationTest("MYT-652 Imported @Data class has accessors, toString and equals",
                                  passPath + "import_data_accessors_pass.mt");

        addOutputVerificationTest("MYT-652 Imported @Builder class has builder() and its companion",
                                  passPath + "import_builder_pass.mt");

        addOutputVerificationTest("MYT-652 Builder through a selective import",
                                  passPath + "import_selective_builder_pass.mt");

        addOutputVerificationTest("MYT-652 Imported @ToString and constructor annotations",
                                  passPath + "import_tostring_ctors_pass.mt");

        addOutputVerificationTest("MYT-652 @Data class two imports away, imported twice",
                                  passPath + "import_transitive_data_pass.mt");

        addOutputVerificationTest("MYT-652 Local @Builder class extends an imported class",
                                  passPath + "import_parent_local_builder_pass.mt");

        addOutputVerificationTest("MYT-652 Imported int-only class has structural equals/hashCode",
                                  passPath + "import_structural_equality_pass.mt");

        addMtcRoundTripTest("MYT-652 Imported @Builder class (.mtc)",
                            passPath + "import_builder_pass.mt");

        addMtcRoundTripTest("MYT-652 Imported @Data class (.mtc)",
                            passPath + "import_data_accessors_pass.mt");

        addOutputVerificationTest("Generated equals in a hot loop agrees with the interpreter",
                                  passPath + "equalsInHotLoop.mt");
        addOutputVerificationTest("Generated members of primitive fields need no imports",
                                  passPath + "primitiveFieldsWithoutImports.mt");
        addMtcRoundTripTest("Generated members of primitive fields need no imports (.mtc)",
                            passPath + "primitiveFieldsWithoutImports.mt");
        addOutputVerificationTest("MYT-726 Child of an @EqualsAndHashCode class compares its own fields",
                                  passPath + "myt726EqualsAndHashCodeParent.mt");

        // ===== ERROR TESTS =====

        addTestFromFile("@Getter on function rejected (@Target)",
                        errorPath + "getter_on_function_error.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot be applied to");

        addTestFromFile("@Data on function rejected (@Target)",
                        errorPath + "data_on_function_error.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot be applied to");

        // Skip-error canaries assert the SPECIFIC unresolved accessor (the
        // method-not-found message embeds the method name) rather than passing
        // on any error — so an unrelated parse/typecheck failure can't mask a
        // regression where synthesis wrongly fires for a skipped class shape.
        addTestFromFile("Value class skipped — getter not generated",
                        errorPath + "value_class_skip_error.mt",
                        TestType::ERROR_EXPECTED,
                        "getCents");

        // Abstract classes were skipped; only a builder cannot work for one.
        addOutputVerificationTest("Getter of an abstract class",
                                  passPath + "abstract_class_getter_pass.mt");
        addOutputVerificationTest("Members of an abstract class",
                                  passPath + "abstract_class_members_pass.mt");
        addMtcRoundTripTest("Members of an abstract class (.mtc)",
                            passPath + "abstract_class_members_pass.mt");
        addTestFromFile("@Builder on an abstract class",
                        errorPath + "abstract_class_builder_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Class 'Shape' is marked with @Builder but is abstract");
        addTestFromFile("@Builder on an abstract generic class",
                        errorPath + "abstract_class_builder_generic_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Class 'Holder' is marked with @Builder but is abstract");

        addTestFromFile("Setter skips final field — no setter generated",
                        errorPath + "setter_final_skip_error.mt",
                        TestType::ERROR_EXPECTED,
                        "setX");

        addTestFromFile("@Builder on function rejected (@Target)",
                        errorPath + "builder_on_function_error.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot be applied to");

        addTestFromFile("@Setter on function rejected (@Target)",
                        errorPath + "setter_on_function_error.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot be applied to");

        // The structural-equality parent conflict reports its own error (the
        // optimizer used to lose it: "Cannot compile null AST root"). MYT-652:
        // the rule sees an imported parent too.
        addTestFromFile("Child of a parent with its own equals/hashCode must override both",
                        errorPath + "parent_equals_conflict_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Class 'Child' inherits from 'EqualsParent' which declares its own hashCode/equals");

        addTestFromFile("MYT-652 Child of an imported parent with its own equals/hashCode",
                        errorPath + "import_parent_equals_conflict_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Class 'Child' inherits from 'ImpEqualsParent' which declares its own hashCode/equals");

        // === MYT-728: generic classes and nullable fields ===
        addOutputVerificationTest("Getter of a generic class",
                                  passPath + "generic_getter_pass.mt");
        addOutputVerificationTest("MYT-728 Constructors of a generic class",
                                  passPath + "myt728_generic_constructor_pass.mt");
        addMtcRoundTripTest("MYT-728 Constructors of a generic class (.mtc)",
                            passPath + "myt728_generic_constructor_pass.mt");
        addOutputVerificationTest("MYT-728 Accessors, toString and equality of a generic class",
                                  passPath + "myt728_generic_accessors_pass.mt");
        addOutputVerificationTest("MYT-728 Equality of a generic class",
                                  passPath + "myt728_generic_equality_pass.mt");
        addOutputVerificationTest("MYT-728 Builder of a generic class",
                                  passPath + "myt728_generic_builder_pass.mt");
        addMtcRoundTripTest("MYT-728 Builder of a generic class (.mtc)",
                            passPath + "myt728_generic_builder_pass.mt");
        addOutputVerificationTest("MYT-728 Constructors take null for a nullable field",
                                  passPath + "myt728_nullable_fields_pass.mt");
        addMtcRoundTripTest("MYT-728 Constructors take null for a nullable field (.mtc)",
                            passPath + "myt728_nullable_fields_pass.mt");
        addOutputVerificationTest("MYT-728 Generic class of an imported module",
                                  passPath + "myt728_generic_import_pass.mt");
        addOutputVerificationTest("Annotated equality covers inherited state",
                                  passPath + "annotated_equality_inherited_state_pass.mt");
        addMtcRoundTripTest("Annotated equality covers inherited state (.mtc)",
                            passPath + "annotated_equality_inherited_state_pass.mt");
        addOutputVerificationTest("MYT-728 Accessors of a generic class in a hot function",
                                  passPath + "myt728_generic_hot_pass.mt");
        addTestFromFile("MYT-728 @Data on a generic child of a parent with its own equality",
                        errorPath + "myt728_generic_equality_conflict_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Class 'Child' inherits from 'Base' which declares its own hashCode/equals");
        addOutputVerificationTest("Builder setter takes null for a nullable field",
                                  passPath + "builder_null_for_nullable_field_pass.mt");
        addTestFromFile("Builder setter refuses null for a non-null field",
                        errorPath + "builder_null_for_non_null_field_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot pass nullable value to non-nullable parameter 1 of 'label'");
        addTestFromFile("MYT-728 Null for a non-null field of a generic class",
                        errorPath + "myt728_null_to_non_null_field_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot pass nullable value to non-nullable constructor parameter 1. Parameter type is 'Apple'");
        addOutputVerificationTest("Generated equality with nullable wrapper fields",
                                  passPath + "data_nullable_box_equality_pass.mt");
        addOutputVerificationTest("MYT-742 @Data on classes with many fields",
                                  passPath + "data_many_fields_pass.mt");
        addMtcRoundTripTest("MYT-742 @Data on classes with many fields (.mtc)",
                            passPath + "data_many_fields_pass.mt");

        // The constructor of @Data and a parent that needs arguments.
        addOutputVerificationTest("@Data on a child of a parent that needs arguments",
                                  passPath + "data_parent_needs_arguments_pass.mt");
        addMtcRoundTripTest("@Data on a child of a parent that needs arguments (.mtc)",
                            passPath + "data_parent_needs_arguments_pass.mt");
        addTestFromFile("Only @Data on a child of a parent that needs arguments",
                        errorPath + "data_parent_needs_arguments_error.mt",
                        TestType::ERROR_EXPECTED,
                        "data_parent_needs_arguments_error.mt:7:2: The constructor of 'Kid' needs ': super(...)'");

        addPlaceTests();
    }

    // MYT-743: generated code is where its annotation is, a member for one field
    // where that field is.
    void LombokTestSuite::addPlaceTests()
    {
        const auto refused = [this](const std::string& name, const std::string& place, const std::string& message) {
            addTestFromFile("MYT-743 Place Of An Error In Generated Code: " + name,
                            errorPath + "myt743_" + name + "_place_error.mt", TestType::ERROR_EXPECTED,
                            "myt743_" + place + ": " + message);
        };
        refused("no_args", "no_args_place_error.mt:7:2", "no matching overload for call to constructor of class 'Base'");
        refused("all_args", "all_args_place_error.mt:7:2", "no matching overload for call to constructor of class 'Base'");
        refused("getter_class", "getter_class_place_error.mt:9:16", "Cannot override final method 'getZ'");
        refused("getter_field", "getter_field_place_error.mt:10:6", "Method override return type mismatch in class 'Child'");
        refused("to_string", "to_string_place_error.mt:7:2", "Cannot override final method 'toString'");
        refused("builder", "builder_place_error.mt:2:2", "Cannot access private constructor");
        refused("data_type", "data_type_place_error.mt:4:20", "Undefined type 'Missing'. Did you forget to import it?");
        refused("imported", "imported_place.mt:9:16", "Method override return type mismatch in class 'ImportedChild'");

        addOutputVerificationTest("MYT-743 Stack Trace Of Generated Members", passPath + "myt743_generated_trace_pass.mt");
        addMtcRoundTripTest("MYT-743 Stack Trace Of Generated Members (.mtc)", passPath + "myt743_generated_trace_pass.mt");
        addInterpreterCallbackTest("MYT-743 No Missing @Override On A Generated Member", "",
                                   [](services::ScriptInterpreter& interp) {
            interp.runScript(passPath + "myt743_generated_override_pass.mt");
            if (!interp.getCompilerWarnings().empty())
                throw std::runtime_error("unexpected warning: " + interp.getCompilerWarnings().front().message);
        });
    }
}
