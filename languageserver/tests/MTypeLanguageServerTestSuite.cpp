#include "MTypeLanguageServerTestSuite.hpp"
#include "../src/MTypeLanguageServer.hpp"

#include <sstream>

namespace mtype::lsp::test {

void MTypeLanguageServerTestSuite::registerTests(LspTestHarness& harness) {

    // Individual handlers are tested directly in their own suites, the
    // message loop in ProtocolTestSuite. These smoke tests verify
    // construction and component wiring.

    harness.addTest("constructor does not crash", []() {
        std::stringstream in, out;
        MTypeLanguageServer server(in, out);
        // If we get here, construction succeeded — all handlers wired up
    });

    harness.addTest("server object is destructible", []() {
        std::stringstream in, out;
        {
            MTypeLanguageServer server(in, out);
        }
        // Destructor ran without crash
    });
}

} // namespace mtype::lsp::test
