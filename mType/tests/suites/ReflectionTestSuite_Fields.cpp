#include "ReflectionTestSuite.hpp"

// MYT-553: Field.get / Field.set for statics of any type, a type-checked set,
// final and access rules, value-class receivers. Every test runs with and
// without the JIT.
namespace tests::testSuite
{
    using namespace testFramework;

    void ReflectionTestSuite::setupMyt553Tests()
    {
        // === MYT-553: statics of any type through get(null) / set(null, v) ===
        addOutputVerificationTest("MYT-553 Static Field Get Set All Types",
                                  passPath + "staticFieldGetSetAllTypes.mt");
        addMtcRoundTripTest("MYT-553 Static Field Get Set All Types (.mtc)",
                            passPath + "staticFieldGetSetAllTypes.mt");

        // === MYT-553: receivers and values ===
        addOutputVerificationTest("MYT-553 Field Get On Value Class", passPath + "fieldGetOnValueClass.mt");
        addOutputVerificationTest("MYT-553 Field Set Coercion", passPath + "fieldSetCoercion.mt");

        // === MYT-553: access and final rules (D1) ===
        addOutputVerificationTest("MYT-553 Protected Field Modifiers", passPath + "protectedFieldModifiers.mt");
        addMtcRoundTripTest("MYT-553 Protected Field Modifiers (.mtc)", passPath + "protectedFieldModifiers.mt");
        addOutputVerificationTest("MYT-553 Field Set Final With Accessible",
                                  passPath + "fieldSetFinalWithAccessible.mt");

        // === MYT-553: JIT / OSR parity ===
        addOutputVerificationTest("MYT-553 Field Get Set Hot Loop", passPath + "fieldGetSetHotLoop.mt");
        addOutputVerificationTest("MYT-745 Refused Field Sets In A Hot Loop", passPath + "myt745FieldSetErrorsHot.mt");

        // === MYT-553: errors raised before the field is touched ===
        addTestFromFile("MYT-553 Field Set Type Checked", errorPath + "fieldSetTypeChecked.mt",
                        TestType::ERROR_EXPECTED, "Cannot set field Box.n of type int to Tag");
        addTestFromFile("MYT-553 Field Set Final Rejected", errorPath + "fieldSetFinalRejected.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot modify final field Box.id. Call setAccessible(true) first.");
        addTestFromFile("MYT-553 Static Final Field Set Rejected", errorPath + "staticFieldSetFinalRejected.mt",
                        TestType::ERROR_EXPECTED, "Cannot modify static final field Limits.MAX");
        addTestFromFile("MYT-553 Field Set On Value Class", errorPath + "fieldSetOnValueClass.mt",
                        TestType::ERROR_EXPECTED, "Cannot set field Vec.x on a value object");
        addTestFromFile("MYT-553 Field Get Private Without Accessible",
                        errorPath + "fieldGetPrivateWithoutAccessible.mt", TestType::ERROR_EXPECTED,
                        "Cannot access private field. Call setAccessible(true) first.");
        addTestFromFile("MYT-553 Field Get Null Receiver", errorPath + "fieldGetNullReceiver.mt",
                        TestType::ERROR_EXPECTED, "Cannot read instance field Box.n on null");
        addTestFromFile("MYT-553 Field Wrong Receiver", errorPath + "fieldWrongReceiver.mt",
                        TestType::ERROR_EXPECTED, "Receiver of type Other is not an instance of Box (Box.n)");
        addTestFromFile("MYT-553 Field Set Null To Non-Nullable", errorPath + "fieldSetNullToNonNullable.mt",
                        TestType::ERROR_EXPECTED, "Cannot set field Box.label of type Label to null");
    }
}
