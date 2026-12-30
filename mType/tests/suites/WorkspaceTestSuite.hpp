#pragma once

#include "../testFramework/TestSuite.hpp"

namespace tests::testSuite
{
    class WorkspaceTestSuite : public testFramework::TestSuite
    {
    private:
        inline static const std::string fixturePath = "mType/tests/testFiles/workspace/";

        // MYT-469 XML entity / quoting tests (WorkspaceTestSuite_Xml.cpp).
        void setupXmlEntityTests();
        // MYT-757 (WorkspaceTestSuite_Clean.cpp).
        void setupCleanTests();
    public:
        explicit WorkspaceTestSuite() : TestSuite("Workspace Test Suite") {}
        void setupTests() override;
    };
}
