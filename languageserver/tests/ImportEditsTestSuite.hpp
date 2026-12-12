#pragma once
#include "LspTestHarness.hpp"

namespace mtype::lsp::test {
// MYT-441 — import statements from tokens, the shared import-edit builder
// (alias spelling, merging, idempotence) and proximity ranking.
class ImportEditsTestSuite {
public:
    void registerTests(LspTestHarness& harness);
};
} // namespace mtype::lsp::test
