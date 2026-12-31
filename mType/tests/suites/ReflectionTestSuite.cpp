#include "ReflectionTestSuite.hpp"
#include "AsyncCanaries.hpp"

namespace tests::testSuite
{
    using namespace testFramework;

    void ReflectionTestSuite::setupTests()
    {
        // === CLASS INTROSPECTION TESTS ===
        // Tests for Class.forName and basic class metadata

        addOutputVerificationTest("Basic Reflection",
                        passPath + "basicReflection.mt");
        addOutputVerificationTest("Class forName",
                        passPath + "classForName.mt");
        addOutputVerificationTest("Class Metadata",
                        passPath + "classMetadata.mt");
        addOutputVerificationTest("Class Modifiers",
                        passPath + "classModifiers.mt");

        // === FIELD INTROSPECTION TESTS ===
        // Tests for field discovery and metadata

        addOutputVerificationTest("Field Discovery",
                        passPath + "fieldDiscovery.mt");
        addOutputVerificationTest("Field Modifiers",
                        passPath + "fieldModifiers.mt");
        addOutputVerificationTest("Field Types",
                        passPath + "fieldTypes.mt");
        addOutputVerificationTest("Static Field Access",
                        passPath + "staticFieldAccess.mt");

        // === METHOD INTROSPECTION TESTS ===
        // Tests for method discovery and metadata

        addOutputVerificationTest("Method Discovery",
                        passPath + "methodDiscovery.mt");
        addOutputVerificationTest("Method Modifiers",
                        passPath + "methodModifiers.mt");
        addOutputVerificationTest("Method Parameters",
                        passPath + "methodParameters.mt");
        addOutputVerificationTest("Method Parameter Count Excludes This (MYT-214)",
                        passPath + "getParameterCountExcludesThis.mt");
        addOutputVerificationTest("Method Return Types",
                        passPath + "methodReturnTypes.mt");

        // === CONSTRUCTOR INTROSPECTION TESTS ===
        // Tests for constructor discovery and metadata

        addOutputVerificationTest("Constructor Discovery",
                        passPath + "constructorDiscovery.mt");
        addOutputVerificationTest("Constructor Parameters",
                        passPath + "constructorParameters.mt");

        // === MODIFIER UTILITY TESTS ===
        // Tests for Modifier class utilities

        addOutputVerificationTest("Modifier Constants",
                        passPath + "modifierConstants.mt");
        addOutputVerificationTest("Modifier Utilities",
                        passPath + "modifierUtilities.mt");

        // === INHERITANCE REFLECTION TESTS ===
        // Tests for reflection on inherited members

        addOutputVerificationTest("Inheritance Reflection",
                        passPath + "inheritanceReflection.mt");
        addOutputVerificationTest("Superclass Reflection",
                        passPath + "superclassReflection.mt");

        // === INTERFACE REFLECTION TESTS ===
        // Tests for interface introspection

        addOutputVerificationTest("Interface Reflection",
                        passPath + "interfaceReflection.mt");

        // === GENERIC CLASS REFLECTION TESTS ===
        // Tests for reflection on generic classes

        addOutputVerificationTest("Generic Class Reflection",
                        passPath + "genericClassReflection.mt");

        // === PARAMETERIZED TYPE REFLECTION TESTS (MYT-40) ===
        // Tests that Class.forName("Box<Int>") and getTypeArguments() surface
        // the reified type arguments of closed parameterized generic classes.

        addOutputVerificationTest("Get Type Arguments Basic",
                        passPath + "getTypeArgumentsBasic.mt");
        addOutputVerificationTest("Get Type Arguments Are Classes",
                        passPath + "getTypeArgumentsAreClasses.mt");
        addOutputVerificationTest("Get Type Arguments Multiple Params",
                        passPath + "getTypeArgumentsMultipleParams.mt");
        addOutputVerificationTest("Get Type Arguments Aligned With Parameters",
                        passPath + "getTypeArgumentsAlignedWithParameters.mt");
        addOutputVerificationTest("Get Type Arguments Empty For Open",
                        passPath + "getTypeArgumentsEmptyForOpen.mt");
        addOutputVerificationTest("Get Type Arguments Empty For Non Generic",
                        passPath + "getTypeArgumentsEmptyForNonGeneric.mt");
        addOutputVerificationTest("Class Get Name Parameterized",
                        passPath + "classGetNameParameterized.mt");
        addOutputVerificationTest("Class Get Name Nested",
                        passPath + "classGetNameNested.mt");
        addOutputVerificationTest("Open Vs Closed Not Equal",
                        passPath + "openVsClosedNotEqual.mt");
        addOutputVerificationTest("For Name Identity Convergence",
                        passPath + "forNameIdentityConvergence.mt");
        addOutputVerificationTest("Get Class Name Still Raw",
                        passPath + "getClassNameStillRaw.mt");

        // Box<T>-centric coverage — drives the parser, interning, and
        // nested-generic code paths through a single shared generic class.
        addOutputVerificationTest("Box Template Reflection",
                        passPath + "boxTemplateReflection.mt");
        addOutputVerificationTest("Box Multiple Primitives",
                        passPath + "boxMultiplePrimitives.mt");
        addOutputVerificationTest("Box Of Box",
                        passPath + "boxOfBox.mt");
        addOutputVerificationTest("Box User Class",
                        passPath + "boxUserClass.mt");

        // === INVOCATION TESTS ===
        // Tests for method invocation and constructor invocation via reflection

        addOutputVerificationTest("Reflection Invocation",
                        passPath + "reflectionInvocation.mt");
        addOutputVerificationTest("New Instance With Multiple Args",
                        passPath + "newInstanceWithMultipleArgs.mt");

        // === MYT-111 REGRESSION TESTS ===
        // Exception propagation across reflective invocation boundaries.
        addOutputVerificationTest("Reflect Invoke Method Throws Caught By Caller",
                        passPath + "reflectInvokeMethodThrowsCaughtByCaller.mt");
        addOutputVerificationTest("Reflect New Instance Throws Caught By Caller",
                        passPath + "reflectNewInstanceThrowsCaughtByCaller.mt");
        // MYT-643: the reflective call's handler search stops at the call,
        // so the frames below it are unwound once, by the caller's loop
        // (stack objects released once, a finally run once), and an
        // uncaught exception keeps the location it was thrown at.
        addOutputVerificationTest("MYT-643 Reflect Invoke Catch Below Boundary Keeps Frames",
                        passPath + "reflectInvokeCatchBelowBoundaryKeepsFrames.mt");
        addOutputVerificationTest("MYT-643 Reflect Invoke Finally Below Boundary Runs Once",
                        passPath + "reflectInvokeFinallyBelowBoundaryRunsOnce.mt");
        addTestFromFile("MYT-643 Reflect Invoke Uncaught Keeps Throw Site",
                        errorPath + "reflectInvokeUncaughtKeepsThrowSite.mt", TestType::ERROR_EXPECTED,
                        "reflectInvokeUncaughtKeepsThrowSite.mt:12:9");

        // === FIELD GET/SET TESTS ===
        // Round-trip and static-write paths (Field.get/set; MYT-553: statics
        // through a null receiver). The wrong-type write that used to succeed
        // silently is now the error fixture fieldSetTypeChecked.mt.
        addOutputVerificationTest("Field Get Set Instance",
                        passPath + "fieldGetSetInstance.mt");
        addOutputVerificationTest("Static Field Set",
                        passPath + "staticFieldSet.mt");

        // === ACCESSIBLE OBJECT TESTS ===
        addOutputVerificationTest("Set Accessible Round Trip",
                        passPath + "setAccessibleRoundTrip.mt");

        // === INTERFACE METHOD REFLECTION ===
        addOutputVerificationTest("Interface Method Reflection",
                        passPath + "interfaceMethodReflection.mt");

        // === ANNOTATION REFLECTION - DEPTH ===
        addOutputVerificationTest("Class Get Annotation Missing Returns Null",
                        passPath + "classGetAnnotationMissingReturnsNull.mt");
        addOutputVerificationTest("Method Get Annotations Array",
                        passPath + "methodGetAnnotationsArray.mt");
        addOutputVerificationTest("Constructor Get Annotations Array",
                        passPath + "constructorGetAnnotationsArray.mt");
        addOutputVerificationTest("Annotation Typed Params All Variants",
                        passPath + "annotationTypedParamsAllVariants.mt");
        addOutputVerificationTest("Meta Annotation Read Params",
                        passPath + "metaAnnotationReadParams.mt");

        // === OBJECT-BASED REFLECTION API TESTS ===
        // Tests for simplified reflection using Object as universal type

        addOutputVerificationTest("Object Reflection API",
                        passPath + "objectReflectionApi.mt");

        // === ANNOTATION REFLECTION TESTS ===
        // Tests for annotation introspection

        addOutputVerificationTest("Annotation Reflection",
                        passPath + "annotationReflection.mt");

        // === ERROR TESTS ===
        // Tests for proper error handling in reflection. MYT-538 pinned each
        // message (text only, never an MT-E code).

        addTestFromFile("Class Not Found Error",
                        errorPath + "classNotFound.mt",
                        TestType::ERROR_EXPECTED,
                        "Class not found: NonExistentClass");
        addTestFromFile("For Name Invalid Parameterized",
                        errorPath + "forNameInvalidParameterized.mt",
                        TestType::ERROR_EXPECTED,
                        "Class not found: NotAType");
        addTestFromFile("Field Not Found Error",
                        errorPath + "fieldNotFound.mt",
                        TestType::ERROR_EXPECTED,
                        "Field not found: nonExistentField");
        addTestFromFile("Method Not Found Error",
                        errorPath + "methodNotFound.mt",
                        TestType::ERROR_EXPECTED,
                        "Method not found: nonExistentMethod");
        addTestFromFile("Private Method Access Error",
                        errorPath + "privateMethodAccess.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot invoke non-public method 'hidden'");
        addTestFromFile("Invoke With Wrong Arity Error",
                        errorPath + "invokeWithWrongArity.mt",
                        TestType::ERROR_EXPECTED,
                        "Adder.add(int, int) takes 2 argument(s), got 1");  // MYT-550

        // === EDGE CASE TESTS - private fields / inherited methods / null forName ===
        addOutputVerificationTest("Reflect Private Field",
                        passPath + "reflectPrivateField.mt");
        addOutputVerificationTest("Reflect Inherited Methods",
                        passPath + "reflectInheritedMethods.mt");

        addTestFromFile("Reflect ForName Null Error",
                        errorPath + "reflectForNameNull.mt",
                        TestType::ERROR_EXPECTED,
                        "requires className to be a string");

        // === MYT-599: array type arguments (`Box<Num[]>`) ===
        addOutputVerificationTest("MYT-599 Array Type Arg Reflection",
                        passPath + "myt599ArrayTypeArgReflection.mt");
        // MYT-600 flipped this from an error pin to a pass test (array mirrors).
        addOutputVerificationTest("MYT-599 GetTypeArguments On Array Arg",
                        passPath + "myt599GetTypeArgumentsArrayArg.mt");

        // === MYT-600: Class mirrors for array types ===
        addOutputVerificationTest("MYT-600 Array Class ForName And Component Type",
                        passPath + "myt600ArrayClassForName.mt");
        addOutputVerificationTest("MYT-600 Array Class Identity And Names",
                        passPath + "myt600ArrayClassIdentity.mt");
        addOutputVerificationTest("MYT-600 Array Class Members",
                        passPath + "myt600ArrayClassMembers.mt");
        addOutputVerificationTest("MYT-600 Array Class Assignability",
                        passPath + "myt600ArrayClassAssignability.mt");
        // MYT-544 flipped this from an error pin (primitives had no mirror).
        addOutputVerificationTest("MYT-544 Array Component Primitive",
                        passPath + "myt544ArrayComponentPrimitive.mt");
        addTestFromFile("MYT-600 Array Class Has No Fields",
                        errorPath + "myt600ArrayGetField.mt",
                        TestType::ERROR_EXPECTED,
                        "Field not found: length");
        addTestFromFile("MYT-600 Array Class Has No Constructors",
                        errorPath + "myt600ArrayGetConstructor.mt",
                        TestType::ERROR_EXPECTED,
                        "Constructor not found with 0 parameters");
        addTestFromFile("MYT-600 Array Class Unknown Element",
                        errorPath + "myt600ArrayForNameUnknownElement.mt",
                        TestType::ERROR_EXPECTED,
                        "Class not found: Nope");

        setupMyt538Tests();
        setupMyt541Tests();
        setupMyt542Tests();
        setupMyt543Tests();
        setupMyt544Tests();
        setupMyt546Tests();
        setupMyt547Tests();
        setupMyt548Tests();
        setupMyt549Tests();
        setupMyt550Tests();
        setupMyt551Tests();
        setupMyt552Tests();
        setupMyt553Tests();
        setupMyt554Tests();
        setupMyt555Tests();
        setupMyt556Tests();
        setupMyt557Tests();
        setupMyt558Tests();
        setupMyt561Tests();
        setupMyt651Tests();
        setupMyt656Tests();
        setupMyt659Tests();
        setupMyt653Tests();
        setupMyt717Tests();
        setupMyt647Tests();
        setupMyt718Tests();
    }

