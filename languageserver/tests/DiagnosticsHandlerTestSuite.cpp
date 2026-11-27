#include "DiagnosticsHandlerTestSuite.hpp"
#include "../src/handlers/CompletionHandler.hpp"
#include "../src/handlers/DefinitionHandler.hpp"
#include "../src/handlers/DiagnosticsHandler.hpp"
#include "../src/handlers/HoverHandler.hpp"
#include "../src/DocumentManager.hpp"
#include "TestFixtures.hpp"

#include <string>
#include <vector>

namespace mtype::lsp::test {

void DiagnosticsHandlerTestSuite::registerTests(LspTestHarness& harness) {

    // publishDiagnostics flow:
    //   1. Get document (no-op if null)
    //   2. Call analyzeDiagnostics(doc) which converts core diags + validates import paths
    //   3. Call publisher_(uri, diags) if publisher_ is set

    harness.addTest("publishDiagnostics calls publisher with converted diagnostics", []() {
        auto docMgr = makeDocManager("file:///test.mt", "class { broken");
        DiagnosticsHandler handler(docMgr.get());

        bool callbackCalled = false;
        std::string capturedUri;
        std::vector<Diagnostic> capturedDiags;

        handler.setPublisher([&](const std::string& uri, const std::vector<Diagnostic>& diags) {
            callbackCalled = true;
            capturedUri = uri;
            capturedDiags = diags;
        });

        handler.publishDiagnostics("file:///test.mt");

        require(callbackCalled, "publisher callback should have been called");
        require(capturedUri == "file:///test.mt", "URI mismatch in callback");
        // Parse error in "class { broken" should produce at least one diagnostic
        require(!capturedDiags.empty(), "expected diagnostics for parse error");
    });

    harness.addTest("no publisher set: publishDiagnostics runs analyzeDiagnostics but does not crash", []() {
        auto docMgr = makeDocManager("file:///test.mt", "class Foo {}\n");
        DiagnosticsHandler handler(docMgr.get());
        // No setPublisher call — analyzeDiagnostics runs but nothing published
        handler.publishDiagnostics("file:///test.mt");
        // If we get here, no crash
    });

    harness.addTest("null document: publishDiagnostics is a no-op", []() {
        DocumentManager docMgr;
        // Don't open any document
        DiagnosticsHandler handler(&docMgr);

        bool called = false;
        handler.setPublisher([&](const std::string&, const std::vector<Diagnostic>&) {
            called = true;
        });

        handler.publishDiagnostics("file:///nonexistent.mt");
        // Doc is null → early return before publisher is called
        require(!called, "publisher should not be called for null document");
    });

    harness.addTest("valid document publishes diagnostics with no errors", []() {
        auto docMgr = makeDocManager("file:///test.mt", "class Foo {}\n");
        DiagnosticsHandler handler(docMgr.get());

        std::vector<Diagnostic> capturedDiags;
        handler.setPublisher([&](const std::string&, const std::vector<Diagnostic>& diags) {
            capturedDiags = diags;
        });

        handler.publishDiagnostics("file:///test.mt");
        // Valid 'class Foo {}' should produce no error-severity diagnostics
        for (const auto& d : capturedDiags) {
            require(d.severity != 1,
                "valid 'class Foo {}' should not produce errors, got: " + d.message);
        }
    });

    harness.addTest("diagnostics have source set to mType", []() {
        auto docMgr = makeDocManager("file:///test.mt", "class { broken");
        DiagnosticsHandler handler(docMgr.get());

        std::vector<Diagnostic> capturedDiags;
        handler.setPublisher([&](const std::string&, const std::vector<Diagnostic>& diags) {
            capturedDiags = diags;
        });

        handler.publishDiagnostics("file:///test.mt");

        for (const auto& d : capturedDiags) {
            if (d.source.has_value()) {
                require(*d.source == "mType",
                    "diagnostic source should be 'mType', got '" + *d.source + "'");
            }
        }
    });

    harness.addTest("warning diagnostics are published with warning severity", []() {
        auto docMgr = makeDocManager("file:///test.mt", "int unused = 1;\n");
        DiagnosticsHandler handler(docMgr.get());

        std::vector<Diagnostic> capturedDiags;
        handler.setPublisher([&](const std::string&, const std::vector<Diagnostic>& diags) {
            capturedDiags = diags;
        });

        handler.publishDiagnostics("file:///test.mt");

        bool sawWarning = false;
        for (const auto& d : capturedDiags) {
            if (d.severity == 2) {
                sawWarning = true;
                require(d.source.has_value() && *d.source == "mType",
                    "warning diagnostic source should be 'mType'");
                if (d.code.has_value()) {
                    require(d.code->get<std::string>() == "MT-W2001",
                        "expected unused-variable warning code MT-W2001");
                }
            }
        }

        require(sawWarning, "expected at least one warning-severity diagnostic");
    });

    // === MALFORMED-CODE RECOVERY ===

    harness.addTest("missing closing brace produces diagnostics without crashing", []() {
        auto docMgr = makeDocManager("file:///test.mt",
            "class Foo {\n"
            "    public function bar(): void {\n"
            "        print(1);\n"
            "\n"          // bar's brace never closes
            "function orphan(): void {}\n");
        DiagnosticsHandler handler(docMgr.get());

        std::vector<Diagnostic> capturedDiags;
        handler.setPublisher([&](const std::string&, const std::vector<Diagnostic>& diags) {
            capturedDiags = diags;
        });

        handler.publishDiagnostics("file:///test.mt");
        require(!capturedDiags.empty(),
            "unclosed brace should produce at least one diagnostic");
        for (const auto& d : capturedDiags) {
            require(d.range.start.line >= 0,
                "diagnostic range must be non-negative");
        }
    });

    harness.addTest("multiple independent errors still publish diagnostics", []() {
        auto docMgr = makeDocManager("file:///test.mt",
            "int a = ;\n"
            "class Ok {}\n"
            "int b = ;\n");
        DiagnosticsHandler handler(docMgr.get());

        std::vector<Diagnostic> capturedDiags;
        handler.setPublisher([&](const std::string&, const std::vector<Diagnostic>& diags) {
            capturedDiags = diags;
        });

        handler.publishDiagnostics("file:///test.mt");
        require(!capturedDiags.empty(),
            "two broken statements should produce diagnostics");
    });

    harness.addTest("fixing the document clears error diagnostics on republish", []() {
        auto docMgr = makeDocManager("file:///test.mt", "class { broken");
        DiagnosticsHandler handler(docMgr.get());

        std::vector<Diagnostic> capturedDiags;
        handler.setPublisher([&](const std::string&, const std::vector<Diagnostic>& diags) {
            capturedDiags = diags;
        });

        handler.publishDiagnostics("file:///test.mt");
        require(!capturedDiags.empty(), "broken source should produce diagnostics");

        docMgr->updateDocument("file:///test.mt", "class Fixed {}\n", 2);
        docMgr->parseDocument("file:///test.mt");
        handler.publishDiagnostics("file:///test.mt");

        for (const auto& d : capturedDiags) {
            require(d.severity != 1,
                "after the fix no error-severity diagnostics should remain, got: "
                + d.message);
        }
    });

    // MYT-425 — hierarchy-aware completion/hover/definition must not link
    // ClassDefinition parents: the @Override checker (MT-W2002) only stays
    // quiet in the LSP because getParentClass() is null, and LSP-built
    // methods carry no annotations. Overrides below are deliberately
    // un-annotated — exercising every hierarchy consumer must not surface
    // a missing-@Override warning on any of them.
    harness.addTest("MYT-425 class hierarchy queries raise no MT-W2002", []() {
        const std::string uri = "file:///test/hierarchy_override.mt";
        const std::string src =
            "class Animal {\n"                                          // 0
            "    public function speak(): string { return \"...\"; }\n" // 1
            "    protected function rest(): void {}\n"                  // 2
            "}\n"                                                       // 3
            "class Dog extends Animal {\n"                              // 4
            "    public function speak(): string { return \"woof\"; }\n" // 5
            "    protected function rest(): void {}\n"                  // 6
            "    public function toString(): string { return \"Dog\"; }\n" // 7
            "}\n"                                                       // 8
            "class Box<T> {\n"                                          // 9
            "    public function get(): T { return null; }\n"           // 10
            "}\n"                                                       // 11
            "class IntBox extends Box<Int> {\n"                         // 12
            "    public function get(): Int { return null; }\n"         // 13
            "}\n"                                                       // 14
            "Dog d = new Dog();\n"                                      // 15
            "d.speak();\n";                                             // 16
        auto docMgr = makeDocManager(uri, src);
        DiagnosticsHandler handler(docMgr.get());

        std::vector<Diagnostic> captured;
        handler.setPublisher([&](const std::string&, const std::vector<Diagnostic>& diags) {
            captured = diags;
        });
        auto requireNoMissingOverride = [&](const std::string& when) {
            handler.publishDiagnostics(uri);
            for (const auto& d : captured) {
                const bool missingOverride = d.code.has_value() && d.code->is_string()
                    && d.code->get<std::string>() == "MT-W2002";
                require(!missingOverride, when + ": unexpected MT-W2002 '" + d.message + "'");
            }
        };

        requireNoMissingOverride("first parse");

        CompletionHandler completion(docMgr.get());
        (void)completion.handleCompletion(uri, {16, 2});
        HoverHandler hover(docMgr.get());
        (void)hover.handleHover(uri, {16, 3});
        DefinitionHandler definition(docMgr.get());
        (void)definition.handleDefinition(uri, {16, 3});
        requireNoMissingOverride("after completion, hover and definition");

        docMgr->updateDocument(uri, src + "\n", 2);
        requireNoMissingOverride("after a re-parse");
    });
}

} // namespace mtype::lsp::test
