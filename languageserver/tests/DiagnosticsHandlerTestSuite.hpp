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
// MYT-742 — abstract methods left out, hierarchies too deep (DiagnosticsHandlerTestSuite_Myt742.cpp).
void registerMyt742DiagnosticsTests(LspTestHarness& harness);
// MYT-751, 753, 748 — this(...), private constructors, tests of types (DiagnosticsHandlerTestSuite_Myt751.cpp).
void registerMyt751DiagnosticsTests(LspTestHarness& harness);
// MYT-756 — operands, conditions and case labels of a wrong type, refused calls (DiagnosticsHandlerTestSuite_Myt756.cpp).
void registerMyt756DiagnosticsTests(LspTestHarness& harness);
// MYT-699 — `await` where it may not stand or of no promise, calls of blockOn (DiagnosticsHandlerTestSuite_Myt699.cpp).
void registerMyt699DiagnosticsTests(LspTestHarness& harness);
} // namespace mtype::lsp::test
