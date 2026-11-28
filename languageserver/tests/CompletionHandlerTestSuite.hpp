#pragma once

#include "LspTestHarness.hpp"

namespace mtype::lsp::test {

class CompletionHandlerTestSuite {
public:
    void registerTests(LspTestHarness& harness);
};

// MYT-533 — type-parameter receivers, strings and comments, resolve from the
// overlay, general completion from the current text
// (CompletionHandlerTestSuite_Myt533.cpp).
void registerMyt533CompletionTests(LspTestHarness& harness);

} // namespace mtype::lsp::test
