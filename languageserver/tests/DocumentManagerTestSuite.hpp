#pragma once
#include "LspTestHarness.hpp"

namespace mtype::lsp::test {
class DocumentManagerTestSuite {
public:
    void registerTests(LspTestHarness& harness);
};

// MYT-535 — lexer errors keep the last good parse and are reported once
// (DocumentManagerTestSuite_Myt535.cpp).
void registerMyt535DocumentManagerTests(LspTestHarness& harness);
} // namespace mtype::lsp::test
