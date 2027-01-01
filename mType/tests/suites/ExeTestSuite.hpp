#pragma once
#include "../testFramework/TestSuite.hpp"

namespace tests::testSuite
{
    class ExeTestSuite : public testFramework::TestSuite
    {
    public:
        explicit ExeTestSuite() : TestSuite("Exe Build Test Suite") {}
        void setupTests() override;

    private:
        void addUnicodePathTests();
        void addCircularImportTests();
        void addErrorReportTests();
        void addCompiledScriptTests();
        void addExitCodeTests();  // MYT-683, MYT-687 (ExeTestSuite_ExitCode.cpp)
        void addPendingAwaitTests();
    };
}
