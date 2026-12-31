#pragma once

#include "../testFramework/TestSuite.hpp"

namespace tests::testSuite
{
    class AwaitTestSuite : public testFramework::TestSuite
    {
    private:
        inline static const std::string passPath = "mType/tests/testFiles/await/pass/";
        inline static const std::string errorPath = "mType/tests/testFiles/await/error/";

        void setupDeadlineTests();    // MYT-683 (AwaitTestSuite_Deadline.cpp)

    public:
        explicit AwaitTestSuite() : TestSuite("Await Async Test Suite") {}
        void setupTests() override;

    private:
        void setupMisplacedAwaitTests();  // MYT-699 (AwaitTestSuite_Myt699.cpp)
        void setupBlockOnTests();
        void setupBuiltinArgumentTests();
        void setupValueClassChangeTests();
    };
}