    void ReflectionTestSuite::setupMyt544Tests()
    {
        // === MYT-544: interfaces ===
        addOutputVerificationTest("MYT-544 Interface Mirror Methods", passPath + "myt544InterfaceMirrorMethods.mt");
        addOutputVerificationTest("MYT-544 Interface Annotations", passPath + "myt544InterfaceAnnotations.mt");
        addOutputVerificationTest("MYT-544 forName Closed With Interface Arg",
                                  passPath + "myt544ForNameClosedWithInterfaceArg.mt");
        addOutputVerificationTest("MYT-544 isAssignableFrom Interface Transitive",
                                  passPath + "myt544IsAssignableFromInterfaceTransitive.mt");

        // === MYT-544: arrays, primitives, value classes ===
        addOutputVerificationTest("MYT-544 Array Mirror", passPath + "myt544ArrayMirror.mt");
        addOutputVerificationTest("MYT-544 Primitive Mirror", passPath + "myt544PrimitiveMirror.mt");
        addOutputVerificationTest("MYT-544 Boxed Unboxed Relation", passPath + "myt544BoxedUnboxedRelation.mt");
        addOutputVerificationTest("MYT-544 Value Class Predicate", passPath + "myt544ValueClassPredicate.mt");
        addOutputVerificationTest("MYT-544 isInstance Value Class", passPath + "myt544IsInstanceValueClass.mt");

        // === MYT-544: type parameters ===
        addOutputVerificationTest("MYT-544 Type Parameter Bounds", passPath + "myt544TypeParameterBounds.mt");
        addOutputVerificationTest("MYT-740 Several Bounds Of One Type Parameter",
                                  passPath + "severalBoundsGetBounds.mt");
        addMtcRoundTripTest("MYT-740 Several Bounds Of One Type Parameter (.mtc)",
                            passPath + "severalBoundsGetBounds.mt");

        // === MYT-544: instantiation, errors ===
        addOutputVerificationTest("MYT-544 newInstance Rejected", passPath + "myt544NewInstanceRejected.mt");
        addTestFromFile("MYT-544 forName Unknown Array Element",
                        errorPath + "myt544ForNameUnknownArrayElement.mt",
                        TestType::ERROR_EXPECTED,
                        "Class not found: Nope");

        // === MYT-544: JIT / OSR tiers ===
        addOutputVerificationTest("MYT-544 isInstance Hot Loop", passPath + "myt544IsInstanceHotLoop.mt");
    }

