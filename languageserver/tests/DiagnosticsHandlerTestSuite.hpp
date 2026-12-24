#pragma once
#include "LspTestHarness.hpp"

namespace mtype::lsp::test {
class DiagnosticsHandlerTestSuite {
public:
    void registerTests(LspTestHarness& harness);
};

// MYT-735 — definite assignment (DiagnosticsHandlerTestSuite_Myt735.cpp).
void registerMyt735DiagnosticsTests(LspTestHarness& harness);
// Duplicate case labels (DiagnosticsHandlerTestSuite_DuplicateCases.cpp).
void registerDuplicateCaseDiagnosticsTests(LspTestHarness& harness);
} // namespace mtype::lsp::test
