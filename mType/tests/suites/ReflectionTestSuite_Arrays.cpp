#include "ReflectionTestSuite.hpp"

// MYT-557: reflective arrays (lib/reflect/Array.mt): Array::newInstance from
// a component Class, getLength, get and set with the conversions of
// Field.set and the checks of a compiled store. Every test runs with and
// without the JIT.
namespace tests::testSuite
{
    using namespace testFramework;

    void ReflectionTestSuite::setupMyt557Tests()
    {
        // === MYT-557: creation (AC1, AC4, AC5) ===
        addOutputVerificationTest("MYT-557 Array New Instance", passPath + "arrayNewInstance.mt");
        addMtcRoundTripTest("MYT-557 Array New Instance (.mtc)", passPath + "arrayNewInstance.mt");

        // === MYT-557: access and conversions (AC2) ===
        addOutputVerificationTest("MYT-557 Array Get Set", passPath + "arrayGetSet.mt");
        addMtcRoundTripTest("MYT-557 Array Get Set (.mtc)", passPath + "arrayGetSet.mt");

        // === MYT-557: subtype elements below and above 16 (AC6) ===
        addOutputVerificationTest("MYT-557 Array New Instance Subtype Elements",
                                  passPath + "arrayNewInstanceSubtypeElements.mt");

        // === MYT-557: JIT / OSR parity (AC7) ===
        addOutputVerificationTest("MYT-557 Array Get Set Hot Loop", passPath + "arrayGetSetHotLoop.mt");

        // === MYT-557: typed errors (AC3) ===
        addOutputVerificationTest("MYT-557 Array Errors Catchable", passPath + "arrayErrorsCatchable.mt");
        addTestFromFile("MYT-557 Array Set Wrong Type", errorPath + "arraySetWrongType.mt",
                        TestType::ERROR_EXPECTED, "Cannot set element of int[] to Tag");
        addTestFromFile("MYT-557 Array Index Out Of Bounds", errorPath + "arrayIndexOutOfBounds.mt",
                        TestType::ERROR_EXPECTED, "Array index out of bounds: 4 for array of size 4");
        addTestFromFile("MYT-557 Array API On Non-Array", errorPath + "arrayApiOnNonArray.mt",
                        TestType::ERROR_EXPECTED, "Array.getLength: Tag is not an array");
    }
}
