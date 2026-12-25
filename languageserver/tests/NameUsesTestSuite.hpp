#pragma once
#include "LspTestHarness.hpp"

namespace mtype::lsp::test {
// MYT-756 — which names mean the same variable or field
// (src/handlers/NameUses.hpp), seen through Find References and rename.
class NameUsesTestSuite {
public:
    void registerTests(LspTestHarness& harness);
};
} // namespace mtype::lsp::test
