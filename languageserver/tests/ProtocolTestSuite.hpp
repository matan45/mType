#pragma once
#include "LspTestHarness.hpp"

namespace mtype::lsp::test {
// Wire-level tests: scripted JSON-RPC sessions through the server's message
// loop (LspSession).
class ProtocolTestSuite {
public:
    void registerTests(LspTestHarness& harness);
};
} // namespace mtype::lsp::test
