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

} // namespace mtype::lsp::test
