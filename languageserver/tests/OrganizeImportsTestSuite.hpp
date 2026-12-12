#pragma once
#include "LspTestHarness.hpp"

namespace mtype::lsp::test {
// MYT-442 — the leading-import organizer and the source.organizeImports action
// (closure-safe removal, only-filtering, idempotence).
class OrganizeImportsTestSuite {
public:
    void registerTests(LspTestHarness& harness);
};
} // namespace mtype::lsp::test
