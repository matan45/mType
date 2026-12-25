#pragma once
#include "LspTestHarness.hpp"

namespace mtype::lsp::test {
class ReferencesHandlerTestSuite {
public:
    void registerTests(LspTestHarness& harness);
};

// MYT-756 — the search covers the files of the workspace, loaded or not
// (ReferencesHandlerTestSuite_Myt756.cpp).
void registerMyt756ReferencesHandlerTests(LspTestHarness& harness);
} // namespace mtype::lsp::test
