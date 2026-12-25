#pragma once
#include "LspTestHarness.hpp"

namespace mtype::lsp::test {

class CallHierarchyHandlerTestSuite {
public:
    void registerTests(LspTestHarness& harness);
};

// MYT-756 — callers and callees in closed files
// (CallHierarchyHandlerTestSuite_Myt756.cpp).
void registerMyt756CallHierarchyHandlerTests(LspTestHarness& harness);

} // namespace mtype::lsp::test
