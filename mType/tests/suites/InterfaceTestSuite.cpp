#include "InterfaceTestSuite.hpp"

#include "../../environment/registry/InterfaceRegistry.hpp"
#include "../../services/ScriptInterpreter.hpp"

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>

namespace tests::testSuite
{
    using namespace testFramework;

    namespace
    {
        // Throw on failure — the NATIVE_CALLBACK runner converts this into
        // a FAILED test with the message attached.
        void require(bool cond, const std::string& msg)
        {
            if (!cond)
            {
                throw std::runtime_error(msg);
            }
        }
    }

    void InterfaceTestSuite::setupTests()
    {
        // Basic interface functionality tests
        addOutputVerificationTest("Basic Interface Definition",
                        passPath + "basicInterfaceDefinition.mt");

        // Basic interface functionality tests
        addOutputVerificationTest("Complex Interface Import Inheritance Generics",
                        passPath + "complexInterfaceImportInheritanceGenerics.mt");

        addOutputVerificationTest("Interface Inheritance",
                        passPath + "interfaceInheritance.mt");

        // Generic interface tests
        addOutputVerificationTest("Generic Interface",
                        passPath + "genericInterface.mt");

        addOutputVerificationTest("Generic Interface Inheritance",
                        passPath + "genericInterfaceInheritance.mt");

        addOutputVerificationTest("Generic Constraints",
                        passPath + "genericConstraints.mt");

        // Interface implementation tests
        addOutputVerificationTest("Class Implements Interface",
                        passPath + "classImplementsInterface.mt");

        addOutputVerificationTest("Multiple Interface Implementation",
                        passPath + "multipleInterfaceImplementation.mt");

        addOutputVerificationTest("Generic Class Implements Generic Interface",
                        passPath + "genericClassImplementsGenericInterface.mt");

        // MYT-361: concrete type-arg substitution in implements-check
        addOutputVerificationTest("Concrete Generic Interface Implementation",
                        passPath + "concreteGenericInterfaceImplementation.mt");

        // Interface as type tests
        addOutputVerificationTest("Interface As Type",
                        passPath + "interfaceAsType.mt");

        // === FINAL INTERFACE TESTS ===
        // These tests verify final interface functionality

        addOutputVerificationTest("Final Interface Definition",
                        passPath + "finalInterfaceDefinition.mt");
        addOutputVerificationTest("Implement Final Interface",
                        passPath + "implementFinalInterface.mt");

        // Advanced interface tests - Edge cases
        addOutputVerificationTest("Deeply Nested Interface Inheritance",
                        passPath + "deeplyNestedInheritance.mt");

        addOutputVerificationTest("Multiple Interface Inheritance Chains",
                        passPath + "multipleInheritanceChains.mt");

        addOutputVerificationTest("Interface with Many Generic Parameters",
                        passPath + "manyGenericParameters.mt");

        // === NEW EDGE CASE TESTS ===
        // Advanced interface scenarios

        addOutputVerificationTest("Multiple Diamond Implementation",
                        passPath + "multipleDiamondImplementation.mt");
        addOutputVerificationTest("Interface Multiple Casting",
                        passPath + "interfaceMultipleCasting.mt");

        // Error tests (expected to fail)
        addTestFromFile("Invalid Interface Name Error",
                        errorPath + "invalidInterfaceName.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Interface Instantiation Error",
                        errorPath + "interfaceInstantiation.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Incomplete Interface Implementation Error",
                        errorPath + "incompleteInterfaceImplementation.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Wrong Return Type Error",
                        errorPath + "wrongReturnType.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Wrong Parameter Count Error",
                        errorPath + "wrongParameterCount.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Wrong Parameter Type Error",
                        errorPath + "wrongParameterType.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Interface Inside Function Body Error (MYT-285)",
                        errorPath + "interfaceInsideFunctionBody.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Missing Multiple Methods Error",
                        errorPath + "missingMultipleMethods.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Undefined Interface Error",
                        errorPath + "undefinedInterface.mt",
                        TestType::ERROR_EXPECTED);

        // Interface compatibility error tests
        addTestFromFile("Parameter Type Mismatch Error",
                        errorPath + "parameterTypeMismatch.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Return Type Mismatch Error",
                        errorPath + "returnTypeMismatch.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Static Parameter Mismatch Error",
                        errorPath + "staticParameterMismatch.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Static Method Parameter Mismatch Error",
                        errorPath + "staticMethodParameterMismatch.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Static Return Mismatch Error",
                        errorPath + "staticReturnMismatch.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Multiple Parameter Mismatch Error",
                        errorPath + "multipleParameterMismatch.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Assignment Type Mismatch Error",
                        errorPath + "assignmentTypeMismatch.mt",
                        TestType::ERROR_EXPECTED);

        // Advanced error tests - Edge cases
        addTestFromFile("Circular Interface Inheritance Deep Error",
                        errorPath + "circularInheritanceDeep.mt",
                        TestType::ERROR_EXPECTED,
                        "Circular inheritance detected: Interface 'IJ' creates a cycle when extending [II]");

        addTestFromFile("Too Many Generic Parameters Error",
                        errorPath + "tooManyGenericParameters.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Interface Extends Class Error",
                        errorPath + "interfaceExtendsClass.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Extends Final Interface Error",
                        errorPath + "extendsFinalInterface.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Static Method Not Allowed Error",
                        errorPath + "staticMethodNotAllowed.mt",
                        TestType::ERROR_EXPECTED);

        // === NEW EDGE CASE ERROR TESTS ===
        // Advanced interface error scenarios

        // ====================================
        // ADDITIONAL TESTS - Files that exist but weren't registered
        // ====================================

        // === GENERIC INTERFACE TESTS (13 tests) ===
        addOutputVerificationTest("Complex Generic Parameter Test",
                        passPath + "complexGenericParameterTest.mt");
        addOutputVerificationTest("Interface Bounded Wildcards",
                        passPath + "interfaceBoundedWildcards.mt");
        addOutputVerificationTest("Interface Deeply Nested Generics",
                        passPath + "interfaceDeeplyNestedGenerics.mt");
        addOutputVerificationTest("Interface Generic Array Type",
                        passPath + "interfaceGenericArrayType.mt");
        addOutputVerificationTest("Interface Generic Array Types",
                        passPath + "interfaceGenericArrayTypes.mt");
        addOutputVerificationTest("Interface Generic Collection Return",
                        passPath + "interfaceGenericCollectionReturn.mt");
        addOutputVerificationTest("Interface Generic Self Reference",
                        passPath + "interfaceGenericSelfReference.mt");
        addOutputVerificationTest("Interface Method Level Generics",
                        passPath + "interfaceMethodLevelGenerics.mt");
        addOutputVerificationTest("Interface Multiple Constraint Bounds",
                        passPath + "interfaceMultipleConstraintBounds.mt");
        addOutputVerificationTest("Interface Nested Generic Interfaces",
                        passPath + "interfaceNestedGenericInterfaces.mt");
        addOutputVerificationTest("Interface Partial Generic Substitution",
                        passPath + "interfacePartialGenericSubstitution.mt");
        addOutputVerificationTest("Interface Recursive Generic",
                        passPath + "interfaceRecursiveGeneric.mt");
        addOutputVerificationTest("Interface Type Erasure",
                        passPath + "interfaceTypeErasure.mt");

        // === LAMBDA & FUNCTIONAL INTERFACE TESTS (6 tests) ===
        addOutputVerificationTest("Interface Generic Functional Lambda",
                        passPath + "interfaceGenericFunctionalLambda.mt");
        addOutputVerificationTest("Interface Lambda Cast",
                        passPath + "interfaceLambdaCast.mt");
        addOutputVerificationTest("Interface Lambda Generic Inference",
                        passPath + "interfaceLambdaGenericInference.mt");
        addOutputVerificationTest("Interface Lambda Type Inference",
                        passPath + "interfaceLambdaTypeInference.mt");
        addOutputVerificationTest("Interface Method Reference Lambda",
                        passPath + "interfaceMethodReferenceLambda.mt");
        addOutputVerificationTest("Interface SAM Lambda",
                        passPath + "interfaceSAMLambda.mt");

        // MYT-221: lib/functional SAM lock-in tests
        addOutputVerificationTest("Lib Function Lambda SAM",
                        passPath + "libFunctionLambdaSam.mt");
        addOutputVerificationTest("Lib BiFunction Lambda SAM",
                        passPath + "libBiFunctionLambdaSam.mt");
        addOutputVerificationTest("Lib Consumer Lambda SAM",
                        passPath + "libConsumerLambdaSam.mt");
        addOutputVerificationTest("Lib Comparator Lambda SAM",
                        passPath + "libComparatorLambdaSam.mt");

        // === ADVANCED IMPLEMENTATION TESTS (7 tests) ===
        addOutputVerificationTest("Interface Abstract Partial Implementation",
                        passPath + "interfaceAbstractPartialImplementation.mt");
        addOutputVerificationTest("Interface Deep And Wide",
                        passPath + "interfaceDeepAndWide.mt");
        addOutputVerificationTest("Interface Implementation Overload",
                        passPath + "interfaceImplementationOverload.mt");
        addOutputVerificationTest("Interface Many Implementations",
                        passPath + "interfaceManyImplementations.mt");
        addOutputVerificationTest("Interface Multiple Overloads",
                        passPath + "interfaceMultipleOverloads.mt");
        addOutputVerificationTest("Interface Overloaded Methods",
                        passPath + "interfaceOverloadedMethods.mt");
        addOutputVerificationTest("Interface Overload Resolution",
                        passPath + "interfaceOverloadResolution.mt");

        // === TYPE COMPATIBILITY & CASTING TESTS (9 tests) ===
        addOutputVerificationTest("Interface Cast From Base",
                        passPath + "interfaceCastFromBase.mt");
        addOutputVerificationTest("Interface Collection Type",
                        passPath + "interfaceCollectionType.mt");
        addOutputVerificationTest("Interface Covariant Return Types",
                        passPath + "interfaceCovariantReturnTypes.mt");
        addOutputVerificationTest("Interface InstanceOf",
                        passPath + "interfaceInstanceOf.mt");
        addOutputVerificationTest("Interface Self Referential",
                        passPath + "interfaceSelfReferential.mt");
        addOutputVerificationTest("Interface Self Returning",
                        passPath + "interfaceSelfReturning.mt");
        addOutputVerificationTest("Interface Type Narrowing",
                        passPath + "interfaceTypeNarrowing.mt");
        addOutputVerificationTest("Interface Valid Crosscast",
                        passPath + "interfaceValidCrosscast.mt");
        addOutputVerificationTest("Interface Variance Covariant",
                        passPath + "interfaceVarianceCovariant.mt");

        // === NULL HANDLING TESTS (5 tests) ===
        addOutputVerificationTest("Interface Null Assignment",
                        passPath + "interfaceNullAssignment.mt");
        addOutputVerificationTest("Interface Null Check",
                        passPath + "interfaceNullCheck.mt");
        addOutputVerificationTest("Interface Null Parameter",
                        passPath + "interfaceNullParameter.mt");
        addOutputVerificationTest("Interface Null Return",
                        passPath + "interfaceNullReturn.mt");
        addOutputVerificationTest("Interface Nullable Type",
                        passPath + "interfaceNullableType.mt");

        // === DEPENDENCY TESTS (2 tests) ===
        addOutputVerificationTest("Interface Mutual Dependency",
                        passPath + "interfaceMutualDependency.mt");
        addOutputVerificationTest("Interface Very Wide",
                        passPath + "interfaceVeryWide.mt");

        // === ADDITIONAL ERROR TESTS (10 tests) ===
        addTestFromFile("Interface Cast To Class Error",
                        errorPath + "interfaceCastToClass.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Interface Class And Interface Collision Error",
                        errorPath + "interfaceClassAndInterfaceCollision.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Interface Conflicting Signatures Error",
                        errorPath + "interfaceConflictingSignatures.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Interface Generic Primitive Constraint Error",
                        errorPath + "interfaceGenericPrimitiveConstraint.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Interface Invalid Cast Error",
                        errorPath + "interfaceInvalidCast.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Interface Method Conflict Chain Error",
                        errorPath + "interfaceMethodConflictChain.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Interface Multiple Inheritance Conflict Error",
                        errorPath + "interfaceMultipleInheritanceConflict.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Interface Non Public Implementation Error",
                        errorPath + "interfaceNonPublicImplementation.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Interface Private Implementation Error",
                        errorPath + "interfacePrivateImplementation.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Interface Protected Implementation Error",
                        errorPath + "interfaceProtectedImplementation.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Interface Raw Generic Type Error",
                        errorPath + "interfaceRawGenericType.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Interface Variance Contravariant Error",
                        errorPath + "interfaceVarianceContravariant.mt",
                        TestType::ERROR_EXPECTED);

        // === EDGE CASE TESTS - marker / diamond / circular / final ===
        addOutputVerificationTest("Empty Marker Interface",
                        passPath + "emptyMarkerInterface.mt");
        addOutputVerificationTest("Diamond Inheritance No Conflict",
                        passPath + "diamondInheritanceNoConflict.mt");

        addTestFromFile("Circular Interface Inheritance Error",
                        errorPath + "circularInterfaceInheritance.mt",
                        TestType::ERROR_EXPECTED,
                        "Circular inheritance detected: Interface 'B' creates a cycle when extending [A]");
        addOutputVerificationTest("MYT-742 Deep And Wide Interfaces",
                        passPath + "deepAndWideInterfaces.mt");
        addMtcRoundTripTest("MYT-742 Deep And Wide Interfaces (.mtc)",
                        passPath + "deepAndWideInterfaces.mt");
        addTestFromFile("MYT-742 A Method Of An Interface Far Up Is Missing",
                        errorPath + "missingMethodFarUp.mt",
                        TestType::ERROR_EXPECTED,
                        "missingMethodFarUp.mt:44:7: Class 'Leaf' must implement method 'top' from interface 'Far0' (via 'Far40')");
        addTestFromFile("MYT-742 Interface Inheritance Too Deep",
                        errorPath + "inheritanceTooDeep.mt",
                        TestType::ERROR_EXPECTED,
                        "inheritanceTooDeep.mt:103:11: Inheritance chain exceeds maximum depth of 100 levels above 'I101'");
        addTestFromFile("Interface Final Method Error",
                        errorPath + "interfaceFinalMethod.mt",
                        TestType::ERROR_EXPECTED);

        // === A method declared again keeps the inherited types ===
        addOutputVerificationTest("Redeclared Interface Methods",
                        passPath + "redeclaredMethods.mt");
        addTestFromFile("Redeclared Method Parameter Type",
                        errorPath + "redeclaredParameterType.mt",
                        TestType::ERROR_EXPECTED,
                        "has parameter 1 of type 'Gala' but the interface 'Source<Apple>' it extends requires 'Apple'");
        addTestFromFile("Redeclared Method Return Type",
                        errorPath + "redeclaredReturnType.mt",
                        TestType::ERROR_EXPECTED,
                        "has return type 'Gala' but the interface 'Source<Apple>' it extends requires 'Apple'");
        addTestFromFile("Redeclared Method Nullable Return",
                        errorPath + "redeclaredNullableReturn.mt",
                        TestType::ERROR_EXPECTED,
                        "has return type 'Apple?' but the interface 'Source<Apple>' it extends requires 'Apple'");
        addTestFromFile("Redeclared Method Refuses Null",
                        errorPath + "redeclaredNarrowedNull.mt",
                        TestType::ERROR_EXPECTED,
                        "has parameter 1 of type 'Apple' but the interface 'Source<Apple>' it extends requires 'Apple?'");
        addTestFromFile("Redeclared Method Type Parameter Count",
                        errorPath + "redeclaredTypeParameterCount.mt",
                        TestType::ERROR_EXPECTED,
                        "declares 0 type parameter(s) but the interface 'Source<Apple>' it extends requires 1");
        addTestFromFile("Redeclared Method Of A Grandparent",
                        errorPath + "redeclaredThroughGrandparent.mt",
                        TestType::ERROR_EXPECTED,
                        "has parameter 1 of type 'Gala' but the interface 'Source<Apple>' it extends requires 'Apple'");

        // === VK-1458: host API sees base-class interface implementations ===
        // classImplementsInterface must walk the parent chain: a game-engine
        // host probing listener interfaces on a subclass (e.g. Grunt extends
        // EnemyBase implements ICollisionListener) has to get `true`, matching
        // the static checker's assignability rules.
        addInterpreterCallbackTest(
            "Host classImplementsInterface walks the class hierarchy",
            "mType/tests/testFiles/interface/hostInterfaceHierarchyFixture.mt",
            [](services::ScriptInterpreter& interp) {
                require(interp.classImplementsInterface("GreeterBase", "IGreeter"),
                        "direct implementation must be detected on the declaring class");
                require(interp.classImplementsInterface("GreeterChild", "IGreeter"),
                        "implementation inherited from the base class must be detected");
                require(!interp.classImplementsInterface("GreeterChild", "IFarewell"),
                        "interface implemented by nobody must stay false");
                require(!interp.classImplementsInterface("GreeterBase", "IFarewell"),
                        "unrelated interface must stay false on the base class too");
                require(interp.classImplementsInterface("GreeterChild", "IRoot"),
                        "an interface five levels above the implemented one must be detected");
            });

        addCallbackTest("MYT-742 A Registry Keeps Any Number Of Interfaces", "", [](auto&) {
            runtimeTypes::klass::InterfaceRegistry registry;
            constexpr size_t kInterfaces = 9000;
            for (size_t i = 0; i < kInterfaces; ++i) {
                const std::string name = "I" + std::to_string(i);
                registry.registerInterface(name, std::make_shared<runtimeTypes::klass::InterfaceDefinition>(name));
            }
            require(registry.count() == kInterfaces, "an interface was dropped");
            require(registry.findInterface("I0") != nullptr, "the first interface is gone");
        });

        // === MYT-565: capability probes for the collections/Stream design (spike) ===
        // Each probe pins what the compiler accepts today for a shape the
        // MYT-573/576/578/581 designs rely on. Verdicts are recorded on MYT-565.
        // - "Target" fixtures hold the DESIRED behaviour and are registered
        //   skipped; un-skip them when the blocking ticket lands.
        // - "tripwire" fixtures pin TODAY's behaviour (error message or output)
        //   and flip red when it changes; then un-skip the target / re-pin.

        // Probe 1/1b/2b: generic abstract bases implementing generic interfaces (MYT-573)
        addOutputVerificationTest("MYT-565 Probe 1 Generic Abstract Base Implements Interface",
                        passPath + "probeGenericAbstractBaseInterface.mt");
        // tripwire flipped in MYT-610: inherited interface args are substituted
        addOutputVerificationTest("MYT-565 Probe 1b Abstract Base Renamed Type Param",
                        passPath + "probeAbstractBaseRenamedTypeParam.mt");
        addOutputVerificationTest("MYT-565 Probe 2b Abstract Base Chain With Child Interface",
                        passPath + "probeAbstractBaseChainChildInterface.mt");

        // Probe 2: subclass repeats `implements` while inheriting a method (fixed by MYT-594)
        addOutputVerificationTest("MYT-565 Probe 2 Target Subclass Repeats Implements",
                        passPath + "probeSubclassRepeatsImplementsTarget.mt");

        // Probe 2c: parent-interface methods are checked (fixed by MYT-595)
        addTestFromFile("MYT-565 Probe 2c Child Interface Parent Method Missing Rejected",
                        errorPath + "probeChildInterfaceParentMethodMissing.mt",
                        TestType::ERROR_EXPECTED,
                        "Class 'HalfLst' must implement method 'size' from interface 'Coll<T>' (via 'Lst<T>')");

        // Probe 4/4b: same-name interface methods of different arity. The
        // tripwires flipped with MYT-581 (AC7); both are pass fixtures now.
        addOutputVerificationTest("MYT-565 Probe 4 Target Interface Arity Overload",
                        passPath + "probeInterfaceArityOverloadTarget.mt");
        addOutputVerificationTest("MYT-565 Probe 4b Extra Overload Declared First Accepted",
                        passPath + "probeExtraOverloadDeclaredFirst.mt");

        // === MYT-581: ARITY-AWARE INTERFACE METHOD OVERLOADS ===
        addOutputVerificationTest("MYT-581 Interface Arity Overload",
                        passPath + "interfaceArityOverload.mt");
        addOutputVerificationTest("MYT-581 Interface Arity Overload Via Parent Interface",
                        passPath + "interfaceArityOverloadViaParentInterface.mt");
        addOutputVerificationTest("MYT-581 Interface Arity Overload Inherited From Base Class",
                        passPath + "interfaceArityOverloadInheritedFromBase.mt");
        addOutputVerificationTest("MYT-581 Interface Arity Overload Lambda Argument",
                        passPath + "interfaceArityOverloadLambdaArgument.mt");
        addOutputVerificationTest("MYT-581 Interface Arity Overload Generic",
                        passPath + "interfaceArityOverloadGeneric.mt");
        addOutputVerificationTest("MYT-581 Interface Arity Overload Hot",
                        passPath + "interfaceArityOverloadHot.mt");
        addTestFromFile("MYT-581 Interface Overload Missing Arity Rejected",
                        errorPath + "interfaceOverloadMissingArity.mt",
                        TestType::ERROR_EXPECTED,
                        "Class 'Partial' has no overload of method 'put' with 2 parameters, "
                        "which interface 'Acc' requires");
        addTestFromFile("MYT-581 Interface Same Arity Overload Rejected",
                        errorPath + "interfaceSameArityOverload.mt",
                        TestType::ERROR_EXPECTED,
                        "Interface 'Sink' declares method 'put' twice with 1 parameters");
        addTestFromFile("MYT-581 Lambda Typed From The Chosen Overload",
                        errorPath + "interfaceArityOverloadLambdaTyped.mt",
                        TestType::ERROR_EXPECTED,
                        "Instance method 'noSuchMethod' not found in class 'Int'");
        addTestFromFile("MYT-581 Overloaded Interface Is Not Functional",
                        errorPath + "interfaceArityOverloadNotFunctional.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot assign lambda to non-functional interface 'Op'");

        // Probe 6: bounded method type parameter on an interface method (fixed by MYT-593)
        addOutputVerificationTest("MYT-565 Probe 6 Target Bounded Interface Method Type Param",
                        passPath + "probeBoundedInterfaceMethodTypeParamTarget.mt");
        addOutputVerificationTest("MYT-565 Probe 6b Spaced Bounded Interface Method Type Param",
                        passPath + "probeBoundedInterfaceMethodTypeParamSpaced.mt");
        addOutputVerificationTest("MYT-565 Probe 6c Unbounded Interface Method Workaround",
                        passPath + "probeBoundedInterfaceMethodTypeParamUnbounded.mt");

        // Probe 7: nullable `T?` results through interface receivers (MYT-596)
        addOutputVerificationTest("MYT-565 Probe 7 Nullable Return Via Interface Narrowed",
                        passPath + "probeNullableReturnViaInterface.mt");
        // MYT-608 flipped tripwires 7c and 7e: the `T?` result is checked
        // through interface and generic class receivers.
        addTestFromFile("MYT-565 Probe 7c Nullable Return Via Interface Checked",
                        errorPath + "probeNullableReturnInterfaceUnchecked.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot call method 'getValue' on nullable receiver");
        addTestFromFile("MYT-565 Probe 7e Nullable Return Via Generic Class Checked",
                        errorPath + "probeNullableReturnGenericClassUnchecked.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot call method 'getValue' on nullable receiver");
        // tripwire flipped by MYT-596: the implements-check compares nullability
        addTestFromFile("MYT-565 Probe 7d Nullable Return Impl Widened Rejected",
                        errorPath + "probeNullableReturnImplWidened.mt",
                        TestType::ERROR_EXPECTED,
                        "has return type 'T?' but interface 'Holder<T>' requires the non-nullable 'T'");
        // MYT-596: the parameter half of the same rule, and the sound directions
        addTestFromFile("MYT-596 Implementation Narrows A Nullable Interface Parameter",
                        errorPath + "myt596ImplNarrowsNullableParameter.mt",
                        TestType::ERROR_EXPECTED,
                        "has type 'T' but interface 'Sink<T>' requires the nullable 'T?'");
        addOutputVerificationTest("MYT-596 Sound Nullability Variance Is Accepted",
                        passPath + "myt596NullabilityVarianceAllowed.mt");
        // control: non-generic class receivers ARE checked
        addTestFromFile("MYT-565 Probe 7 Control Nullable Return Class Receiver Checked",
                        errorPath + "probeNullableReturnClassReceiverChecked.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot call method 'getValue' on nullable receiver");

        // Probe 9: lambda on a parent-interface method via a child-interface receiver (MYT-581 AC2)
        addOutputVerificationTest("MYT-565 Probe 9 Lambda On Parent Interface Method",
                        passPath + "probeLambdaOnParentInterfaceMethod.mt");
        // tripwire flipped by MYT-614 (item 2): a child-interface receiver now
        // takes a parent method's signature, so the lambda is typed and its
        // body is checked (it was a pass fixture printing "compiled")
        addTestFromFile("MYT-565 Probe 9u Lambda Via Child Interface Typed",
                        errorPath + "probeLambdaOnParentInterfaceUntyped.mt",
                        TestType::ERROR_EXPECTED,
                        "Instance method 'noSuchMethod' not found in class 'Int'");
        // control: via the parent-interface receiver the lambda IS typed
        addTestFromFile("MYT-565 Probe 9 Control Lambda Via Parent Interface Typed",
                        errorPath + "probeLambdaOnParentInterfaceTypedViaParent.mt",
                        TestType::ERROR_EXPECTED,
                        "Instance method 'noSuchMethod' not found in class 'Int'");

        // Probe 10: script redefines an interface the import closure defines.
        // Tripwires flipped by MYT-598: a duplicate declaration, like a class.
        addTestFromFile("MYT-565 Probe 10 Duplicate Non-Generic Comparable Rejected",
                        errorPath + "probeDuplicateTypeName.mt",
                        TestType::ERROR_EXPECTED,
                        "Duplicate interface declaration: 'Comparable' has already been declared as an interface");
        addTestFromFile("MYT-565 Probe 10b Duplicate Generic Comparable Rejected",
                        errorPath + "probeDuplicateTypeNameGeneric.mt",
                        TestType::ERROR_EXPECTED,
                        "Duplicate interface declaration: 'Comparable' has already been declared as an interface");
        // MYT-620 (housekeeping): was unregistered and no longer compiled
        addOutputVerificationTest("Interface Array And List Element Type",
                        passPath + "interfaceArrayType.mt");
        // MYT-598: a declaration that repeats the imported one exactly is accepted
        addOutputVerificationTest("MYT-598 Identical Interface Redeclared",
                        passPath + "myt598IdenticalInterfaceRedeclared.mt");

        // === MYT-593: generic bound on an interface method's type parameters ===
        addOutputVerificationTest("MYT-593 Bounded Last Of Two Interface Method Type Params",
                        passPath + "interfaceMethodBoundedLastOfTwoTypeParams.mt");
        addOutputVerificationTest("MYT-593 Nested Generics Parse After Bounded Interface Method",
                        passPath + "interfaceMethodBoundedThenNestedGeneric.mt");
        addTestFromFile("MYT-593 Extra Closing Angle After Bounded Type Param Rejected",
                        errorPath + "interfaceMethodBoundedTypeParamExtraGreater.mt",
                        TestType::ERROR_EXPECTED,
                        "Expected method name");

        // === MYT-594: inherited methods satisfy the implements-check ===
        addOutputVerificationTest("MYT-594 Inherited Method With Renamed Type Param",
                        passPath + "implementsInheritedRenamedTypeParam.mt");
        addOutputVerificationTest("MYT-594 Inherited Method From Grandparent",
                        passPath + "implementsInheritedFromGrandparent.mt");
        addOutputVerificationTest("MYT-594 Inherited Method With Concrete Type Arg",
                        passPath + "implementsInheritedConcreteTypeArg.mt");
        addOutputVerificationTest("MYT-594 Implementing Class Declared Before Its Parents",
                        passPath + "implementsChildDeclaredBeforeParent.mt");
        addOutputVerificationTest("MYT-594 Interface Satisfied By Object Method",
                        passPath + "implementsSatisfiedByObjectMethod.mt");
        addTestFromFile("MYT-594 Inherited Method Wrong Return Type Rejected",
                        errorPath + "implementsInheritedMethodWrongReturnType.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'size' in class 'Sub' has return type 'string' but interface 'Sized' requires 'int' (inherited from 'Base')");
        addTestFromFile("MYT-594 Inherited Private Method Rejected",
                        errorPath + "implementsInheritedMethodNotPublic.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'size' in class 'Sub' must be public when implementing interface 'Sized'");
        addTestFromFile("MYT-594 Concrete Class With Only Abstract Provider Rejected",
                        errorPath + "implementsConcreteInheritsOnlyAbstract.mt",
                        TestType::ERROR_EXPECTED,
                        "Concrete class 'Leaf' must implement all abstract methods: size");

        // === MYT-595: the implements-check covers the parent-interface closure ===
        addOutputVerificationTest("MYT-595 Parent Interface With Concrete Type Args",
                        passPath + "implementsParentInterfaceConcreteArgs.mt");
        addOutputVerificationTest("MYT-595 Generic Diamond Parent Interface Checked Once",
                        passPath + "implementsParentInterfaceDiamondGeneric.mt");
        addOutputVerificationTest("MYT-595 Array Type Arg Substituted Through Parent Interface",
                        passPath + "implementsArrayTypeArgSubstitution.mt");
        addTestFromFile("MYT-595 Grandparent Interface Method Missing Rejected",
                        errorPath + "implementsGrandparentInterfaceMethodMissing.mt",
                        TestType::ERROR_EXPECTED,
                        "Class 'X' must implement method 'a' from interface 'A' (via 'C')");
        addTestFromFile("MYT-595 Parent Interface Param Type Mismatch Rejected",
                        errorPath + "implementsParentInterfaceParamTypeMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "but interface 'Sink<Apple>' requires 'Apple' (via 'FruitSink')");
        addTestFromFile("MYT-595 Abstract Class Missing Parent Interface Method Rejected",
                        errorPath + "implementsAbstractClassMissingParentInterfaceMethod.mt",
                        TestType::ERROR_EXPECTED,
                        "Class 'AbstractLst' must implement method 'size' from interface 'Coll<T>' (via 'Lst<T>')");

        // === MYT-607: the implements-check substitutes through SupertypeProjector ===
        addOutputVerificationTest("MYT-607 Inherited Method Through Swapped Type Parameters",
                        passPath + "myt607InheritedSwappedTypeParams.mt");

        // === MYT-611: arguments of a call through an interface are checked against its signature ===
        // An interface method has no metadata, so these calls were not checked at all.
        addTestFromFile("MYT-611 Interface Object Parameter Gets An Int",
                        errorPath + "myt611InterfaceObjectParamGetsInt.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'take' parameter 1 expects Object but got int");
        addTestFromFile("MYT-611 Interface Type-Parameter Argument Gets An Int",
                        errorPath + "myt611InterfaceGenericParamGetsInt.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'accept' parameter 1 expects Num but got int");
        addTestFromFile("MYT-611 Inherited Interface Method Gets Another Class",
                        errorPath + "myt611InterfaceInheritedParamWrongClass.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'put' parameter 1 expects Num but got Tag");
        addTestFromFile("MYT-611 Interface Int Parameter Gets A Float",
                        errorPath + "myt611InterfaceIntParamGetsFloat.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'apply' parameter 1 expects int but got float");
        addOutputVerificationTest("MYT-611 Interface Arguments That Fit Still Compile",
                        passPath + "myt611InterfaceArgumentsThatFit.mt");

        // === MYT-614 (item 3): the argument count of a call through an interface is checked ===
        // The count used to be checked only at run time ("Instance method not
        // found: ... with N arguments in class ..."). The collection cases
        // are in CollectionsTestSuite.
        addTestFromFile("MYT-614 Functional Interface Called With Two Arguments",
                        errorPath + "functionalInterfaceWrongArgCount.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'apply' expects 1 parameter(s) but got 2");
        addTestFromFile("MYT-614 Interface Method Declared With Two Counts Gets A Third",
                        errorPath + "interfaceArityTwoDeclaredCounts.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'put' expects 1 or 2 parameter(s) but got 3");

        // === MYT-499: `[]` and `?` inside the arguments of an inheritance clause ===
        addOutputVerificationTest("MYT-499 Implements A Nested Array Argument",
                        passPath + "myt499ImplementsNestedArray.mt");
        addMtcRoundTripTest("MYT-499 Implements A Nested Array Argument (.mtc)",
                        passPath + "myt499ImplementsNestedArray.mt");
        addTestFromFile("MYT-499 Implements A Nested Array Argument, Wrongly",
                        errorPath + "myt499ImplementsNestedArrayMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "has type 'Bag<Apple>' but interface 'Sink<Bag<Apple[]>>' requires 'Bag<Apple[]>'");
        addOutputVerificationTest("MYT-499 Extends With A Nested Array Argument",
                        passPath + "myt499ExtendsNestedArray.mt");
        addTestFromFile("MYT-499 Extends With A Nested Array Argument, Wrongly",
                        errorPath + "myt499ExtendsNestedArrayMismatch.mt",
                        TestType::ERROR_EXPECTED,
                        "has type 'Bag<Apple>' but interface 'Sink<Bag<Apple[]>>' requires 'Bag<Apple[]>'");
        addOutputVerificationTest("MYT-499 Nullable Type Argument",
                        passPath + "myt499NullableArgument.mt");
        addMtcRoundTripTest("MYT-499 Nullable Type Argument (.mtc)",
                        passPath + "myt499NullableArgument.mt");
        addTestFromFile("MYT-499 Nullable Type Argument Needs A Nullable Parameter",
                        errorPath + "myt499NullableArgumentNarrowed.mt",
                        TestType::ERROR_EXPECTED,
                        "requires the nullable 'Apple?'");
        addTestFromFile("MYT-499 Nullable Type Argument Makes The Result Nullable",
                        errorPath + "myt499NullableReturnUnchecked.mt",
                        TestType::ERROR_EXPECTED,
                        "on nullable receiver");
        addOutputVerificationTest("MYT-499 Sound Nullability Differences",
                        passPath + "myt499NullabilityMayDiffer.mt");
        addOutputVerificationTest("MYT-499 Nullable Type Argument, Inherited Implementation",
                        passPath + "myt499NullableArgumentInherited.mt");
        addOutputVerificationTest("MYT-499 Type Tests Ignore A Nested Nullable",
                        passPath + "myt499NullableArgumentTypeTests.mt");
        addOutputVerificationTest("MYT-499 Generic Class With A Nested Array Clause As Argument",
                        passPath + "myt499GenericSinkArgument.mt");
        addOutputVerificationTest("MYT-499 for-each Over Iterable<Apple?>",
                        passPath + "myt499ForEachNullableElement.mt");
        addTestFromFile("MYT-499 Two Question Marks",
                        errorPath + "myt499DoubleNullableArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "Expected one '?' after a type name");
        addTestFromFile("MYT-499 Question Mark Without A Type",
                        errorPath + "myt499NullableWithoutType.mt",
                        TestType::ERROR_EXPECTED,
                        "Expected one '?' after a type name");

        // === MYT-723: Object's methods on an interface receiver ===
        addOutputVerificationTest("MYT-723 Object Methods On An Interface",
                        passPath + "myt723ObjectMethodsOnInterface.mt");
        addOutputVerificationTest("MYT-723 Interface Declares Its Own toString",
                        passPath + "myt723InterfaceDeclaresToString.mt");
        addOutputVerificationTest("MYT-723 Object Methods, Class And Lambda Receivers, Hot",
                        passPath + "myt723ObjectMethodsHot.mt");
        addMtcRoundTripTest("MYT-723 Object Methods On An Interface (.mtc)",
                        passPath + "myt723ObjectMethodsOnInterface.mt");
        addTestFromFile("MYT-723 equals Without An Argument",
                        errorPath + "myt723EqualsWrongCount.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'equals' expects 1 parameter(s) but got 0");
        addTestFromFile("MYT-723 Unknown Method On An Interface",
                        errorPath + "myt723UnknownMethod.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'nope' not found in interface 'Named'");
        addTestFromFile("MYT-723 toString On An Interface Is A string",
                        errorPath + "myt723ToStringResultType.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot assign string to int");

        // === MYT-750: AN INTERFACE METHOD IS THE ONE WITH ITS TYPES ===
        for (const std::string fixture : {"twoInterfacesOneName", "interfaceCallByParameterType"})
        {
            addOutputVerificationTest("MYT-750 " + fixture, passPath + fixture + ".mt");
            addMtcRoundTripTest("MYT-750 " + fixture + " (.mtc)", passPath + fixture + ".mt");
        }
        addTestFromFile("MYT-750 implementsInterfaceTwice", errorPath + "implementsInterfaceTwice.mt",
                        TestType::ERROR_EXPECTED, "Class 'X' implements interface 'Mark' twice");
        addTestFromFile("MYT-750 inheritsOverloadsOfOneCount", errorPath + "inheritsOverloadsOfOneCount.mt",
                        TestType::ERROR_EXPECTED, "Interface 'H' inherits 'f(string)' from 'F' and 'f(int)' from 'G'");
        addTestFromFile("MYT-750 staticMethodImplements", errorPath + "staticMethodImplements.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'name' in class 'Apple' must not be static when implementing interface 'Named'");
        addTestFromFile("MYT-750 inheritedStaticMethodImplements", errorPath + "inheritedStaticMethodImplements.mt",
                        TestType::ERROR_EXPECTED, "must not be static when implementing interface 'Named' (inherited from 'Fruit')");
        addTestFromFile("MYT-750 boundReceiverWrongArgument", errorPath + "boundReceiverWrongArgument.mt",
                        TestType::ERROR_EXPECTED, "Method 'f' parameter 1 expects string but got int");

        for (const std::string fixture : {"undefinedInterfaceSignature", "undefinedParentInterfaceArgument"})
        {
            addTestFromFile("MYT-748 Undefined Type: " + fixture, errorPath + fixture + ".mt",
                            TestType::ERROR_EXPECTED, "Undefined type 'Missing'. Did you forget to import it?");
        }
    }
}
