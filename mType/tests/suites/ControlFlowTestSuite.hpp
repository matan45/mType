#pragma once
#include "../testFramework/TestSuite.hpp"

namespace tests::testSuite
{
    class ControlFlowTestSuite : public testFramework::TestSuite
    {
    private:
        inline static const std::string passPath = "mType/tests/testFiles/controlFlow/pass/";
        inline static const std::string errorPath = "mType/tests/testFiles/controlFlow/error/";
    public:
        explicit ControlFlowTestSuite() : TestSuite("Control Flow Test Suite") {}
        void setupTests() override;

    private:
        void addChainCompileTimeTests();
        void addNullAnalysisCompileTimeTests();
        void addDuplicateCaseTests();
        void addCaseVariableTests();
        void addFinalGlobalTests();
        void addCompiledCodeTests();  // ControlFlowTestSuite_CompiledCode.cpp
        void addUnreachableCodeTests();  // ControlFlowTestSuite_UnreachableCode.cpp
        void registerConditionTests();
    }; 
}