    void ReflectionTestSuite::setupMyt546Tests()
    {
        // === MYT-546: member types as Class ===
        addOutputVerificationTest("MYT-546 Field Type Is Class", passPath + "myt546FieldTypeIsClass.mt");
        addOutputVerificationTest("MYT-546 Method Return Type Is Class",
                                  passPath + "myt546MethodReturnTypeIsClass.mt");
        addOutputVerificationTest("MYT-546 Parameter Types Are Classes",
                                  passPath + "myt546ParameterTypesAreClasses.mt");
        addOutputVerificationTest("MYT-546 Interfaces Are Classes", passPath + "myt546InterfacesAreClasses.mt");
        addOutputVerificationTest("MYT-546 Method Type Parameters", passPath + "myt546MethodTypeParameters.mt");

        // === MYT-546: names, toString, the lib's file layout ===
        addOutputVerificationTest("MYT-546 Class toString", passPath + "myt546ClassToString.mt");
        addOutputVerificationTest("MYT-546 Import Only Field.mt", passPath + "myt546ImportOnlyFieldMt.mt");
    }

    void ReflectionTestSuite::setupMyt653Tests()
    {
        // === MYT-653: Promise<X> member types are the built-in Promise class ===
        addOutputVerificationTest("MYT-653 Promise Member Types", passPath + "myt653PromiseMemberTypes.mt");
        addMtcRoundTripTest("MYT-653 Promise Member Types (.mtc)", passPath + "myt653PromiseMemberTypes.mt");
        addOutputVerificationTest("MYT-653 Promise isInstance", passPath + "myt653PromiseIsInstance.mt");
        addOutputVerificationTest("MYT-653 A Declared Promise Class Wins",
                                  passPath + "myt653UserPromiseClassWins.mt");

        // === MYT-724, MYT-725: a promise has a mirror and is an argument ===
        addOutputVerificationTest("MYT-724 getClass Of A Promise", passPath + "myt724PromiseGetClass.mt");
        addMtcRoundTripTest("MYT-724 getClass Of A Promise (.mtc)", passPath + "myt724PromiseGetClass.mt");
        addOutputVerificationTest("MYT-724 A Declared Promise Class Keeps Its Own Rules",
                                  passPath + "myt724UserPromiseClass.mt");
        addOutputVerificationTest("MYT-725 A Promise As An Invoke Argument", passPath + "myt725InvokePromiseArgument.mt");
        addMtcRoundTripTest("MYT-725 A Promise As An Invoke Argument (.mtc)",
                            passPath + "myt725InvokePromiseArgument.mt");
    }

