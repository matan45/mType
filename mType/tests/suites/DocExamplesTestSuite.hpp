#pragma once

#include <string>
#include <vector>
#include "../testFramework/TestSuite.hpp"

namespace tests::testSuite
{
    /**
     * @brief MYT-555: every mType code sample of a documentation page is a
     * registered fixture
     *
     * A page's ```mtype blocks each name their fixture on the fence line
     * (```mtype fixture=reflect/forNameKinds.mt); the fixtures live in
     * mType/tests/testFiles/docExamples/ with their .expected output. Each
     * fixture runs as an output test, and one check per page fails when a
     * block has no fixture, differs from it (import paths aside: a fixture's
     * "../../lib/" is the docs' "lib/"), or a listed fixture is not shown.
     */
    struct DocPage
    {
        std::string markdown;               // repo-relative path of the page
        std::vector<std::string> fixtures;  // under docExamples/ ("reflect/forNameKinds.mt")
        // Every ```mtype block must name a fixture; when false only the
        // blocks that do are checked (a page covered in part).
        bool everyBlock = true;
    };

    /// Throws a std::runtime_error naming every drift between `page` and its fixtures.
    void checkDocPage(const DocPage& page);

    class DocExamplesTestSuite : public testFramework::TestSuite
    {
    public:
        DocExamplesTestSuite() : TestSuite("Doc Examples Test Suite") {}
        void setupTests() override;
    };
}
