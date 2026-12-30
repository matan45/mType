#pragma once
#include "LspTestHarness.hpp"

namespace mtype::lsp::test {
// Wire-level tests: scripted JSON-RPC sessions through the server's message
// loop (LspSession). ProtocolTestSuite_Errors.cpp holds the MYT-667 cases,
// ProtocolTestSuite_Paths.cpp the files with non-ASCII paths,
// ProtocolTestSuite_Cancellation.cpp what happens while a request runs,
// ProtocolTestSuite_Importers.cpp what the server does between two messages,
// ProtocolTestSuite_Columns.cpp the columns behind non-ASCII text.
class ProtocolTestSuite {
public:
    void registerTests(LspTestHarness& harness);

private:
    static void registerErrorReplyTests(LspTestHarness& harness);
    static void registerLifecycleTests(LspTestHarness& harness);
    static void registerFramingTests(LspTestHarness& harness);
    static void registerCommandTests(LspTestHarness& harness);
    static void registerPathTests(LspTestHarness& harness);
    static void registerCancellationTests(LspTestHarness& harness);
    static void registerImporterTests(LspTestHarness& harness);
    static void registerColumnTests(LspTestHarness& harness);
};
} // namespace mtype::lsp::test
