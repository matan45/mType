#pragma once
#include "LspTestHarness.hpp"

namespace mtype::lsp::test {
class RenameHandlerTestSuite {
public:
    void registerTests(LspTestHarness& harness);
};

// MYT-756 — a rename edits every file that uses the name, or none
// (RenameHandlerTestSuite_Myt756.cpp).
void registerMyt756RenameHandlerTests(LspTestHarness& harness);
} // namespace mtype::lsp::test
