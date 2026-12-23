#pragma once
#include "LspTestHarness.hpp"

namespace mtype::lsp::test {
// MYT-718 — getClass() without an import of lib/reflect: completion, the
// compiler's diagnostics, the quick fix and Organize Imports.
class ImplicitReflectionTestSuite {
public:
    void registerTests(LspTestHarness& harness);
};
} // namespace mtype::lsp::test
