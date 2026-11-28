#pragma once
#include "LspTestHarness.hpp"

namespace mtype::lsp::test {

// MYT-427 — analysis::parseForCompletion: the placeholder variants, which
// node names the placeholder, the ancestor path, side effects and latency.
class CompletionParseTestSuite {
public:
    void registerTests(LspTestHarness& harness);
};

} // namespace mtype::lsp::test
