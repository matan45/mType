#pragma once
#include "LspTestHarness.hpp"

namespace mtype::lsp::test {
// Wire-level tests: scripted JSON-RPC sessions through the server's message
// loop (LspSession). ProtocolTestSuite_Errors.cpp holds the MYT-667 cases.
class ProtocolTestSuite {
public:
    void registerTests(LspTestHarness& harness);

private:
    static void registerErrorReplyTests(LspTestHarness& harness);
    static void registerLifecycleTests(LspTestHarness& harness);
    static void registerFramingTests(LspTestHarness& harness);
    static void registerCommandTests(LspTestHarness& harness);
};
} // namespace mtype::lsp::test