    void ReflectionTestSuite::setupMyt717Tests()
    {
        // === MYT-717: getClass() on null is an exception of the program ===
        addOutputVerificationTest("MYT-717 getClass On Null Is Caught", passPath + "myt717GetClassOnNull.mt");
        addMtcRoundTripTest("MYT-717 getClass On Null Is Caught (.mtc)", passPath + "myt717GetClassOnNull.mt");
        addOutputVerificationTest("MYT-717 getClass On Null In Hot Code", passPath + "myt717GetClassOnNullHot.mt");
        addTestFromFile("MYT-717 getClass On Null Uncaught", errorPath + "myt717GetClassOnNullUncaught.mt",
                        TestType::ERROR_EXPECTED, "NullPointerException");
    }

    void ReflectionTestSuite::setupMyt547Tests()
    {
        // === MYT-547: one Class for every receiver kind (canaries flipped in setupMyt538Tests) ===
        addOutputVerificationTest("MYT-547 getClass Array", passPath + "getClassArray.mt");
        addOutputVerificationTest("MYT-547 getClass Boxed Primitive", passPath + "getClassBoxedPrimitive.mt");
        addOutputVerificationTest("MYT-547 getClass Value Class", passPath + "getClassValueClass.mt");
        addOutputVerificationTest("MYT-547 getClass Receiver Static Types",
                                  passPath + "getClassReceiverStaticTypes.mt");
        addOutputVerificationTest("MYT-547 getClass Lambda Mirror", passPath + "getClassLambdaMirror.mt");

        // === MYT-547: JIT / OSR tiers ===
        addOutputVerificationTest("MYT-547 getClass Hot Loop", passPath + "getClassHotLoop.mt");

        // === MYT-547: missing lib/reflect at run time is catchable (compile time: ClassTestSuite) ===
        addOutputVerificationTest("MYT-547 getClass Missing Reflect Catchable",
                                  passPath + "getClassMissingReflectCatchable.mt");

        // === MYT-547: lib/mtest names exceptions by getClass() ===
        addOutputVerificationTest("MYT-547 mtest ExceptionName", passPath + "mtestExceptionName.mt");
    }

