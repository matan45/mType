#pragma once
#include "LspTestHarness.hpp"

namespace mtype::lsp::test {
class ProjectConfigProviderTestSuite {
public:
    void registerTests(LspTestHarness& harness);
};

// ProjectConfigProviderTestSuite_Myt756.cpp: which .mtproj counts for a file.
void registerMyt756ProjectConfigTests(LspTestHarness& harness);
} // namespace mtype::lsp::test
