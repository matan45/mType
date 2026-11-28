#pragma once
#include "LspTestHarness.hpp"

namespace mtype::lsp::test {

// MYT-427 — analysis::resolveScope over a CompletionParse path (the
// compiler's scoping rules), ReceiverTypeResolver with a CompletionScope, and
// locals / parameters in CompletionHandler end to end.
class ScopeResolverTestSuite {
public:
    void registerTests(LspTestHarness& harness);
};

} // namespace mtype::lsp::test
