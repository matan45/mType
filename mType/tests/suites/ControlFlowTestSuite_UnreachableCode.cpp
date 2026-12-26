#include "ControlFlowTestSuite.hpp"
#include <string>

namespace tests::testSuite
{
    using namespace testFramework;

    // MYT-754: what never runs is checked like all other code and leaves none.
    // That it leaves none is checked by BytecodeOptimizationTestSuite.
    void ControlFlowTestSuite::addUnreachableCodeTests()
    {
        for (const std::string file : {"unreachableCode", "unreachableCodeTwin", "unreachableCaseVariable"})
        {
            addOutputVerificationTest("MYT-754 " + file, passPath + file + ".mt");
            addMtcRoundTripTest("MYT-754 " + file + " (.mtc)", passPath + file + ".mt");
        }

        // The place of the wrong assignment in each file.
        const struct
        {
            std::string file;
            std::string place;
        } wrongAssignments[] = {
            {"unreachableInFunction", "4:9"},
            {"unreachableInConstructor", "5:13"},
            {"unreachableInLambda", "7:9"},
            {"unreachableInFieldInitializer", "8:13"},
            {"unreachableInCase", "6:17"},
            {"unreachableInDefault", "8:17"},
            {"unreachableInMatch", "6:17"},
            {"unreachableInMatchDefault", "7:17"},
            {"unreachableAfterThrow", "6:9"},
            {"unreachableAfterBreak", "5:9"},
            {"unreachableAfterContinue", "6:9"},
            {"unreachableAtTopLevel", "4:5"},
            {"unreachableInFalseLoop", "3:9"},
            {"unreachableInFalseBranch", "3:9"},
        };
        for (const auto& [file, place] : wrongAssignments)
        {
            addTestFromFile("MYT-754 Checked: " + file, errorPath + file + ".mt", TestType::ERROR_EXPECTED,
                            file + ".mt:" + place + ": Type mismatch: cannot assign string to int");
        }
        addTestFromFile("MYT-754 Checked: unreachableBreak", errorPath + "unreachableBreak.mt",
                        TestType::ERROR_EXPECTED, "unreachableBreak.mt:4:5: Break outside of loop or switch");
    }
}