    void ReflectionTestSuite::setupMyt549Tests()
    {
        // === MYT-549: the resolved interop entry (cross-library cases: LibraryTestSuite) ===
        addOutputVerificationTest("MYT-549 Invoke In Hot Loop JIT Parity", passPath + "invokeInHotLoopJitParity.mt");
        addOutputVerificationTest("MYT-549 Invoke Native Object Method", passPath + "invokeNativeObjectMethod.mt");
    }

    void ReflectionTestSuite::addCanary(bool fixed, const std::string& name, const std::string& file,
                                        const std::string& today)
    {
        if (fixed)
        {
            addOutputVerificationTest(name, passPath + file);
        }
        else
        {
            addSkippedTest(name, "canary, fails today: " + today + ". Fixture: " + passPath + file);
        }
    }

    void ReflectionTestSuite::setupMyt538Tests()
    {
        // === MYT-538: pins (today's behaviour the reflection rewrite keeps) ===
        // The setAccessible round trip is pinned by setAccessibleRoundTrip.mt.
        addOutputVerificationTest("MYT-538 Invoke Async Returns Promise",
                        passPath + "invokeAsyncReturnsPromise.mt");
        addOutputVerificationTest("MYT-538 Declared Method Order",
                        passPath + "declaredMethodOrder.mt");
        addOutputVerificationTest("MYT-538 Synthetic Members Hidden",
                        passPath + "syntheticMembersHidden.mt");
        // Flipped on purpose by MYT-552 (InvocationTargetException; it was
        // invokeTargetExceptionUnwrapped.mt).
        addOutputVerificationTest("MYT-538 Invoke Target Exception Wrapped",
                        passPath + "invokeTargetExceptionWrapped.mt");

        // === MYT-538: canaries (flip the story's flag when it lands) ===
        constexpr bool kMyt541Fixed = true;   // typed, catchable reflection exceptions
        constexpr bool kMyt542Fixed = true;   // declaring class, inherited members
        constexpr bool kMyt543Fixed = true;   // one mirror per type
        constexpr bool kMyt544Fixed = true;   // interfaces as mirrors
        constexpr bool kMyt546Fixed = true;   // real types
        constexpr bool kMyt547Fixed = true;   // getClass everywhere
        constexpr bool kMyt550Fixed = true;   // exact invocation
        constexpr bool kMyt551Fixed = true;   // closed generic construction
        constexpr bool kMyt554Fixed = true;   // annotation API completeness
        constexpr bool kMyt647Fixed = true;   // async invoke result is a Promise of a Promise
        constexpr bool kMyt716Fixed = true;   // async invoke that suspends on a pending await

        addCanary(kMyt543Fixed, "MYT-543 Mirror Identity getClass", "mirrorIdentityGetClass.mt",
                  "every forName/getClass call builds a new Class wrapper, so == is false");
        addCanary(kMyt542Fixed, "MYT-542 Declaring Class Inherited", "declaringClassInherited.mt",
                  "the declaring-class natives return the class the member was looked up on");
        addCanary(kMyt542Fixed, "MYT-542 getFields Includes Inherited", "getFieldsIncludesInherited.mt",
                  "getFields() lists the class's own fields only");
        addCanary(kMyt550Fixed, "MYT-550 Invoke Same Arity Overload", "invokeSameArityOverload.mt",
                  "invoke re-resolves by name and argument count and runs show(int)");
        addCanary(kMyt550Fixed, "MYT-550 Invoke Static Via Null", "invokeStaticViaNull.mt",
                  "invoke(null, ...) does not compile: the instance parameter is not nullable");
        addCanary(kMyt550Fixed, "MYT-550 Invoke On Value Class Receiver", "invokeOnValueClassReceiver.mt",
                  "__reflect_invokeMethod requires instance to be an object");
        addCanary(kMyt544Fixed, "MYT-544 forName Interface", "forNameInterface.mt",
                  "Class not found: Drawable (forName searches classes only)");
        addCanary(kMyt544Fixed, "MYT-544 isInterface True For Interface", "isInterfaceTrueForInterface.mt",
                  "Class not found: Drawable; __reflect_isInterface is always false");
        addCanary(kMyt544Fixed, "MYT-544 isAssignableFrom Interface", "isAssignableFromInterface.mt",
                  "Class not found: Drawable; isAssignableFrom walks superclasses only");
        addCanary(kMyt541Fixed, "MYT-541 Catch No Such Method", "catchNoSuchMethod.mt",
                  "Method not found: absent escapes the script catch (a C++ RuntimeException)");
        addCanary(kMyt546Fixed, "MYT-546 Method isGeneric Only When Type Params",
                  "methodIsGenericOnlyWhenTypeParams.mt",
                  "isGeneric() is true for any method with a parameter or a return type");
        addCanary(kMyt554Fixed, "MYT-554 Annotation getName", "annotationGetName.mt",
                  "Annotation.getName() returns an empty string");
        addCanary(kMyt554Fixed, "MYT-554 Field getAnnotations List", "fieldGetAnnotationsList.mt",
                  "Field has no getAnnotations() (compile error)");
        addCanary(kMyt547Fixed, "MYT-547 getClass With Object Lib Imported", "getClassWithObjectLibImported.mt",
                  "lib/Object.mt's getClass(): string body runs instead of the native path");
        addCanary(kMyt547Fixed, "MYT-547 getClass On Lambda", "getClassOnLambda.mt",
                  "getClass() on a lambda calls the lambda: Lambda expects 1 arguments but got 0");
        addCanary(kMyt551Fixed, "MYT-551 newInstance Closed Generic Keeps Type Args",
                  "newInstanceClosedGenericKeepsTypeArgs.mt",
                  "the object is created by its raw class name: Box, not closed");
        addCanary(kMyt647Fixed, "MYT-647 Invoke Async Await Gives Value",
                  "invokeAsyncAwaitGivesValue.mt",
                  "one await gives the method's own Promise: Cannot cast primitive type to Payload");
        addCanary(kMyt716Fixed, "MYT-716 Invoke Async Suspends And Resumes", "invokeAsyncSuspendsResumes.mt",
                  "the body never resumes (HEAD) or resumes with a wrong local: the resumed stack tail is not rebased");
    }

