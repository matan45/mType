#pragma once

#include "LspTestHarness.hpp"

namespace mtype::lsp::test {

// MYT-425 — analysis::TypeHierarchy: by-name class chain to the implicit
// Object root, interface graph walks, member collection with override
// collapse and generic substitution, and the "never link" guarantee.
class TypeHierarchyTestSuite {
public:
    void registerTests(LspTestHarness& harness);
};

} // namespace mtype::lsp::test
