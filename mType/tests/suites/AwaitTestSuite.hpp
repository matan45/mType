#pragma once

#include <string>
#include "../testFramework/TestSuite.hpp"

namespace tests::testSuite
{
    class AwaitTestSuite : public testFramework::TestSuite
    {
    private:
        inline static const std::string passPath = "mType/tests/testFiles/await/pass/";
        inline static const std::string errorPath = "mType/tests/testFiles/await/error/";

        void setupSchedulingTests();  // AwaitTestSuite_Scheduling.cpp
        void setupFailureTests();     // AwaitTestSuite_Failures.cpp
        void setupDeadlineTests();    // MYT-683 (AwaitTestSuite_Deadline.cpp)
        // A fixture of await/pass, skipped until its target is reached.
        void addCanary(const std::string& file, bool reached, const std::string& today);
        void addCompiledCodeTests();  // AwaitTestSuite_CompiledCode.cpp

    public:
        explicit AwaitTestSuite() : TestSuite("Await Async Test Suite") {}
        void setupTests() override;

    private:
        void setupMisplacedAwaitTests();  // MYT-699 (AwaitTestSuite_Myt699.cpp)
        void setupBlockOnTests();
        void setupBuiltinArgumentTests();
        void setupValueClassChangeTests();
        void setupContinuationTests();    // MYT-690 (AwaitTestSuite_Continuations.cpp)
    };
}
