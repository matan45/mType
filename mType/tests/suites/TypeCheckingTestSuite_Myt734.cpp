#include "TypeCheckingTestSuite.hpp"

namespace tests::testSuite
{
    using testFramework::TestType;

    // MYT-734: a primitive is no Object; only its box class converts to one.
    void TypeCheckingTestSuite::addPrimitiveToObjectTests()
    {
        addOutputVerificationTest("MYT-734 The Box Class Is An Object",
                        passPath + "myt734BoxClassToObject.mt");
        addTestFromFile("MYT-734 Array Literal", errorPath + "myt734ArrayLiteral.mt",
                        TestType::ERROR_EXPECTED,
                        "expected 'Object' but got 'int' at index 0");
        addTestFromFile("MYT-734 Nested Literal", errorPath + "myt734NestedLiteral.mt",
                        TestType::ERROR_EXPECTED,
                        "expected 'Object' but got 'string' at index [0][0]");
        addTestFromFile("MYT-734 Literal Argument", errorPath + "myt734LiteralArgument.mt",
                        TestType::ERROR_EXPECTED,
                        "expected 'Object' but got 'int' at index 0");
        addTestFromFile("MYT-734 Element Store", errorPath + "myt734ElementStore.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot assign primitive int to object type Object");
        addTestFromFile("MYT-734 Element Store Class", errorPath + "myt734ElementStoreClass.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot assign primitive int to object type Dog");
        addTestFromFile("MYT-734 Interface Literal", errorPath + "myt734InterfaceLiteral.mt",
                        TestType::ERROR_EXPECTED,
                        "expected 'Shape' but got 'int' at index 0");
        addTestFromFile("MYT-734 One Letter Interface", errorPath + "myt734OneLetterInterface.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot assign primitive int to object type I");
        addTestFromFile("MYT-734 Equals", errorPath + "myt734Equals.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'equals' parameter 1 expects Object but got int");
        addTestFromFile("MYT-734 Equals Generated", errorPath + "myt734EqualsGenerated.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'equals' parameter 1 expects Object but got string");
        addOutputVerificationTest("MYT-734 Equals Falls Back To Object",
                        passPath + "myt734EqualsFallsBackToObject.mt");
        addTestFromFile("MYT-734 Equals Own Overload", errorPath + "myt734EqualsOwnOverload.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'equals' parameter 1 expects Object but got int. Use its box class");
        addTestFromFile("MYT-734 Equals Type Parameter", errorPath + "myt734EqualsTypeParameter.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'equals' parameter 1 expects Object but got int");
        addTestFromFile("MYT-734 Equals Array", errorPath + "myt734EqualsArray.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'equals' parameter 1 expects Object but got bool");
        addTestFromFile("MYT-734 Equals Bare", errorPath + "myt734EqualsBare.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'equals' parameter 1 expects Object but got int");
        addTestFromFile("MYT-734 Equals Super", errorPath + "myt734EqualsSuper.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'equals' parameter 1 expects Object but got int");
        addTestFromFile("MYT-734 For Each Object", errorPath + "myt734ForEachObject.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot assign primitive int to object type Object");
        addTestFromFile("MYT-734 For Each Primitive", errorPath + "myt734ForEachPrimitive.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot assign int to string");
        addTestFromFile("MYT-734 For Each Class", errorPath + "myt734ForEachClass.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot assign Cat to Dog");
    }
}
