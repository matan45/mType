#pragma once
#include "LspTestHarness.hpp"

namespace mtype::lsp::test {
// MYT-430 — analysis::findCallSite: the call around a caret, its callee and
// the argument being typed, from the token stream.
class CallSiteScannerTestSuite {
public:
    void registerTests(LspTestHarness& harness);
};
} // namespace mtype::lsp::test
