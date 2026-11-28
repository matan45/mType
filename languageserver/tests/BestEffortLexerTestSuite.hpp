#pragma once
#include "LspTestHarness.hpp"

namespace mtype::lsp::test {

// MYT-535 — analysis::lexBestEffort, analysis::appendUnlessReported and
// Document::tokensCoverContent.
class BestEffortLexerTestSuite {
public:
    void registerTests(LspTestHarness& harness);
};

} // namespace mtype::lsp::test
