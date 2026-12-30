#include "TypeCheckingTestSuite.hpp"
#include <array>
#include <string>
#include <vector>

namespace tests::testSuite
{
    using testFramework::TestType;

    // MYT-738: `+` with an object that is no sum is a string.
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
                        TestType::ERROR_EXPECTED, "cannot apply '+' to Bool and float");
        addTestFromFile("MYT-738 Compound Plus String Object", errorPath + "myt738CompoundPlusStringBox.mt",
                        TestType::ERROR_EXPECTED, "cannot assign string to float");
        addTestFromFile("MYT-738 String Object Plus Int As An Argument", errorPath + "myt738StringBoxPlusArgument.mt",
                        TestType::ERROR_EXPECTED, "expects int but got string");
        addTestFromFile("MYT-738 String Object Plus Int As A Result", errorPath + "myt738StringBoxPlusReturn.mt",
                        TestType::ERROR_EXPECTED, "expected int but got string");

        addOutputVerificationTest("MYT-738 Object Plus Anything Is A String", passPath + "myt738ObjectPlus.mt");
        addMtcRoundTripTest("MYT-738 Object Plus Anything Is A String (.mtc)", passPath + "myt738ObjectPlus.mt");
        for (const auto& [name, fixture, message] : std::vector<std::array<std::string, 3>>{
                 {"Object Plus Float", "myt738ObjectPlusFloat", "cannot assign string to float"},
                 {"Object Plus Int", "myt738ObjectPlusInt", "cannot assign string to int"},
                 {"Object Plus Bool", "myt738ObjectPlusBool", "cannot assign string to bool"},
                 {"Object Plus Object", "myt738ObjectPlusObject", "cannot assign string to int"},
                 {"Compound Plus Object", "myt738CompoundPlusObject", "cannot assign string to float"},
                 {"Object Plus Float As An Argument", "myt738ObjectPlusArgument", "expects float but got string"},
                 {"Object Plus Int As A Result", "myt738ObjectPlusReturn", "expected int but got string"},
                 {"Object Plus Int As An Element", "myt738ObjectPlusElement", "cannot assign string to int"},
                 {"Interface Plus Int", "myt738InterfacePlusInt", "cannot assign string to int"},
                 {"Bounded Type Parameter Plus Int", "myt738BoundedPlusInt", "expected int but got string"},
                 // A Bool or String object has no operator its primitive lacks.
                 {"Bool Object Plus Bool Object", "myt738BoolBoxPlusBoolBox", "cannot apply '+' to Bool and Bool"},
                 {"Bool Plus Bool Object", "myt738BoolPlusBoolBox", "cannot apply '+' to bool and Bool"},
                 {"Compound Plus Bool", "myt738CompoundPlusBoolBox", "cannot apply '+' to Bool and bool"},
                 {"String Object Minus String", "myt738StringBoxMinus", "cannot apply '-' to String and string"},
                 {"Bool Object Times Int", "myt738BoolBoxTimesInt", "cannot apply '*' to Bool and int"}})
        {
            addTestFromFile("MYT-738 " + name, errorPath + fixture + ".mt", TestType::ERROR_EXPECTED, message);
        }
    }
}
