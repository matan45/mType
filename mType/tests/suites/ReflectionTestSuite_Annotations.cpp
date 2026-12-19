#include "ReflectionTestSuite.hpp"

// MYT-554: the annotation surface on every target, @Inherited, typed
// instances and Class-valued accessors. Every test runs with and without the
// JIT; the .mtc runs check AC7 (results identical from bytecode).
namespace tests::testSuite
{
    using namespace testFramework;

    void ReflectionTestSuite::setupMyt554Tests()
    {
        // === MYT-554: names and getAnnotations() on every target (canaries flipped in setupMyt538Tests) ===
        addOutputVerificationTest("MYT-554 Annotation getName All Targets", passPath + "annotationGetNameAllTargets.mt");
        addOutputVerificationTest("MYT-554 Method getAnnotations List", passPath + "methodGetAnnotationsList.mt");

        // === MYT-554: @Inherited along the superclass chain ===
        addOutputVerificationTest("MYT-554 Annotation Inherited Honored", passPath + "annotationInheritedHonored.mt");
        addMtcRoundTripTest("MYT-554 Annotation Inherited Honored (.mtc)", passPath + "annotationInheritedHonored.mt");
        addOutputVerificationTest("MYT-554 Annotation Not Inherited Without Meta",
                                  passPath + "annotationNotInheritedWithoutMeta.mt");

        // === MYT-554: typed instance and Class-valued accessors ===
        addOutputVerificationTest("MYT-554 Annotation Typed Object", passPath + "annotationTypedObject.mt");
        addMtcRoundTripTest("MYT-554 Annotation Typed Object (.mtc)", passPath + "annotationTypedObject.mt");
        addOutputVerificationTest("MYT-554 Annotation Class Value Accessors",
                                  passPath + "annotationClassValueAccessors.mt");
        addMtcRoundTripTest("MYT-554 Annotation Class Value Accessors (.mtc)",
                            passPath + "annotationClassValueAccessors.mt");

        // === MYT-554: retention (only SOURCE is stripped) and misses ===
        addOutputVerificationTest("MYT-554 Annotation Retention Visibility",
                                  passPath + "annotationRetentionVisibility.mt");
        addMtcRoundTripTest("MYT-554 Annotation Retention Visibility (.mtc)",
                            passPath + "annotationRetentionVisibility.mt");
        addOutputVerificationTest("MYT-554 Annotation Missing Returns Null", passPath + "annotationMissingReturnsNull.mt");
        addMtcRoundTripTest("MYT-554 Annotation Missing Returns Null (.mtc)", passPath + "annotationMissingReturnsNull.mt");

        // === MYT-554: JIT / OSR parity ===
        addOutputVerificationTest("MYT-554 Annotation API Hot Loop", passPath + "annotationApiHotLoop.mt");

        // === MYT-554: errors ===
        addTestFromFile("MYT-554 getClassValue Wrong Type", errorPath + "annotationGetClassValueWrongType.mt",
                        TestType::ERROR_EXPECTED, "parameter is not Class");
        addTestFromFile("MYT-554 getClassValue Missing Key", errorPath + "annotationGetClassValueMissingKey.mt",
                        TestType::ERROR_EXPECTED, "parameter not present");
        addTestFromFile("MYT-554 @Inherited On A Class", errorPath + "inheritedOnClass.mt",
                        TestType::ERROR_EXPECTED, "Annotation '@Inherited' cannot be applied to a CLASS");
    }

    void ReflectionTestSuite::setupMyt651Tests()
    {
        // === MYT-651: interface method facts (the canary and the corpus are in setupMyt548Tests) ===
        addOutputVerificationTest("MYT-651 Interface Method Retention", passPath + "myt651InterfaceMethodRetention.mt");
        addMtcRoundTripTest("MYT-651 Interface Method Retention (.mtc)",
                            passPath + "myt651InterfaceMethodRetention.mt");
        addOutputVerificationTest("MYT-651 Interface Method Views", passPath + "myt651InterfaceMethodViews.mt");
        addMtcRoundTripTest("MYT-651 Interface Method Views (.mtc)", passPath + "myt651InterfaceMethodViews.mt");
    }
}
