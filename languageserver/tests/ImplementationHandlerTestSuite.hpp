#pragma once
#include "LspTestHarness.hpp"

namespace mtype::lsp::test {
// MYT-433 — textDocument/implementation over the workspace type graph.
class ImplementationHandlerTestSuite {
public:
    void registerTests(LspTestHarness& harness);
};
} // namespace mtype::lsp::test
