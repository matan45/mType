#include "TypeCheckingTestSuite.hpp"

namespace tests::testSuite
{
    using testFramework::TestType;

    // MYT-738: `+` with a String or Bool object that is no sum is a string.
    void TypeCheckingTestSuite::addTextOfPlusTests()
    {
        addOutputVerificationTest("MYT-738 String Object Plus Anything Is A String",
                        passPath + "myt738StringBoxPlus.mt");
        addMtcRoundTripTest("MYT-738 String Object Plus Anything Is A String (.mtc)",
                        passPath + "myt738StringBoxPlus.mt");
        addTestFromFile("MYT-738 String Object Plus Float", errorPath + "myt738StringBoxPlusFloat.mt",
                        TestType::ERROR_EXPECTED, "cannot assign string to float");
        addTestFromFile("MYT-738 Int Plus String Object", errorPath + "myt738IntPlusStringBox.mt",
                        TestType::ERROR_EXPECTED, "cannot assign string to int");
        addTestFromFile("MYT-738 Bool Object Plus Float", errorPath + "myt738BoolBoxPlusFloat.mt",
                        TestType::ERROR_EXPECTED, "cannot assign string to float");
        addTestFromFile("MYT-738 Compound Plus String Object", errorPath + "myt738CompoundPlusStringBox.mt",
                        TestType::ERROR_EXPECTED, "cannot assign string to float");
        addTestFromFile("MYT-738 String Object Plus Int As An Argument", errorPath + "myt738StringBoxPlusArgument.mt",
                        TestType::ERROR_EXPECTED, "expects int but got string");
        addTestFromFile("MYT-738 String Object Plus Int As A Result", errorPath + "myt738StringBoxPlusReturn.mt",
                        TestType::ERROR_EXPECTED, "expected int but got string");
    }
}