    void ReflectionTestSuite::setupMyt541Tests()
    {
        // === MYT-541: each failure kind is caught by its own type ===
        addOutputVerificationTest("MYT-541 Catch No Such Field", passPath + "catchNoSuchField.mt");
        addOutputVerificationTest("MYT-541 Catch Illegal Access Private Field",
                                  passPath + "catchIllegalAccessPrivateField.mt");
        addOutputVerificationTest("MYT-541 Catch Instantiation Abstract",
                                  passPath + "catchInstantiationAbstract.mt");
        addOutputVerificationTest("MYT-541 Catch Class Not Found Typed", passPath + "catchClassNotFoundTyped.mt");

        // === MYT-541: the hierarchy (ReflectiveOperationException, RuntimeException) ===
        addOutputVerificationTest("MYT-541 Catch Reflective Base", passPath + "catchReflectiveBase.mt");
        addOutputVerificationTest("MYT-541 Catch Runtime Typed", passPath + "catchRuntimeTyped.mt");

        // === MYT-541: JIT / OSR tiers ===
        addOutputVerificationTest("MYT-541 Catch No Such Method Hot Loop",
                                  passPath + "catchNoSuchMethodHotLoop.mt");

        // === MYT-541: fallback chain when the exception classes are not loaded ===
        // MYT-555: host-driven (setupMyt555Tests): a script can no longer call
        // reflection without importing lib/reflect, which loads them.
    }

