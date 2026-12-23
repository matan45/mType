#pragma once

#include "../testFramework/TestSuite.hpp"

namespace tests::testSuite
{
    // MYT-735: null does not reach a slot of a non-null class type, whichever
    // way it goes there.
    class NonNullSlotTestSuite : public testFramework::TestSuite
    {
    private:
        inline static const std::string passPath = "mType/tests/testFiles/nullSafety/pass/";
        inline static const std::string errorPath = "mType/tests/testFiles/nullSafety/error/";

        void addError(const std::string& name, const std::string& file, const std::string& message);
        // Compiled and run from source, and through a .mtc file.
        void addAllowed(const std::string& name, const std::string& file);

        void addConditionalTests();
        void addUnassignedTests();
        void addFieldTests();
        void addInterfaceTests();
        void addForEachTests();
        void addCastTests();
        void addLambdaTests();

    public:
        explicit NonNullSlotTestSuite() : TestSuite("Non-Null Slot Test Suite") {}
        void setupTests() override;
    };
}
