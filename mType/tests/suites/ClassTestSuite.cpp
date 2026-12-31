#include "ClassTestSuite.hpp"
#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "../../errors/AccessViolationException.hpp"
#include "../../services/ScriptInterpreter.hpp"

namespace tests::testSuite
{
    using namespace testFramework;

    namespace
    {
        // The number of the line marked "// here".
        int markedLine(const std::string& file)
        {
            std::ifstream in(file);
            std::string text;
            for (int line = 1; std::getline(in, text); ++line)
            {
                if (text.find("// here") != std::string::npos) return line;
            }
            throw std::runtime_error("no marked line in " + file);
        }

        // Running `file` must end with an access error on its marked line.
        void requireAccessErrorAtMark(services::ScriptInterpreter& interpreter, const std::string& file)
        {
            try
            {
                interpreter.runScript(file);
            }
            catch (const errors::AccessViolationException& error)
            {
                const int line = static_cast<int>(error.getLocation().getLine());
                if (line == markedLine(file) && error.getLocation().getFilename().find(".mt") != std::string::npos) return;
                throw std::runtime_error("access error reported at line " + std::to_string(line) + " of '" +
                                         error.getLocation().getFilename() + "', expected line " +
                                         std::to_string(markedLine(file)));
            }
            throw std::runtime_error("the access was not refused: " + file);
        }
    }