    void ReflectionTestSuite::setupMyt542Tests()
    {
        // === MYT-542: declaring class (the canaries flipped above cover the inherited case) ===
        addOutputVerificationTest("MYT-542 Declaring Class Override", passPath + "declaringClassOverride.mt");

        // === MYT-542: one mirror per (declaring class, definition) ===
        addOutputVerificationTest("MYT-542 Member Identity Across Subclass",
                                  passPath + "memberIdentityAcrossSubclass.mt");
        addOutputVerificationTest("MYT-542 Overloads Distinct Members", passPath + "overloadsDistinctMembers.mt");

        // === MYT-542: inherited members ===
        addOutputVerificationTest("MYT-542 getFields Shadowing", passPath + "getFieldsShadowing.mt");
        addOutputVerificationTest("MYT-542 Inherited Static Invoke Via Subclass",
                                  passPath + "inheritedStaticInvokeViaSubclass.mt");
    }

    void ReflectionTestSuite::setupMyt543Tests()
    {
        // === MYT-543: == compares mirrors (the canary flipped above covers getClass) ===
        addOutputVerificationTest("MYT-543 Mirror Identity Members", passPath + "mirrorIdentityMembers.mt");
        addOutputVerificationTest("MYT-543 Mirror Identity Closed Generic", passPath + "mirrorIdentityClosedGeneric.mt");

        // === MYT-543: mirrors cannot be forged ===
        addTestFromFile("MYT-543 Member Constructor Private",
                        errorPath + "memberConstructorPrivate.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access private constructor 'Field constructor' of class 'Field'");
        addTestFromFile("MYT-543 Forged Mirror Rejected",
                        errorPath + "forgedMirrorRejected.mt",
                        TestType::ERROR_EXPECTED,
                        "Forged reflection mirror: this Field was not created by reflection");

        // === MYT-499: supertype mirrors carry no nullability ===
        addOutputVerificationTest("MYT-499 Nullable Supertype Mirrors",
                        passPath + "myt499NullableSupertypeMirrors.mt");
        addOutputVerificationTest("MYT-749 Nullable Argument Mirrors",
                        passPath + "nullableArgumentMirrors.mt");
        addMtcRoundTripTest("MYT-749 Nullable Argument Mirrors (.mtc)",
                        passPath + "nullableArgumentMirrors.mt");

        // MYT-686: the target of MYT-693, asyncCanaries::kDetach.
        if (asyncCanaries::kDetach) addOutputVerificationTest("MYT-686 Reflective Calls Overlap", passPath + "reflectiveCallsOverlap.mt");
        else addSkippedTest("MYT-686 Reflective Calls Overlap", "canary, fails today: one call after the other (MYT-693). Fixture: reflection/pass/reflectiveCallsOverlap.mt");
    }
}
