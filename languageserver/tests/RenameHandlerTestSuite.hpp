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
// MYT-756 — each place is renamed by what it means in all programs with it,
// or the rename is refused (RenameHandlerTestSuite_Programs.cpp).
void registerProgramRenameHandlerTests(LspTestHarness& harness);
// MYT-756 — a rename to a name that is taken is refused, with its place
// (RenameHandlerTestSuite_Conflicts.cpp).
void registerConflictRenameHandlerTests(LspTestHarness& harness);
} // namespace mtype::lsp::test
