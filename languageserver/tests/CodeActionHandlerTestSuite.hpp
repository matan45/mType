#pragma once

#include "LspTestHarness.hpp"

namespace mtype::lsp::test {

class CodeActionHandlerTestSuite {
public:
    void registerTests(LspTestHarness& harness);
};

// MYT-594 — the implement-interface quick fix skips inherited methods
// (CodeActionHandlerTestSuite_Myt594.cpp).
void registerMyt594CodeActionTests(LspTestHarness& harness);

// MYT-756 — the stubs of generic and async interface methods
// (CodeActionHandlerTestSuite_Myt756.cpp).
void registerMyt756CodeActionTests(LspTestHarness& harness);

} // namespace mtype::lsp::test
