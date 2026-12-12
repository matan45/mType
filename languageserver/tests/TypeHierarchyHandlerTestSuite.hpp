#pragma once
#include "LspTestHarness.hpp"

namespace mtype::lsp::test {
// MYT-435 — prepareTypeHierarchy / typeHierarchy/supertypes / subtypes.
class TypeHierarchyHandlerTestSuite {
public:
    void registerTests(LspTestHarness& harness);
};
} // namespace mtype::lsp::test