    void ClassTestSuite::setupTests()
    {
        // Basic class functionality tests
        addOutputVerificationTest("Basic Class Definition",
                        passPath + "basicClassDefinition.mt");
        addOutputVerificationTest("Class with Data Members",
                        passPath + "classWithDataMembers.mt");
        addOutputVerificationTest("Class with Methods",
                        passPath + "classWithMethods.mt");
        addOutputVerificationTest("Multiple Constructors",
                        passPath + "multipleConstructors.mt");
        addOutputVerificationTest("Default Constructor",
                        passPath + "defaultConstructor.mt");
        addOutputVerificationTest("Constructor with Parameters",
                        passPath + "constructorWithParameters.mt");

        // Static members and methods tests
        addOutputVerificationTest("Static Data Members",
                        passPath + "staticDataMembers.mt");
        addOutputVerificationTest("Static Methods",
                        passPath + "staticMethods.mt");
        addOutputVerificationTest("Static Final Members",
                        passPath + "staticFinalMembers.mt");
        addOutputVerificationTest("Static Final Interop Regression (MYT-370)",
                        passPath + "staticFinalInterop.mt");
        addOutputVerificationTest("Mixed Static and Instance",
                        passPath + "mixedStaticAndInstance.mt");

        // Member access and object lifecycle tests
        addOutputVerificationTest("Member Access",
                        passPath + "memberAccess.mt");
        addOutputVerificationTest("Method Calls",
                        passPath + "methodCalls.mt");
        addOutputVerificationTest("Chained Member Access",
                        passPath + "chainedMemberAccess.mt");
        addOutputVerificationTest("Member Assignment",
                        passPath + "memberAssignment.mt");
        addOutputVerificationTest("Compound Member Assignment",
                        passPath + "compoundMemberAssignment.mt");
        addOutputVerificationTest("Object Creation",
                        passPath + "objectCreation.mt");
        addOutputVerificationTest("Null Handling",
                        passPath + "nullHandling.mt");
        addOutputVerificationTest("Object Assignment",
                        passPath + "objectAssignment.mt");
        addOutputVerificationTest("Multiple Objects",
                        passPath + "multipleObjects.mt");

        // Complex scenarios tests
        addOutputVerificationTest("Class with All Features",
                        passPath + "classWithAllFeatures.mt");
        addOutputVerificationTest("Class in Functions",
                        passPath + "classInFunctions.mt");
        addOutputVerificationTest("Class as Parameter",
                        passPath + "classAsParameter.mt");
        addOutputVerificationTest("Class as Return Type",
                        passPath + "classAsReturnType.mt");
        addOutputVerificationTest("Returning This and Method Chaining",
                        passPath + "returningThisAndChaining.mt");
        addOutputVerificationTest("Complex Example",
                        passPath + "complexExample.mt");

        // Exception handling tests
        addOutputVerificationTest("Try-Catch-Finally with Return",
                        passPath + "tryCatchFinallyWithReturn.mt");
        addOutputVerificationTest("Exception in Finally Block",
                        passPath + "exceptionInFinally.mt");

        // Object reference edge case tests
        addOutputVerificationTest("Circular Object References",
                        passPath + "circularObjectReferences.mt");

        // === INHERITANCE AND POLYMORPHISM TESTS ===
        // These tests verify class inheritance, method overriding, and polymorphism

        addOutputVerificationTest("Basic Inheritance",
                        passPath + "basicInheritance.mt");
        addOutputVerificationTest("Method Override",
                        passPath + "methodOverride.mt");
        addOutputVerificationTest("Constructor Chaining",
                        passPath + "constructorChaining.mt");
        addOutputVerificationTest("Polymorphism",
                        passPath + "polymorphism.mt");
        addOutputVerificationTest("Deep Inheritance",
                        passPath + "deepInheritance.mt");
        addOutputVerificationTest("Generic Inheritance",
                        passPath + "genericInheritance.mt");
        addOutputVerificationTest("Method Override and Polymorphism",
                        passPath + "methodOverridePolymorphism.mt");

        // === FINAL CLASS TESTS ===
        // These tests verify final class functionality

        addOutputVerificationTest("Final Class Definition",
                        passPath + "finalClassDefinition.mt");
        addOutputVerificationTest("Final Class With Members",
                        passPath + "finalClassWithMembers.mt");
        addOutputVerificationTest("Final Generic Class",
                        passPath + "finalGenericClass.mt");

        // === FINAL METHOD TESTS ===
        // These tests verify final method functionality

        addOutputVerificationTest("Final Method Basic",
                        passPath + "finalMethodBasic.mt");
        addOutputVerificationTest("Final Method Inheritance",
                        passPath + "finalMethodInheritance.mt");
        addOutputVerificationTest("Final Method With Non-Final",
                        passPath + "finalMethodWithNonFinal.mt");
        addOutputVerificationTest("Final Method Access Modifiers",
                        passPath + "finalMethodAccessModifiers.mt");

        // === ABSTRACT CLASS TESTS ===
        // These tests verify abstract class and method functionality

        addOutputVerificationTest("Abstract Class Basic",
                        passPath + "abstract_class_basic.mt");
        addOutputVerificationTest("Abstract Class Inheritance Chain",
                        passPath + "abstract_class_inheritance_chain.mt");
        addOutputVerificationTest("Abstract Class With Concrete Methods",
                        passPath + "abstract_class_with_concrete_methods.mt");
        addOutputVerificationTest("Abstract Class Multiple Abstract Methods",
                        passPath + "abstract_class_multiple_abstract_methods.mt");
        addOutputVerificationTest("Abstract Async Method",
                        passPath + "abstract_async_method.mt");
        addOutputVerificationTest("Abstract Method Correct Signature",
                        passPath + "abstract_correct_signature.mt");

        // === NEW EDGE CASE TESTS ===
        // Advanced OOP scenarios and edge cases

        addOutputVerificationTest("Covariant Return Types",
                        passPath + "covariantReturnTypes.mt");
        addOutputVerificationTest("Deep Inheritance 8 Levels",
                        passPath + "deepInheritance8Levels.mt");
        addOutputVerificationTest("Protected Access in Subclass",
                        passPath + "protectedAccessInSubclass.mt");

        // === SUPER FIELD ACCESS TESTS ===
        // These tests verify super.field read and write operations

        addOutputVerificationTest("Super Field Read and Write",
                        passPath + "superFieldReadWrite.mt");
        addOutputVerificationTest("Super Field Inheritance Chain",
                        passPath + "superFieldInheritanceChain.mt");
        addOutputVerificationTest("Super Field With Polymorphism",
                        passPath + "superFieldWithPolymorphism.mt");
        addOutputVerificationTest("Super Field Comprehensive",
                        passPath + "superFieldComprehensive.mt");
        // MYT-212: shadowed-field static binding for super.x and parent-typed receivers.
        addOutputVerificationTest("Super Field Static Binding",
                        passPath + "superFieldStaticBinding.mt");

        // === SUPER METHOD ACCESS TESTS ===
        // These tests verify super.method() calls with access modifiers

        addOutputVerificationTest("Super Method Access",
                        passPath + "superMethodAccess.mt");

        // === CONSTRUCTOR PATTERNS TESTS ===
        // Tests for various constructor patterns and delegation

        addOutputVerificationTest("Constructor Delegation",
                        passPath + "constructorDelegation.mt");
        addOutputVerificationTest("Constructor Private Singleton",
                        passPath + "constructorPrivateSingleton.mt");
        addOutputVerificationTest("Constructor Protected",
                        passPath + "constructorProtected.mt");
        addOutputVerificationTest("Constructor Exception",
                        passPath + "constructorException.mt");
        addOutputVerificationTest("Constructor Calling Order",
                        passPath + "constructorCallingOrder.mt");
        addOutputVerificationTest("Constructor Overload Complex",
                        passPath + "constructorOverloadComplex.mt");

        // === METHOD FEATURES TESTS ===
        // Tests for method overloading, covariance, and recursion

        addOutputVerificationTest("Method Overloading Basic",
                        passPath + "methodOverloadingBasic.mt");
        addOutputVerificationTest("Method Covariant Complex",
                        passPath + "methodCovariantComplex.mt");
        addOutputVerificationTest("Method Hiding Vs Overriding",
                        passPath + "methodHidingVsOverriding.mt");
        addOutputVerificationTest("Method Early Return",
                        passPath + "methodEarlyReturn.mt");
        addOutputVerificationTest("Method Recursive Simple",
                        passPath + "methodRecursiveSimple.mt");
        addOutputVerificationTest("Method Mutual Recursion",
                        passPath + "methodMutualRecursion.mt");
        addOutputVerificationTest("Method Chain Calls",
                        passPath + "methodChainCalls.mt");
        addOutputVerificationTest("Method Static Overload",
                        passPath + "methodStaticOverload.mt");

        // === FIELD MANAGEMENT TESTS ===
        // Tests for field initialization, shadowing, and lifecycle

        addOutputVerificationTest("Field Initialization Order",
                        passPath + "fieldInitializationOrder.mt");
        addOutputVerificationTest("Field Static Init Order",
                        passPath + "fieldStaticInitOrder.mt");
        addOutputVerificationTest("Field Shadowing",
                        passPath + "fieldShadowing.mt");
        addOutputVerificationTest("Field Uninitialized Defaults",
                        passPath + "fieldUninitializedDefaults.mt");
        addOutputVerificationTest("Void vs Null Returns",
                        passPath + "voidVsNullReturns.mt");
        addOutputVerificationTest("Uninitialized Slot Edge Cases",
                        passPath + "uninitializedSlotEdgeCases.mt");
        addOutputVerificationTest("Field Final Init Timing",
                        passPath + "fieldFinalInitTiming.mt");
        addOutputVerificationTest("Field Final Mutable Ref",
                        passPath + "fieldFinalMutableRef.mt");
        addOutputVerificationTest("Field Lazy Init",
                        passPath + "fieldLazyInit.mt");

        // === TYPE OPERATIONS TESTS ===
        // Tests for type casting, instanceof, and polymorphism

        addOutputVerificationTest("Type Upcast Explicit",
                        passPath + "typeUpcastExplicit.mt");
        addOutputVerificationTest("Type Downcast Validation",
                        passPath + "typeDowncastValidation.mt");
        addOutputVerificationTest("Type Instance Of",
                        passPath + "typeInstanceOf.mt");
        addOutputVerificationTest("Type Runtime Check",
                        passPath + "typeRuntimeCheck.mt");
        addOutputVerificationTest("Type Polymorphic Array",
                        passPath + "typePolymorphicArray.mt");
        addOutputVerificationTest("Type Null Safety",
                        passPath + "typeNullSafety.mt");
        addOutputVerificationTest("Type Array Covariance",
                        passPath + "typeArrayCovariance.mt");

        // === IMPLICIT OBJECT INHERITANCE TESTS ===
        // Tests for implicit Object base class (all classes inherit toString, equals, hashCode)

        addOutputVerificationTest("Implicit Object Inheritance",
                        passPath + "implicitObjectInheritance.mt");
        addOutputVerificationTest("Object As Type",
                        passPath + "objectAsType.mt");
        addOutputVerificationTest("Object Equals Null",
                        passPath + "objectEqualsNull.mt");
        // MYT-621 (item 1), MYT-620 (item 7): default equals/hashCode over
        // box, value-object and array fields
        addOutputVerificationTest("MYT-621 Default Equals And HashCode Over Box And Array Fields",
                        passPath + "myt621DefaultEqualsBoxAndArrayFields.mt");
        addOutputVerificationTest("Value Class Object Methods",
                        passPath + "valueClassObjectMethods.mt");

        // === OBJECT LIFECYCLE TESTS ===
        // Tests for object methods and lifecycle management

        addOutputVerificationTest("Object Equals",
                        passPath + "objectEquals.mt");
        addOutputVerificationTest("Object Hash Code",
                        passPath + "objectHashCode.mt");
        addOutputVerificationTest("Object To String",
                        passPath + "objectToString.mt");
        addOutputVerificationTest("Object Clone",
                        passPath + "objectClone.mt");
        addOutputVerificationTest("Object Identity",
                        passPath + "objectIdentity.mt");
        addOutputVerificationTest("Object Resource Cleanup",
                        passPath + "objectResourceCleanup.mt");

        // === MYT-274: SYNTHESIZED hashCode / equals TESTS ===
        // Compiler-generated fast hashCode/equals replace the slow string-based
        // Object default for user classes that don't declare their own.
        addOutputVerificationTest("Synth hashCode Consistency",
                        passPath + "synthHashCodeConsistency.mt");
        addOutputVerificationTest("Synth equals Contract",
                        passPath + "synthEqualsContract.mt");
        addOutputVerificationTest("Synth equals Type Mismatch",
                        passPath + "synthEqualsTypeMismatch.mt");
        addOutputVerificationTest("Synth Inherited Fields",
                        passPath + "synthInheritedFields.mt");
        addOutputVerificationTest("Synth Value Class Untouched",
                        passPath + "synthValueClassUntouched.mt");
        addOutputVerificationTest("Synth Empty Class Uses Native",
                        passPath + "synthEmptyClassUsesNative.mt");
        addOutputVerificationTest("Synth HashMap Key",
                        passPath + "synthHashMapKey.mt");

        // === ADVANCED PATTERNS TESTS ===
        // Tests for advanced design patterns

        addOutputVerificationTest("Pattern Singleton",
                        passPath + "patternSingleton.mt");
        addOutputVerificationTest("Pattern Factory",
                        passPath + "patternFactory.mt");
        addOutputVerificationTest("Pattern Builder",
                        passPath + "patternBuilder.mt");
        addOutputVerificationTest("Pattern Immutable",
                        passPath + "patternImmutable.mt");

        // === LEXICAL SCOPING TESTS ===
        // These tests verify that mType implements proper lexical scoping

        // Method scoping tests
        addOutputVerificationTest("Method Scoping - Isolation",
                        passPath + "methodScopingPass.mt");

        // Static method and field scoping tests
        addOutputVerificationTest("Static Method and Field Scoping",
                        passPath + "staticScopingPass.mt");

        // Loop scoping tests
        addOutputVerificationTest("Loop Variable Scoping",
                        passPath + "loopScopingPass.mt");

        // Conditional scoping tests
        addOutputVerificationTest("Conditional Block Scoping",
                        passPath + "conditionalScopingPass.mt");

        // Function scoping tests
        addOutputVerificationTest("Function Lexical Scoping",
                        passPath + "functionScopingPass.mt");

        // Error tests (expected to fail)
        addTestFromFile("Synth Parent Declares Equals Child Does Not (MYT-274)",
                        errorPath + "synthParentDeclaresEqualsChildDoesNot.mt",
                        TestType::ERROR_EXPECTED,
                        "Class 'Derived' inherits from 'Base'");
        addTestFromFile("Synth Grandparent Declares Equals Child Does Not (MYT-274)",
                        errorPath + "synthGrandparentDeclaresEqualsChildDoesNot.mt",
                        TestType::ERROR_EXPECTED,
                        "Class 'Leaf' transitively inherits from 'Base'");
        addOutputVerificationTest("Subclass Without State Inherits Declared Equality (MYT-274)",
                                  passPath + "subclassInheritsDeclaredEquality.mt");
        addTestFromFile("Null Pointer Access Error",
                        errorPath + "nullPointerAccess.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Undefined Class Error",
                        errorPath + "undefinedClass.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Invalid Constructor Error",
                        errorPath + "invalidConstructor.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Access Non-Existent Member Error",
                        errorPath + "accessNonExistentMember.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Static Class Declaration Error",
                        errorPath + "staticClassDeclaration.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Class Inside Function Body Error (MYT-285)",
                        errorPath + "classInsideFunctionBody.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Static Constructor Error",
                        errorPath + "staticConstructor.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Final Constructor Error",
                        errorPath + "finalConstructor.mt",
                        TestType::ERROR_EXPECTED);
        // NOTE: finalMethod.mt removed - final methods are now supported
        addTestFromFile("Static Parameters Error",
                        errorPath + "staticParameters.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Final Parameters Error",
                        errorPath + "finalParameters.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Static Return Types Error",
                        errorPath + "staticReturnTypes.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Final Return Types Error",
                        errorPath + "finalReturnTypes.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Constructor Return Types Error",
                        errorPath + "constructorReturnTypes.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Constructor Return Types String Error",
                        errorPath + "constructorReturnTypesString.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Constructor Return Types Void Error",
                        errorPath + "constructorReturnTypesVoid.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Final Variable Reassignment Error",
                        errorPath + "finalVariableReassignment.mt",
                        TestType::ERROR_EXPECTED);

        // === LEXICAL SCOPING ERROR TESTS ===
        // These tests verify that improper scoping is correctly rejected

        addTestFromFile("Method Cross-Scoping Error",
                        errorPath + "methodScopingFail.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Static Method Instance Access Error",
                        errorPath + "staticScopingFail.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Loop Variable Out-of-Scope Error",
                        errorPath + "loopScopingFail.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Conditional Block Out-of-Scope Error",
                        errorPath + "conditionalScopingFail.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Function Cross-Scoping Error",
                        errorPath + "functionScopingFail.mt",
                        TestType::ERROR_EXPECTED);

        // === INHERITANCE ERROR TESTS ===
        // These tests verify that inheritance errors are correctly detected

        addTestFromFile("Circular Inheritance Error",
                        errorPath + "circularInheritance.mt",
                        TestType::ERROR_EXPECTED,
                        "Circular inheritance detected: B -> A (creates cycle)");
        addTestFromFile("Parent Not Found Error",
                        errorPath + "parentNotFound.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Invalid Override Error",
                        errorPath + "invalidOverride.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Missing Super Call Error",
                        errorPath + "missingSuper.mt",
                        TestType::ERROR_EXPECTED,
                        "missingSuper.mt:18:5: The constructor of 'Car' needs ': super(...)' after its parameters: "
                        "'Vehicle' has no constructor without parameters");
        addTestFromFile("Missing Super Call Of A Class Without A Constructor",
                        errorPath + "missingSuperNoConstructor.mt",
                        TestType::ERROR_EXPECTED,
                        "missingSuperNoConstructor.mt:7:16: Class 'Pet' needs a constructor with ': super(...)': "
                        "'Animal' has no constructor without parameters");
        addTestFromFile("Missing Super Call With A Generic Parent",
                        errorPath + "missingSuperGenericParent.mt",
                        TestType::ERROR_EXPECTED,
                        "missingSuperGenericParent.mt:12:12: The constructor of 'Box' needs ': super(...)'");
        addTestFromFile("Missing Super Call Of An Exception Class",
                        errorPath + "missingSuperException.mt",
                        TestType::ERROR_EXPECTED,
                        "missingSuperException.mt:10:12: The constructor of 'DiskException' needs ': super(...)'");
        addTestFromFile("Super Call Beside This",
                        errorPath + "superBesideThis.mt",
                        TestType::ERROR_EXPECTED,
                        "superBesideThis.mt:7:12: The constructor of 'Kid' starts with 'this(...)', "
                        "which runs the one of 'Base': remove ': super(...)'");
        addOutputVerificationTest("Parents Created Without Arguments", passPath + "implicitSuperParents.mt");
        addMtcRoundTripTest("Parents Created Without Arguments (.mtc)", passPath + "implicitSuperParents.mt");
        addOutputVerificationTest("This Call Runs The Parent Once", passPath + "thisRunsParentOnce.mt");
        addMtcRoundTripTest("This Call Runs The Parent Once (.mtc)", passPath + "thisRunsParentOnce.mt");
        addTestFromFile("Invalid Super Placement Error",
                        errorPath + "invalidSuper.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Multiple Inheritance Error",
                        errorPath + "multipleInheritance.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("super syntax",
                        errorPath + "superSyntax.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Class Extends Interface Error",
                        errorPath + "classExtendsInterface.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Extends Final Class Error",
                        errorPath + "extendsFinalClass.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Extends Final Generic Class Error",
                        errorPath + "extendsFinalGenericClass.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("duplicate catch test",
                        errorPath + "duplicate_catch_test.mt",
                        TestType::ERROR_EXPECTED);

        // === ABSTRACT CLASS ERROR TESTS ===
        // These tests verify that abstract class errors are correctly detected

        addTestFromFile("Abstract Class Cannot Instantiate Error",
                        errorPath + "abstract_class_cannot_instantiate.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Abstract Method Not Implemented Error",
                        errorPath + "abstract_method_not_implemented.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Abstract And Final Conflict Error",
                        errorPath + "abstract_and_final_conflict.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Abstract Static Method Error",
                        errorPath + "abstract_static_method.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Abstract Method With Body Error",
                        errorPath + "abstract_method_with_body.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Abstract Method Wrong Signature Error",
                        errorPath + "abstract_wrong_signature.mt",
                        TestType::ERROR_EXPECTED);

        // === NEW EDGE CASE ERROR TESTS ===
        // Advanced OOP error scenarios

        addTestFromFile("Access Modifier Narrowing Error",
                        errorPath + "accessModifierNarrowing.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Static Calls Instance Error",
                        errorPath + "staticCallsInstanceError.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Private Field Child Access Error",
                        errorPath + "privateFieldChildAccess.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Abstract Method In Concrete Class Error",
                        errorPath + "abstractMethodInConcrete.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Abstract Generic Method Error",
                        errorPath + "abstractGenericMethod.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Static Method Hiding Error",
                        errorPath + "staticMethodHiding.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Final Method Override Error",
                        errorPath + "finalMethodOverrideError.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Final Abstract Conflict Error",
                        errorPath + "finalAbstractConflict.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Final Method Override Protected Error",
                        errorPath + "finalMethodOverrideProtected.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Final Method Override In Grandchild Error",
                        errorPath + "finalMethodOverrideInGrandchild.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Protected Interface Method Error",
                        errorPath + "protectedInterfaceMethod.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Super Constructor Wrong Args Error",
                        errorPath + "superConstructorWrongArgs.mt",
                        TestType::ERROR_EXPECTED);
        // Note: super.field when parent is Object resolves to own field (pre-existing runtime behavior)
        // superFieldNoParent is not an error case in the current runtime
        addTestFromFile("Super Field Private Access Error",
                        errorPath + "superFieldPrivate.mt",
                        TestType::ERROR_EXPECTED);
        // Note: super.field = x when parent is Object resolves to own field (pre-existing runtime behavior)
        // superFieldAssignNoParent is not an error case in the current runtime
        addTestFromFile("Super Method Private Access Error",
                        errorPath + "superMethodPrivate.mt",
                        TestType::ERROR_EXPECTED);

        // === SUPER IN STATIC CONTEXT ERROR TESTS ===
        // These tests verify that super cannot be used in static contexts

        addTestFromFile("Super In Static Method Error",
                        errorPath + "superInStaticMethod.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Super In Static Initializer Error",
                        errorPath + "superInStaticInitializer.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Super Static Method Call Error",
                        errorPath + "superStaticMethodCall.mt",
                        TestType::ERROR_EXPECTED);

        // === PRIVATE ACCESS VIA INHERITANCE ERROR TESTS ===
        // These tests verify that private members cannot be accessed from child classes

        addTestFromFile("Private Method Direct Access Error",
                        errorPath + "privateMethodDirectAccess.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Private Field Direct Access Error",
                        errorPath + "privateFieldDirectAccess.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Private Static Method Inheritance Error",
                        errorPath + "privateStaticMethodInheritance.mt",
                        TestType::ERROR_EXPECTED);

        // === VALUE CLASS TESTS ===
        // These tests verify value class functionality

        addOutputVerificationTest("Value Class Basic",
                        passPath + "valueClassBasic.mt");
        addOutputVerificationTest("Value Class Methods",
                        passPath + "valueClassMethods.mt");
        addOutputVerificationTest("Value Class Copy Semantics",
                        passPath + "valueClassCopySemantics.mt");
        addOutputVerificationTest("Value Class Structural Equality",
                        passPath + "valueClassEquality.mt");
        // MYT-570 (bug 1): equals on a value class without its own equals
        // compares fields, like ==; it was always false, and threw once compiled.
        addOutputVerificationTest("MYT-570 Value Class Default Equals",
                        passPath + "valueClassDefaultEquals.mt");
        // MYT-570: the native Object methods in JIT-compiled code (they threw
        // "has no bytecode" there).
        addOutputVerificationTest("MYT-570 Object Methods Without Bytecode HotLoop",
                        passPath + "objectNativeMethodsHot.mt");
        addOutputVerificationTest("Value Class Implements Interface",
                        passPath + "valueClassImplements.mt");
        addOutputVerificationTest("Value Class Nested",
                        passPath + "valueClassNested.mt");
        addOutputVerificationTest("Value Class Boxing Primitives",
                        passPath + "valueClassBoxing.mt");
        addOutputVerificationTest("Value Class JIT Performance",
                        passPath + "valueClassJitPerformance.mt");
        addOutputVerificationTest("Value Class JIT Field Access",
                        passPath + "valueClassJitFieldAccess.mt");
        addOutputVerificationTest("getFieldTypedNonThisAccess",
                        passPath + "getFieldTypedNonThisAccess.mt");
        addOutputVerificationTest("JIT Benchmark",
                        passPath + "jitBenchmark.mt");
        addOutputVerificationTest("JIT Float Arithmetic",
                        passPath + "jitFloatArithmetic.mt");
        addOutputVerificationTest("JIT Array Operations",
                        passPath + "jitArrayOps.mt");
        limitLastTest(TestDeadline::kLongLimit);  // 18 s with --no-jit
        addOutputVerificationTest("JIT Object Operations",
                        passPath + "jitObjectOps.mt");
        addOutputVerificationTest("JIT Type Feedback Arithmetic",
                        passPath + "jitTypeFeedbackArithmetic.mt");
        addOutputVerificationTest("JIT IC Specialization",
                        passPath + "jitICSpecialization.mt");
        addOutputVerificationTest("JIT Nested Loop OSR",
                        passPath + "jitNestedLoop.mt");

        // === NESTED TYPE VALIDATION TESTS ===
        // These tests verify that nested classes and interfaces are properly rejected

        addTestFromFile("Nested Class in Class Error",
                        "mType/tests/testFiles/error/error/nestedClassInClass.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Nested Interface in Class Error",
                        "mType/tests/testFiles/error/error/nestedInterfaceInClass.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Nested Class in Interface Error",
                        "mType/tests/testFiles/error/error/nestedClassInInterface.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Nested Interface in Interface Error",
                        "mType/tests/testFiles/error/error/nestedInterfaceInInterface.mt",
                        TestType::ERROR_EXPECTED);

        // === CONSTRUCTOR PATTERNS ERROR TESTS ===
        addTestFromFile("Constructor Same Name Method",
                        errorPath + "constructorSameNameMethod.mt",
                        TestType::ERROR_EXPECTED);

        // === METHOD FEATURES ERROR TESTS ===
        addTestFromFile("Method Ambiguous Overload",
                        errorPath + "methodAmbiguousOverload.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Method Overload Return Type",
                        errorPath + "methodOverloadReturnType.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Method Missing Return Statement",
                        errorPath + "missingReturn.mt",
                        TestType::ERROR_EXPECTED);

        // === FIELD MANAGEMENT ERROR TESTS ===
        addTestFromFile("Field Circular Dependency (Static)",
                        errorPath + "fieldCircularDependency.mt",
                        TestType::ERROR_EXPECTED,
                        "fieldCircularDependency.mt:5:48: Circular static field initialization detected: "
                        "CircularA -> CircularB -> CircularA");
        addTestFromFile("Field Circular Dependency (Instance)",
                        errorPath + "fieldCircularDependencyInstance.mt",
                        TestType::ERROR_EXPECTED,
                        "fieldCircularDependencyInstance.mt:5:41: Circular instance field initialization detected: "
                        "CircularA -> CircularB -> CircularA");

        // === TYPE OPERATIONS ERROR TESTS ===
        addTestFromFile("Type Invalid Cast",
                        errorPath + "typeInvalidCast.mt",
                        TestType::ERROR_EXPECTED);

        // === VALUE CLASS ERROR TESTS ===
        // These tests verify that value class constraints are enforced

        addTestFromFile("Value Abstract Conflict Error",
                        errorPath + "value_abstract_conflict.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Value Class Extends Error",
                        errorPath + "value_extends_error.mt",
                        TestType::ERROR_EXPECTED);

        // === MYT-42: Object.getClass() polymorphism + error ===
        addOutputVerificationTest("Get Class Polymorphism",
                        passPath + "getClassPolymorphism.mt");
        addTestFromFile("Get Class On Null Error",
                        errorPath + "getClassOnNull.mt",
                        TestType::ERROR_EXPECTED);
        // === MYT-547: getClass() is built in and final ===
        // MYT-718: an error only where no library is found; getClassWithoutReflectLib.mt
        // is checked in ReflectionTestSuite_Myt718.cpp.
        addTestFromFile("MYT-547 getClass Override Final",
                        errorPath + "getClassOverrideFinal.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot override final method 'getClass' from class 'Object' in class 'Sneaky'");

        // === EDGE CASE TESTS - empty class / shadowing / static in abstract ===
        addOutputVerificationTest("Empty Class Definition",
                        passPath + "emptyClassDefinition.mt");
        addOutputVerificationTest("Field Shadowing Parent",
                        passPath + "fieldShadowingParent.mt");
        addOutputVerificationTest("Static Field In Abstract Class",
                        passPath + "staticFieldInAbstractClass.mt");

        // === MYT-565: capability probes for the collections/Stream design (spike) ===
        // Probe 3: field inherited from a GENERIC parent, by bare name (MYT-498).
        // Backs the MYT-573 rule "abstract bases declare no fields". The
        // `this.field` half is covered by genericInheritance.mt above.
        // tripwires flipped by MYT-498: the read prints 3 (it was "Variable
        // 'baseCount' is not defined"), the write prints 99 / 99 (it declared
        // a local: 99 / 3). More cases: GenericsTestSuite registerMyt498Tests.
        addOutputVerificationTest("MYT-565 Probe 3 Inherited Generic Field Bare Read",
                        passPath + "probeInheritedFieldRead.mt");
        addOutputVerificationTest("MYT-565 Probe 3w Inherited Generic Field Bare Write",
                        passPath + "probeInheritedFieldWriteBare.mt");

        // === MYT-608: statics bind to the declaring class; unqualified calls ===
        addOutputVerificationTest("MYT-608 Static Methods And Fields Through A Subclass",
                        passPath + "myt608StaticViaSubclass.mt");
        addTestFromFile("MYT-608 Unqualified Static Call Arguments Are Checked",
                        errorPath + "myt608UnqualifiedStaticArgMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'S::f' parameter 1 expects int but got string");

        // === MYT-610: the trivial-constructor fast path matches the constructor's bytecode ===
        addOutputVerificationTest("MYT-610 Trivial Constructor Binds Same-Named Parameters",
                        passPath + "myt610TrivialCtorAutoBind.mt");
        addOutputVerificationTest("MYT-610 Implicit Super Runs The Parent Constructor",
                        passPath + "myt610TrivialCtorImplicitSuper.mt");
        addOutputVerificationTest("MYT-610 Literal Field Initializers Run",
                        passPath + "myt610TrivialCtorLiteralInitializer.mt");
        addOutputVerificationTest("MYT-610 Non-Literal Field Initializers Run Per Instance",
                        passPath + "myt610TrivialCtorNonLiteralInitializer.mt");
        addOutputVerificationTest("MYT-610 Int Argument Widens Into A Float Field",
                        passPath + "myt610TrivialCtorIntToFloatField.mt");
        addOutputVerificationTest("MYT-610 Empty Parent Constructors Keep The Fast Path",
                        passPath + "myt610TrivialCtorEmptyParentChain.mt");
        addOutputVerificationTest("MYT-610 JIT Field Read Off A Temporary Object",
                        passPath + "myt610JitFieldReadOffTemporary.mt");

        // === MYT-612: a field store on a value object is written back (C# struct rule) ===
        addOutputVerificationTest("MYT-612 Value Field Store Writes The Copy Back",
                        passPath + "myt612ValueFieldWriteBack.mt");
        addTestFromFile("MYT-612 Field Of A Value-Class Temporary",
                        errorPath + "myt612ValueFieldOfTemporary.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot modify a field of a value-class temporary");
        addTestFromFile("MYT-612 Field Of A Final Value-Class Variable",
                        errorPath + "myt612ValueFieldOfFinal.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot modify a field of final variable 'p'");
        addOutputVerificationTest("MYT-747 Field Of A Field Of A Value-Class Array Element",
                        passPath + "myt612ValueFieldOfElementField.mt");
        addMtcRoundTripTest("MYT-747 Field Of A Field Of A Value-Class Array Element (.mtc)",
                        passPath + "myt612ValueFieldOfElementField.mt");

        // === MYT-631: a method that changes `this` is written back too (MYT-613 item 2) ===
        addOutputVerificationTest("MYT-631 Value Method Call Writes The Changed Value Back",
                        passPath + "myt631ValueMethodWriteBack.mt");
        addOutputVerificationTest("MYT-631 Value Method Write-Back In Hot Code",
                        passPath + "myt631ValueMethodWriteBackHot.mt");
        addTestFromFile("MYT-631 Changing Method On A Final Value-Class Variable",
                        errorPath + "myt631MutatingCallOnFinalVariable.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot call 'bump' on final variable 'c'");
        addTestFromFile("MYT-631 Changing Method Through A Final Value-Class Variable",
                        errorPath + "myt631MutatingCallThroughFinalVariable.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot call 'bump' on final variable 'w'");
        addTestFromFile("MYT-631 Changing Method On A Final Value-Class Field",
                        errorPath + "myt631MutatingCallOnFinalField.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot call 'bump' on final field 'kept'");
        addTestFromFile("MYT-631 Field Store Through A Final Value-Class Field",
                        errorPath + "myt631FieldStoreThroughFinalField.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot modify a field of final field 'fixed'");

        // === MYT-632: a final field is stored only by its class's constructors ===
        // The inline-cache store path of both tiers used to skip the final
        // check, so `b.count = 5` went through unless --no-jit. A store
        // outside a constructor of the declaring class is now a compile
        // error; the run-time check stays as the backstop on every route.
        addOutputVerificationTest("MYT-632 Final Fields Assigned In Constructors",
                        passPath + "myt632FinalFieldsAssignedInConstructor.mt");
        addTestFromFile("MYT-632 Final Field Store Outside A Constructor",
                        errorPath + "myt632FinalFieldStoreOutsideConstructor.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign to final field 'count' of class 'Box' outside a constructor of 'Box'");
        addTestFromFile("MYT-632 Final Object Field Store In A Function",
                        errorPath + "myt632FinalObjectFieldStoreInFunction.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign to final field 'fixed' of class 'Holder' outside a constructor of 'Holder'");
        addTestFromFile("MYT-632 Final Field Increment In A Method",
                        errorPath + "myt632FinalFieldIncrementInMethod.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign to final field 'c' of class 'Tally' outside a constructor of 'Tally'");
        addTestFromFile("MYT-632 Final Field Bare-Name Increment In A Method",
                        errorPath + "myt632FinalFieldBareIncrementInMethod.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign to final field 'c' of class 'Tally' outside a constructor of 'Tally'");
        addTestFromFile("MYT-632 Final Field Of Another Object In A Constructor",
                        errorPath + "myt632FinalFieldOfAnotherObject.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign to final field 'c' of class 'Pair' of another object");
        addTestFromFile("MYT-632 Parent's Final Field In A Child Constructor",
                        errorPath + "myt632FinalParentFieldInChildConstructor.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign to final field 'c' of class 'Base' outside a constructor of 'Base'");
        addTestFromFile("MYT-632 Final Field In A Constructor's Lambda",
                        errorPath + "myt632FinalFieldInConstructorLambda.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign to final field 'c' of class 'Lam' outside a constructor of 'Lam'");
        addTestFromFile("MYT-632 Final Field Through super",
                        errorPath + "myt632FinalFieldThroughSuper.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign to final field 'c' of class 'Base' outside a constructor of 'Base'");
        addTestFromFile("MYT-632 Final Field Of An Array Element",
                        errorPath + "myt632FinalFieldOfArrayElement.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign to final field 'count' of class 'Box' outside a constructor of 'Box'");
        addTestFromFile("MYT-632 Second Final Store After The Constructor Is Hot",
                        errorPath + "myt632FinalFieldSecondStoreHot.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign to final field 'c'");

        // === MYT-650: native Object methods behind the method-key index ===
        // hashCode/toString/equals of a class without them run natively once
        // the bytecode lookup misses; that lookup no longer scans every
        // function. The answers (and lib/Object.mt's bodies when imported)
        // are unchanged in both tiers.
        addOutputVerificationTest("MYT-650 Native Object Methods Answer As Before",
                        passPath + "myt650NativeObjectMethods.mt");
        addOutputVerificationTest("MYT-650 lib/Object.mt Bodies Still Win When Imported",
                        passPath + "myt650ObjectLibImported.mt");

        // === MYT-718: a bare call names an inherited method, as `this.m()` ===
        // It was "Function 'm' not found", or called a free function `m`.
        for (const auto& [name, fixture] : std::initializer_list<std::pair<const char*, const char*>>{
                 {"MYT-718 Bare Calls Of Inherited Methods", "myt718BareInheritedCalls.mt"},
                 {"MYT-718 Bare Calls Of A Generic Parent's Methods", "myt718BareGenericParentCalls.mt"},
                 {"MYT-718 Bare toString, hashCode And equals", "myt718BareObjectMethods.mt"},
                 {"MYT-718 Bare Calls In Lambdas", "myt718BareCallsInLambdas.mt"},
                 {"MYT-718 Bare Own Calls Have Their Return Type", "myt718BareOwnCallTypes.mt"},
                 {"MYT-718 Bare Inherited Call In A Hot Loop", "myt718BareInheritedHotLoop.mt"}})
        {
            addOutputVerificationTest(name, passPath + fixture);
            addMtcRoundTripTest(std::string(name) + " (.mtc)", passPath + fixture);
        }
        addTestFromFile("MYT-718 Bare Inherited Call In A Static Method",
                        errorPath + "myt718BareInheritedInStatic.mt",
                        TestType::ERROR_EXPECTED, "Function 'step' not found");
        addTestFromFile("MYT-718 Bare toString In A Static Method",
                        errorPath + "myt718BareObjectMethodInStatic.mt",
                        TestType::ERROR_EXPECTED, "Function 'toString' not found");
        addTestFromFile("MYT-718 Bare Call Of The Parent's Private Method",
                        errorPath + "myt718BarePrivateParentMethod.mt",
                        TestType::ERROR_EXPECTED, "Function 'secret' not found");
        addTestFromFile("MYT-718 Bare Inherited Call Checks Its Arguments",
                        errorPath + "myt718BareInheritedArgumentType.mt",
                        TestType::ERROR_EXPECTED, "Method 'greet' parameter 1 expects string but got int");
        addTestFromFile("MYT-718 Bare Inherited Call Has Its Return Type",
                        errorPath + "myt718BareInheritedReturnType.mt",
                        TestType::ERROR_EXPECTED, "cannot assign string to int");
        addTestFromFile("MYT-718 Bare Own Call Has Its Return Type",
                        errorPath + "myt718BareOwnReturnType.mt",
                        TestType::ERROR_EXPECTED, "cannot assign string to int");
        addTestFromFile("MYT-718 Bare Own Call Returned As Another Type",
                        errorPath + "myt718BareOwnReturned.mt",
                        TestType::ERROR_EXPECTED, "Return type mismatch: expected int but got string");
        addTestFromFile("MYT-718 Bare Own Call As An Argument",
                        errorPath + "myt718BareOwnArgument.mt",
                        TestType::ERROR_EXPECTED, "Method 'twice' parameter 1 expects int but got string");
        addTestFromFile("MYT-718 Bare Own Call May Return Null",
                        errorPath + "myt718BareOwnNullable.mt",
                        TestType::ERROR_EXPECTED, "Cannot assign nullable value to non-nullable type 'Node'");
        addTestFromFile("MYT-718 Bare Inherited Void Call As A Value",
                        errorPath + "myt718BareInheritedVoidValue.mt",
                        TestType::ERROR_EXPECTED, "Cannot use the result of 'log()' as a value");

        // === MYT-726: equality covers inherited fields; super.m() finds it ===
        for (const char* fixture : {"myt726InheritedFieldEquality", "myt726ShadowedFieldEquality",
                                    "myt726SkippedChildEquality", "myt726CyclicEquality", "myt726SuperMethods",
                                    "myt726SuperObjectLibImported"})
        {
            addOutputVerificationTest(std::string("MYT-726 ") + fixture, passPath + fixture + ".mt");
            addMtcRoundTripTest(std::string("MYT-726 ") + fixture + " (.mtc)", passPath + fixture + ".mt");
        }
        addOutputVerificationTest("Generated Equals Is Symmetric", passPath + "generatedEqualsSymmetric.mt");
        addMtcRoundTripTest("Generated Equals Is Symmetric (.mtc)", passPath + "generatedEqualsSymmetric.mt");
        addOutputVerificationTest("MYT-726 Inherited Equality In Hot Code", passPath + "myt726EqualityHot.mt");
        // === One field per name in a class ===
        const auto duplicateField = [this](const std::string& fixture, const std::string& place, const std::string& name) {
            addTestFromFile("Two Fields Of One Name: " + fixture, errorPath + fixture + ".mt", TestType::ERROR_EXPECTED,
                            fixture + ".mt:" + place + ": Duplicate field declaration: '" + name + "' has already been declared as a field at ");
        };
        duplicateField("duplicateField", "7:19", "size");
        duplicateField("duplicateFieldStaticAndInstance", "5:17", "count");
        duplicateField("duplicateFieldConstant", "4:29", "max");
        addOutputVerificationTest("A Field Named Like A Method Or A Parent's Field", passPath + "sameNameAsAField.mt");

        // === A redeclared field: each class reads and writes its own slot ===
        for (const char* fixture : {"redeclaredFieldSlots", "redeclaredFieldKinds", "redeclaredFieldSlotsHot"})
        {
            addOutputVerificationTest(fixture, passPath + fixture + ".mt");
            addMtcRoundTripTest(std::string(fixture) + " (.mtc)", passPath + fixture + ".mt");
        }
        addTestFromFile("MYT-726 super Method No Ancestor Has",
                        errorPath + "myt726SuperMethodMissing.mt",
                        TestType::ERROR_EXPECTED,
                        "Instance method 'nope' not found in class 'Top'");
        // === MYT-722: a method call on a primitive static or bare field ===
        addOutputVerificationTest("MYT-722 Method Call On A Static Primitive Field",
                        passPath + "myt722StaticFieldReceiver.mt");
        addOutputVerificationTest("MYT-722 Method Call On A Bare Primitive Field",
                        passPath + "myt722BareFieldReceiver.mt");
        addOutputVerificationTest("MYT-722 Method Call On A Static Primitive Field, Hot",
                        passPath + "myt722StaticFieldReceiverHot.mt");
        addTestFromFile("MYT-722 Call On A Bare Static Field Is Checked",
                        errorPath + "myt722BareStaticWrongArg.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'add' parameter 1 expects int but got string");
        addTestFromFile("MYT-722 Unknown Method On A Static Primitive Field",
                        errorPath + "myt722StaticFieldNoSuchMethod.mt",
                        TestType::ERROR_EXPECTED,
                        "Instance method 'nope' not found in class 'String'");

        // === A static field holding an instance of its own class ===
        addOutputVerificationTest("Static Field Of Its Own Class",
                        passPath + "staticSingletonField.mt");
        addMtcRoundTripTest("Static Field Of Its Own Class (.mtc)",
                        passPath + "staticSingletonField.mt");
        addTestFromFile("Instance Field Of Its Own Class Is Still Circular",
                        errorPath + "staticSingletonInstanceCycle.mt",
                        TestType::ERROR_EXPECTED,
                        "staticSingletonInstanceCycle.mt:5:40: Circular instance field initialization detected: Endless -> Endless");

        // === A one-letter class name is a class, not a type parameter ===
        addOutputVerificationTest("One-Letter Class Names",
                        passPath + "oneLetterClassNames.mt");
        addTestFromFile("Unknown Method On A One-Letter Class",
                        errorPath + "unknownMethodOneLetterClass.mt",
                        TestType::ERROR_EXPECTED,
                        "Instance method 'nope' not found in class 'A'");
        addTestFromFile("Unknown Static Method On A One-Letter Class",
                        errorPath + "unknownStaticMethodOneLetterClass.mt",
                        TestType::ERROR_EXPECTED,
                        "Static method 'nope' not found in class 'A'");

        // === Object's methods take their own number of arguments ===
        addOutputVerificationTest("Overloads Of Object's Methods With Other Arities",
                        passPath + "objectMethodOwnArity.mt");
        addTestFromFile("Object equals() Without An Argument On A Class",
                        errorPath + "objectMethodArityEquals.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'equals' expects 1 parameter(s) but got 0");
        addTestFromFile("Object toString() With An Argument On A Class",
                        errorPath + "objectMethodArityToString.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'toString' expects 0 parameter(s) but got 1");
        addTestFromFile("Object hashCode() With An Argument On A Class",
                        errorPath + "objectMethodArityHashCode.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'hashCode' expects 0 parameter(s) but got 1");
        addTestFromFile("Object equals() Without An Argument On A Type Parameter",
                        errorPath + "objectMethodArityTypeParameter.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'equals' expects 1 parameter(s) but got 0");

        // === Access and final checks on a field of an array element ===
        addOutputVerificationTest("Element Field Access Inside The Class And A Subclass",
                        passPath + "elementFieldAccess.mt");
        addMtcRoundTripTest("Element Field Access Inside The Class And A Subclass (.mtc)",
                        passPath + "elementFieldAccess.mt");
        addOutputVerificationTest("Element Field Holding The Element's Array",
                        passPath + "elementFieldHoldsArray.mt");
        for (const auto& [fixture, message] : std::initializer_list<std::pair<const char*, const char*>>{
                 {"elementFieldPrivateRead", "Cannot access private field 'p' of class 'Box' from global scope"},
                 {"elementFieldPrivateWrite", "Cannot access private field 'p' of class 'Box' from global scope"},
                 {"elementFieldPrivateFromOtherClass", "Cannot access private field 'p' of class 'Box' from class 'Thief'"},
                 {"elementFieldProtectedRead", "Cannot access protected field 'q' of class 'Box' from global scope"},
                 {"elementFieldProtectedWrite", "Cannot access protected field 'q' of class 'Box' from global scope"},
                 {"elementFieldPrivateMultiDim", "Cannot access private field 'p' of class 'Box' from global scope"},
                 {"elementFieldPrivateReadHot", "Cannot access private field 'p' of class 'Box' from global scope"},
                 {"elementFieldPrivateWriteHot", "Cannot access private field 'p' of class 'Box' from global scope"},
                 {"elementFieldFinalGeneric", "Cannot assign to final field 'f'"},
                 {"elementFieldFinalGenericHot", "Cannot assign to final field 'f'"},
                 {"elementFieldValueClassPrivate", "Cannot access private field 'p' of class 'Pair' from global scope"},
                 {"elementFieldValueClassPrivateWriteHot", "Cannot access private field 'p' of class 'Pair' from global scope"},
                 {"elementFieldValueClassFinalGeneric", "Cannot assign to final field 'f'"},
                 {"valueFieldPrivateReadHot", "Cannot access private field 'p' of class 'Pair' from global scope"},
                 {"valueFieldPrivateWriteHot", "Cannot access private field 'p' of class 'Pair' from global scope"},
                 {"valueFieldFinalGeneric", "Cannot assign to final field 'f'"},
                 {"globalPrivateFieldWrite", "Cannot access private field 'p' of class 'Box' from global scope"},
                 {"globalPrivateStaticFieldWrite", "Cannot access private field 'count' of class 'Counter' from global scope"},
             })
        {
            addTestFromFile(std::string("Field Access Refused: ") + fixture,
                            errorPath + fixture + ".mt", TestType::ERROR_EXPECTED, message);
        }

        addTestFromFile("Unknown Method Through super",
                        errorPath + "unknownSuperMethod.mt",
                        TestType::ERROR_EXPECTED,
                        "Instance method 'nope' not found in class 'Base'");
        addTestFromFile("Object equals() Without An Argument Through super",
                        errorPath + "objectMethodAritySuper.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'equals' expects 1 parameter(s) but got 0");

        // === A call on a primitive is checked against its box class ===
        addOutputVerificationTest("Box Methods On Primitives",
                        passPath + "primitiveReceiverBoxMethods.mt");
        addMtcRoundTripTest("Box Methods On Primitives (.mtc)",
                        passPath + "primitiveReceiverBoxMethods.mt");
        addTestFromFile("Unknown Method On A Primitive",
                        errorPath + "primitiveUnknownMethod.mt",
                        TestType::ERROR_EXPECTED,
                        "Instance method 'nope' not found in class 'Int'");
        addTestFromFile("Unknown Method On A String Literal",
                        errorPath + "primitiveLiteralUnknownMethod.mt",
                        TestType::ERROR_EXPECTED,
                        "Instance method 'size' not found in class 'String'");
        addTestFromFile("Wrong Argument To A Box Method On A Primitive",
                        errorPath + "primitiveMethodArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'compareTo' parameter 1 expects Int but got string");
        addTestFromFile("Argument Count Of A Box Method On A Primitive",
                        errorPath + "primitiveMethodArity.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'indexOf' expects 1 parameter(s) but got 0");
        addTestFromFile("Own equals() Without An Argument",
                        errorPath + "ownEqualsWithoutArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "no matching overload for call to 'Point::equals'");

        // === A static method may not hide an inherited instance method, nor the reverse ===
        addOutputVerificationTest("Static Method Beside An Instance Method",
                        passPath + "staticBesideInstance.mt");
        addTestFromFile("Static Method Over An Instance Method",
                        errorPath + "staticOverInstance.mt",
                        TestType::ERROR_EXPECTED,
                        "Static method 'm' in class 'Sub' cannot replace the instance method of 'Base'");
        addTestFromFile("Instance Method Over A Static Method",
                        errorPath + "instanceOverStatic.mt",
                        TestType::ERROR_EXPECTED,
                        "Instance method 'm' in class 'Sub' cannot replace the static method of 'Base'");
        addTestFromFile("Static Method Over A Generic Instance Method",
                        errorPath + "staticOverGenericInstance.mt",
                        TestType::ERROR_EXPECTED,
                        "Static method 'put' in class 'Apples' cannot replace the instance method of 'Shelf'");
        addTestFromFile("Static toString()",
                        errorPath + "staticToString.mt",
                        TestType::ERROR_EXPECTED,
                        "Static method 'toString' in class 'Label' cannot replace the instance method of 'Object'");

        addOutputVerificationTest("Lambda In An Inherited Method",
                        passPath + "lambdaInInheritedMethod.mt");
        addOutputVerificationTest("Super Call Of A Grandparent Method",
                        passPath + "superMethodOfGrandparent.mt");
        addOutputVerificationTest("Null Field In Content Equality When Hot",
                        passPath + "nullFieldContentEqualityHot.mt");
        addOutputVerificationTest("String Method On A Plain String When Hot",
                        passPath + "stringReceiverEqualsHot.mt");
        addOutputVerificationTest("Equals Overload Runs For Its Own Type Only",
                        passPath + "equalsOverloadArgument.mt");
        addOutputVerificationTest("Generated Equality With Values That Are No Objects",
                        passPath + "generatedEqualsOtherKinds.mt");
        // === A generated equals() given a value object, an array or a lambda ===
        addOutputVerificationTest("Structural equals() Against Other Kinds",
                        passPath + "structuralEqualsOtherKinds.mt");

        // === A field that the receiver's type does not have ===
        addTestFromFile("Unknown Field Read",
                        errorPath + "unknownFieldRead.mt",
                        TestType::ERROR_EXPECTED,
                        "Field 'nope' not found on class 'Child'");
        addTestFromFile("Unknown Field Write",
                        errorPath + "unknownFieldWrite.mt",
                        TestType::ERROR_EXPECTED,
                        "Field 'nope' not found on class 'Child'");
        addTestFromFile("Unknown Field Increment",
                        errorPath + "unknownFieldIncrement.mt",
                        TestType::ERROR_EXPECTED,
                        "Field 'nope' not found on class 'Child'");
        addTestFromFile("Unknown Field Of An Array Element",
                        errorPath + "unknownFieldOfElement.mt",
                        TestType::ERROR_EXPECTED,
                        "Field 'nope' not found on class 'Child'");
        addTestFromFile("Unknown Field Of An Array",
                        errorPath + "unknownFieldOfArray.mt",
                        TestType::ERROR_EXPECTED,
                        "Field 'count' not found on class 'Child[]'");
        addTestFromFile("Unknown Field Through super",
                        errorPath + "unknownFieldThroughSuper.mt",
                        TestType::ERROR_EXPECTED,
                        "Field 'nope' not found on class 'Child'");
        addTestFromFile("Unknown Static Field",
                        errorPath + "unknownStaticField.mt",
                        TestType::ERROR_EXPECTED,
                        "Field 'nope' not found on class 'Child'");
        addTestFromFile("Field Of A Subclass On Object",
                        errorPath + "unknownFieldOnObject.mt",
                        TestType::ERROR_EXPECTED,
                        "Field 'count' not found on class 'Object'");
        addTestFromFile("Field Of A Class On Its Interface",
                        errorPath + "unknownFieldOnInterface.mt",
                        TestType::ERROR_EXPECTED,
                        "Field 'count' not found: 'Named' is an interface, which has no fields");
        addTestFromFile("Unknown Field On A Type Parameter",
                        errorPath + "unknownFieldOnTypeParameter.mt",
                        TestType::ERROR_EXPECTED,
                        "Field 'count' not found on type parameter 'T' (bound: Named)");
        addTestFromFile("Unknown Field On A Primitive",
                        errorPath + "unknownFieldOnPrimitive.mt",
                        TestType::ERROR_EXPECTED,
                        "Field 'length' not found on class 'String'");
        addOutputVerificationTest("Field Through Every Kind Of Receiver",
                        passPath + "knownFieldReceivers.mt");

        // === MYT-742: parents declared after their children, many fields ===
        addTestFromFile("MYT-742 Abstract Method Of A Grandparent Declared Later",
                        errorPath + "abstractFromLaterGrandparent.mt",
                        TestType::ERROR_EXPECTED,
                        "abstractFromLaterGrandparent.mt:3:7: Concrete class 'X' must implement all abstract methods: g");
        addOutputVerificationTest("MYT-742 Override Of A Grandparent Declared Later",
                        passPath + "overrideOfLaterGrandparent.mt");
        addTestFromFile("MYT-742 Override Of Nothing With Later Parents",
                        errorPath + "overrideNothingLaterParents.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'nope' in class 'X' is marked with @Override but does not override");
        addTestFromFile("MYT-742 Inheritance Too Deep With The Children First",
                        errorPath + "inheritanceTooDeepChildrenFirst.mt",
                        TestType::ERROR_EXPECTED,
                        "Inheritance chain exceeds maximum depth of 100 levels above 'C120'");
        addTestFromFile("MYT-742 Inheritance Too Deep With The Parents First",
                        errorPath + "inheritanceTooDeep.mt",
                        TestType::ERROR_EXPECTED,
                        "inheritanceTooDeep.mt:102:7: Inheritance chain exceeds maximum depth of 100 levels above 'C100'");
        addOutputVerificationTest("MYT-742 A Class With 100 Ancestors",
                        passPath + "hundredAncestors.mt");
        addMtcRoundTripTest("MYT-742 A Class With 100 Ancestors (.mtc)",
                        passPath + "hundredAncestors.mt");
        addOutputVerificationTest("MYT-742 Super Members And Supertypes Far Up",
                        passPath + "superFarUp.mt");
        addMtcRoundTripTest("MYT-742 Super Members And Supertypes Far Up (.mtc)",
                        passPath + "superFarUp.mt");
        addOutputVerificationTest("MYT-742 Fields Without An Initializer In Compiled Code",
                        passPath + "defaultFieldsCompiled.mt");
        addMtcRoundTripTest("MYT-742 Fields Without An Initializer In Compiled Code (.mtc)",
                        passPath + "defaultFieldsCompiled.mt");
        addTestFromFile("MYT-742 Each Arity Of An Abstract Method Needs An Implementation",
                        errorPath + "abstractOverloadLeftOut.mt",
                        TestType::ERROR_EXPECTED,
                        "Concrete class 'Half' must implement all abstract methods: scale(int,int)");
        addOutputVerificationTest("MYT-742 Abstract Overloads Of One Arity",
                        passPath + "abstractOverloadsByType.mt");
        addTestFromFile("MYT-742 An Abstract Overload Of Another Type Is Left Out",
                        errorPath + "abstractOverloadOfOtherType.mt",
                        TestType::ERROR_EXPECTED,
                        "abstractOverloadOfOtherType.mt:6:7: Concrete class 'Dot' must implement all abstract methods: put(string)");
        addTestFromFile("MYT-742 Abstract Overloads Are Named With The Type Arguments",
                        errorPath + "abstractOverloadsBound.mt",
                        TestType::ERROR_EXPECTED,
                        "Concrete class 'Leaf' must implement all abstract methods: put(Apple), put(Apple[])");
        addOutputVerificationTest("MYT-742 Names That Grow Are No Circle",
                        passPath + "growingClassNames.mt");
        addOutputVerificationTest("MYT-742 Equality Of Classes With Many Int Fields",
                        passPath + "manyFields.mt");
        addMtcRoundTripTest("MYT-742 Equality Of Classes With Many Int Fields (.mtc)",
                        passPath + "manyFields.mt");

        // === Which methods override (the warnings: DiagnosticsTestSuite) ===
        addOutputVerificationTest("Missing @Override Is Only A Warning",
                        passPath + "missingOverrideWarnings.mt");
        addOutputVerificationTest("Compound Assignment Evaluates A Receiver Once",
                        passPath + "compoundTargetEvaluatedOnce.mt");
        addMtcRoundTripTest("Compound Assignment Evaluates A Receiver Once (.mtc)",
                        passPath + "compoundTargetEvaluatedOnce.mt");
        // === Access errors at run time name the line of the access, in both tiers ===
        addOutputVerificationTest("Private And Protected Calls In Compiled Code",
                        passPath + "accessInCompiledCode.mt");
        for (const std::string fixture : {
                 "locationPrivateFieldRead", "locationPrivateFieldReadHot", "locationPrivateFieldWriteHot",
                 "locationPrivateMethod", "locationPrivateMethodHot", "locationPrivateStaticMethod",
                 "locationPrivateStaticMethodHot", "locationPrivateStaticField", "locationPrivateElementField",
                 "locationProtectedField"})
        {
            const std::string file = errorPath + fixture + ".mt";
            addInterpreterCallbackTest("Access Error Location: " + fixture, "",
                [file](services::ScriptInterpreter& interpreter) { requireAccessErrorAtMark(interpreter, file); });
        }

        // === `super.field` has a type ===
        addOutputVerificationTest("Super Field Types", passPath + "superFieldTypes.mt");
        addMtcRoundTripTest("Super Field Types (.mtc)", passPath + "superFieldTypes.mt");
        const std::string nullableReceiver = "Cannot call method 'm' on nullable receiver";
        for (const auto& [fixture, message] : std::vector<std::pair<std::string, std::string>>{
                 {"superFieldWrongVariable", "cannot assign int to bool"},
                 {"superFieldWrongReturn", "expected string but got int"},
                 {"superFieldWrongArgument", "parameter 1 expects int but got object"},
                 {"superFieldWrongTypeArgument", "cannot assign Part to Tool"},
                 {"superFieldAssignmentWrongType", "cannot assign int to string"},
                 {"superFieldCompoundWrongType", "cannot apply '+' to bool and int"},
                 {"superFieldNullAfterStore", nullableReceiver},
                 {"superFieldNullAfterLoopStore", nullableReceiver}})
        {
            addTestFromFile("Super Field: " + fixture, errorPath + fixture + ".mt",
                            TestType::ERROR_EXPECTED, message);
        }

        // === `super.method()` has a type ===
        addOutputVerificationTest("Super Call Types", passPath + "superCallTypes.mt");
        addMtcRoundTripTest("Super Call Types (.mtc)", passPath + "superCallTypes.mt");
        for (const auto& [fixture, message] : std::vector<std::pair<std::string, std::string>>{
                 {"superCallWrongType", "cannot assign int to bool"},
                 {"superCallWrongReturn", "expected int but got string"},
                 {"superCallWrongArgument", "parameter 1 expects int but got string"},
                 {"superCallGenericWrongType", "cannot assign Num to Other"},
                 {"superCallOverloadWrongType", "cannot assign string to int"},
                 {"superCallNullableOverload", "Cannot access field 'v' on nullable receiver"},
                 {"superCallVoidValue", "Cannot use the result of 'm()' as a value: it returns void"}})
        {
            addTestFromFile("Super Call: " + fixture, errorPath + fixture + ".mt",
                            TestType::ERROR_EXPECTED, message);
        }

        // === MYT-750: a private method is not inherited ===
        // ... a value receiver is read after the arguments, and an Object
        // parameter of a constructor takes an array.
        for (const std::string fixture : {"privateMethodIsNotOverridden", "valueReceiverLaterLambda",
                                          "constructorObjectParameterTakesArray"})
        {
            addOutputVerificationTest("MYT-750 " + fixture, passPath + fixture + ".mt");
            addMtcRoundTripTest("MYT-750 " + fixture + " (.mtc)", passPath + fixture + ".mt");
        }

        // === A store to a field of a value object keeps what its value changed ===
        addOutputVerificationTest("Value Field Store Order", passPath + "valueFieldStoreOrder.mt");
        addMtcRoundTripTest("Value Field Store Order (.mtc)", passPath + "valueFieldStoreOrder.mt");
        addTestFromFile("Value Field Receiver Set To Null", errorPath + "valueFieldReceiverSetToNull.mt",
                        TestType::ERROR_EXPECTED, "Cannot set field 'x' on null object");

        // === Constructors and super methods have room for the locals of an expression ===
        addOutputVerificationTest("Locals Inside Expressions", passPath + "localsInsideExpressions.mt");
        addMtcRoundTripTest("Locals Inside Expressions (.mtc)", passPath + "localsInsideExpressions.mt");

        // === A call without a receiver is checked against the method as it is declared ===
        for (const std::string fixture : {"abstractMethodUnqualifiedCall", "abstractMethodSignatureOfParent"})
        {
            addOutputVerificationTest(fixture, passPath + fixture + ".mt");
            addMtcRoundTripTest(fixture + " (.mtc)", passPath + fixture + ".mt");
        }
        // === A class named with one letter is no type parameter ===
        addOutputVerificationTest("Members Of A Class Named With One Letter",
                        passPath + "oneLetterClassMembers.mt");
        addMtcRoundTripTest("Members Of A Class Named With One Letter (.mtc)",
                        passPath + "oneLetterClassMembers.mt");
        addTestFromFile("Constructor Argument For A Class Named With One Letter",
                        errorPath + "oneLetterClassArgument.mt", TestType::ERROR_EXPECTED,
                        "Constructor parameter 1 expects A but got B");
        addTestFromFile("Result Of A Class Named With One Letter",
                        errorPath + "oneLetterClassResult.mt", TestType::ERROR_EXPECTED,
                        "cannot assign A to B");
        // === A slot of type Int, Float, Bool or String holds the object ===
        addOutputVerificationTest("Primitives Stored As Objects", passPath + "boxedSlots.mt");
        addMtcRoundTripTest("Primitives Stored As Objects (.mtc)", passPath + "boxedSlots.mt");
        addTestFromFile("MYT-748 Int And Bool Fields Without The Import", errorPath + "boxFieldWithoutImport.mt",
                        TestType::ERROR_EXPECTED, "Undefined type 'Int'. Did you forget to import it?");
        addOutputVerificationTest("Print Of A Null Int Float And Bool", passPath + "printNullBoxes.mt");
        addMtcRoundTripTest("Print Of A Null Int Float And Bool (.mtc)", passPath + "printNullBoxes.mt");
        // === ++, -- and - take an Int or a Float ===
        addOutputVerificationTest("Increment Of An Int And A Float", passPath + "boxedIncrement.mt");
        addMtcRoundTripTest("Increment Of An Int And A Float (.mtc)", passPath + "boxedIncrement.mt");
        addTestFromFile("Increment Of An Int That May Be Null",
                        errorPath + "incrementNullableBox.mt", TestType::ERROR_EXPECTED,
                        "Cannot apply '++' to a nullable operand");
        addTestFromFile("Increment Of An Object",
                        errorPath + "incrementObject.mt", TestType::ERROR_EXPECTED,
                        "The operand of '++' must be a number, not Step");
        addTestFromFile("Minus Of A String",
                        errorPath + "minusOnString.mt", TestType::ERROR_EXPECTED,
                        "The operand of '-' must be a number, not string");

        // === MYT-747: a call on a value object keeps what its arguments changed ===
        for (const std::string fixture : {"myt747CallSeesArgumentChanges", "myt747ComputingArguments",
                                          "myt747ReceiverSetToNull", "myt747SuperValueField"})
        {
            addOutputVerificationTest(fixture, passPath + fixture + ".mt");
            addMtcRoundTripTest(fixture + " (.mtc)", passPath + fixture + ".mt");
        }
        addTestFromFile("MYT-747 Field Of A Final Value Object Of The Parent",
                        errorPath + "myt747SuperFinalValueField.mt", TestType::ERROR_EXPECTED,
                        "Cannot modify a field of final field 'v'");

        // === MYT-751: this(...) is the first statement of a constructor, and ends ===
        for (const auto& [fixture, message] : std::vector<std::pair<std::string, std::string>>{
                 {"myt751ThisCallAfterStatement", "'this(...)' must be the first statement of the constructor"},
                 {"myt751ThisCallInBranch", "'this(...)' must be the first statement of the constructor"},
                 {"myt751ThisCallInLambda", "'this(...)' must be the first statement of the constructor"},
                 {"myt751ThisCallTwice", "'this(...)' must be the first statement of the constructor"},
                 {"myt751ThisCallNoParent", "'this(...)' must be the first statement of the constructor"},
                 {"myt751ThisCallInMethod", "'this(...)' calls another constructor of the class"}})
        {
            addTestFromFile("MYT-751 " + fixture, errorPath + fixture + ".mt",
                            TestType::ERROR_EXPECTED, message);
        }

        for (const auto& [fixture, message] : std::vector<std::pair<std::string, std::string>>{
                 {"myt751ThisCallsItself", "'this(...)' never ends"},
                 {"myt751ThisCallCircle", "'this(...)' never ends"}})
        {
            addTestFromFile("MYT-751 " + fixture, errorPath + fixture + ".mt",
                            TestType::ERROR_EXPECTED, message);
        }

        // === MYT-748: every name in a type exists ===
        for (const std::string fixture : {"undefinedFieldType", "undefinedStaticFieldType", "undefinedFieldArrayType",
                                          "undefinedFieldTypeArgument", "undefinedParentTypeArgument",
                                          "undefinedConstructorParameter", "undefinedCastType", "undefinedArrayCreation",
                                          "undefinedStaticHead"})
        {
            addTestFromFile("MYT-748 Undefined Type: " + fixture, errorPath + fixture + ".mt",
                            TestType::ERROR_EXPECTED, "Undefined type 'Missing'. Did you forget to import it?");
        }
        addOutputVerificationTest("MYT-748 Field Types Declared Later", passPath + "fieldTypeDeclaredLater.mt");
        addMtcRoundTripTest("MYT-748 Field Types Declared Later (.mtc)", passPath + "fieldTypeDeclaredLater.mt");
    }
}
