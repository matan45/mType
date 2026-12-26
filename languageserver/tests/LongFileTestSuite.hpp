#pragma once
#include "LspTestHarness.hpp"

namespace mtype::lsp::test {
// MYT-756 — requests on one long file. They read it a fixed number of times,
// not once for each use of a name, which took a minute.
class LongFileTestSuite {
public:
    void registerTests(LspTestHarness& harness);
};
} // namespace mtype::lsp::test
