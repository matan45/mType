#include "TypeCheckingTestSuite.hpp"
#include <array>
#include <string>
#include <vector>

namespace tests::testSuite
{
    using testFramework::TestType;

    // MYT-755: what an operator takes (types::OperatorTable). Operands that can
    // only fail used to compile, and an Object or a T was added on trust.
    void TypeCheckingTestSuite::addOperatorTableTests()
    {
        addOutputVerificationTest("MYT-755 What The Operators Take", passPath + "myt755OperatorTable.mt");
        addMtcRoundTripTest("MYT-755 What The Operators Take (.mtc)", passPath + "myt755OperatorTable.mt");

        for (const auto& [name, fixture, message] : std::vector<std::array<std::string, 3>>{
                 {"Object Plus Int", "myt755ObjectPlusInt",
                  "cannot apply '+' to Object and int. Object may or may not be a number: cast it, as in '(Int) x', or join texts, as in '\"\" + x'"},
                 {"Int Plus Object", "myt755IntPlusObject",
                  "cannot apply '+' to int and Object. Object may or may not be a number: cast it, as in '(Int) x'"},
                 {"Object Plus Object", "myt755ObjectPlusObject",
                  "cannot apply '+' to Object and Object. Object may or may not be a number: cast it, as in '(Int) x'"},
                 {"Object Minus Int", "myt755ObjectMinusInt",
                  "cannot apply '-' to Object and int. Object may or may not be a number: cast it, as in '(Int) x'"},
                 {"Object Less Object", "myt755ObjectLessObject",
                  "cannot apply '<' to Object and Object. Object may or may not be a number: cast it, as in '(Int) x'"},
                 {"Compound Object", "myt755CompoundObject",
                  "cannot apply '+' to Object and int. Object may or may not be a number: cast it, as in '(Int) x'"},
                 {"Bool Plus Object", "myt755BoolPlusObject",
                  "cannot apply '+' to bool and Object. Object may or may not be a number: cast it, as in '(Int) x'"},
                 {"Type Parameter Plus Int", "myt755TypeParameterPlusInt",
                  "cannot apply '+' to T and int. T may or may not be a number: cast it, as in '(Int) x'"},
                 {"Type Parameter Plus Type Parameter", "myt755TypeParameterPlusTypeParameter",
                  "cannot apply '+' to T and T. T may or may not be a number: cast it, as in '(Int) x'"},
                 {"Comparable Plus Int", "myt755ComparablePlusInt",
                  "cannot apply '+' to Comparable<Int> and int. Comparable<Int> may or may not be a number: cast it, as in '(Int) x'"},
                 {"Bool Less", "myt755BoolLess",
                  "cannot apply '<' to bool and bool"},
                 {"String Less", "myt755StringLess",
                  "cannot apply '<' to string and string"},
                 {"String Box Less", "myt755StringBoxLess",
                  "cannot apply '>=' to String and String"},
                 {"Objects Less", "myt755ObjectsLess",
                  "cannot apply '<' to Pt and Pt"},
                 {"Arrays Less", "myt755ArraysLess",
                  "cannot apply '<' to int[] and int[]"},
                 {"Object Minus", "myt755ObjectMinus",
                  "cannot apply '-' to Pt and int"},
                 {"Point Plus Array", "myt755PointPlusArray",
                  "cannot apply '+' to Pt and int[]"},
                 {"Bool Box Plus Int", "myt755BoolBoxPlusInt",
                  "cannot apply '+' to Bool and int"},
                 {"Int Box Equals String", "myt755IntBoxEqualsString",
                  "cannot apply '==' to Int and String"},
                 {"Int Box Not Equals Bool", "myt755IntBoxNotEqualsBool",
                  "cannot apply '!=' to Int and Bool"},
                 {"Float Bits", "myt755FloatBits",
                  "cannot apply '&' to float and int"},
                 {"Bool Bits", "myt755BoolBits",
                  "cannot apply '|' to Bool and Bool"},
                 {"Unary Plus Bool", "myt755UnaryPlusBool",
                  "The operand of '+' must be a number, not bool"},
                 {"Unary Plus Object", "myt755UnaryPlusObject",
                  "The operand of '+' must be a number, not Object"},
                 {"Negated Null", "myt755NegatedNull",
                  "The operand of '-' must be a number, not null"},
                 {"Complement Of Float", "myt755ComplementOfFloat",
                  "The operand of '~' must be an int, not float"},
                 {"Complement Of Float Box", "myt755ComplementOfFloatBox",
                  "The operand of '~' must be an int, not Float"}})
        {
            addTestFromFile("MYT-755 " + name, errorPath + fixture + ".mt", TestType::ERROR_EXPECTED, message);
        }
    }
}
