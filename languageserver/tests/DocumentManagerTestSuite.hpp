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

// MYT-594 — the missing-interface-method diagnostic counts inherited methods
// (DocumentManagerTestSuite_Myt594.cpp).
void registerMyt594DocumentManagerTests(LspTestHarness& harness);

// MYT-756 — a document's token texts, read through its own line starts
// (DocumentManagerTestSuite_Myt756.cpp).
void registerMyt756DocumentManagerTests(LspTestHarness& harness);
} // namespace mtype::lsp::test
