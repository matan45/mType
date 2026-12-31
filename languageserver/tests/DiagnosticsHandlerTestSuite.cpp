#include "DiagnosticsHandlerTestSuite.hpp"
#include "../src/handlers/CallHierarchyHandler.hpp"
#include "../src/handlers/CodeActionHandler.hpp"
#include "../src/handlers/CompletionHandler.hpp"
#include "../src/handlers/DefinitionHandler.hpp"
#include "../src/handlers/DiagnosticsHandler.hpp"
#include "../src/handlers/HoverHandler.hpp"
#include "../src/handlers/InlayHintHandler.hpp"
#include "../src/handlers/ReferencesHandler.hpp"
#include "../src/handlers/RenameHandler.hpp"
#include "../src/DocumentManager.hpp"
#include "../src/utils/LspDiagnosticConverter.hpp"
#include "../../mType/environment/registry/ClassDefinition.hpp"
#include "../../mType/environment/registry/ClassRegistry.hpp"
#include "TestFixtures.hpp"

#include <algorithm>
#include <set>
#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

constexpr const char* kBounded =
    "interface Named { function name(): string; }\n"
    "class Pear { }\n"
    "class Fig implements Named { public function name(): string { return \"fig\"; } }\n"
    "class Box<T extends Named> { }\n";

constexpr const char* kFields =
    "interface Named { function name(): string; }\n"                                   // 1
    "class Base { public static int total = 0; public int count = 1; }\n"              // 2
    "class Child extends Base implements Named {\n"                                    // 3
    "    public function name(): string { return \"child\"; }\n"                       // 4
    "    public function parent(): Base { return this; }\n"                            // 5
    "    // super reads the parent's fields, this the inherited ones too.\n"            // 6
    "    public function up(): int { return super.count; }\n"                          // 7
    "    public function own(): int { return this.count; }\n"                          // 8
    "}\n";                                                                             // 9

// The messages the document's diagnostics carry, one a line, with 1-based lines.
std::string diagnosticsOf(const std::string& source) {
    auto docMgr = makeDocManager("file:///bounds.mt", source);
    std::string text;
    for (const auto& d : docMgr->getDocument("file:///bounds.mt")->diagnostics) {
        const auto lsp = toLspDiagnostic(d, "file:///bounds.mt");
        text += std::to_string(lsp.range.start.line + 1) + ": " + lsp.message + "\n";
    }
    return text;
}

// The 1-based lines of the methods that lack `@Override` (MT-W2002), in order.
std::string missingOverrideLines(const std::vector<Diagnostic>& published) {
    std::set<int> lines;
    for (const auto& d : published) {
        if (d.code && d.code->is_string() && d.code->get<std::string>() == "MT-W2002") {
            lines.insert(d.range.start.line + 1);
        }
    }
    std::string text;
    for (const int line : lines) text += std::to_string(line) + " ";
    return text;
}

// The paths of the imports that are reported as missing, as
// "line:column path", 1-based.
std::string missingModules(const std::string& source) {
    auto docMgr = makeDocManager("file:///imports.mt", source);
    DiagnosticsHandler handler(docMgr.get());
    std::string text;
    handler.setPublisher([&text](const std::string&, const std::vector<Diagnostic>& published) {
        const std::string start = "cannot find module '";
        for (const auto& d : published) {
            if (d.message.rfind(start, 0) != 0) continue;
            text += std::to_string(d.range.start.line + 1) + ":" + std::to_string(d.range.start.character + 1) + " " +
                    d.message.substr(start.size(), d.message.find('\'', start.size()) - start.size()) + "\n";
        }
    });
    handler.publishDiagnostics("file:///imports.mt");
    return text;
}

} // namespace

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
        auto docMgr = makeDocManager("file:///test.mt", "int unused = 1;\nprint(2);\n");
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

    harness.addTest("MYT-748 an unused variable in a function, a method and a lambda", []() {
        auto docMgr = makeDocManager("file:///test.mt",
            "interface Task { function run(): void; }\n"
            "function f(): void {\n    int one = 1;\n}\n"
            "class A {\n    public function g(int parameter): void {\n        int two = 2;\n    }\n}\n"
            "Task t = () -> {\n    int three = 3;\n};\n"
            "t.run();\n");
        std::string lines;
        for (const auto& d : docMgr->getDocument("file:///test.mt")->diagnostics) {
            require(d.code && std::string(d.code->id) == "MT-W2001", "unexpected diagnostic: " + d.message);
            lines += std::to_string(d.primarySpan.start.getLine()) + " ";
        }
        require(lines == "11 3 7 ", "expected the three variables, got lines " + lines);
    });

    harness.addTest("MYT-748 a variable whose use is being typed is not unused", []() {
        auto docMgr = makeDocManager("file:///test.mt", "function f(): int {\n    int one = 1;\n    return \n}\n");
        for (const auto& d : docMgr->getDocument("file:///test.mt")->diagnostics) {
            require(!d.code || std::string(d.code->id) != "MT-W2001", "reported: " + d.message);
        }
    });

    harness.addTest("a store to a static field is no unused variable", []() {
        auto docMgr = makeDocManager("file:///test.mt",
            "class A {\n"
            "    public static bool on = false;\n"
            "}\n"
            "if (1 < 2) {\n"
            "    A::on = true;\n"
            "}\n");
        const auto* doc = docMgr->getDocument("file:///test.mt");
        require(doc != nullptr && doc->diagnostics.empty(), "expected no diagnostics");
    });

    harness.addTest("two fields of one name are reported at the second", []() {
        auto docMgr = makeDocManager("file:///test.mt",
            "class A {\n"
            "    public static int x = 0;\n"
            "    private int x;\n"
            "}\n");
        DiagnosticsHandler handler(docMgr.get());
        std::vector<Diagnostic> published;
        handler.setPublisher([&](const std::string&, const std::vector<Diagnostic>& diags) { published = diags; });
        handler.publishDiagnostics("file:///test.mt");
        require(published.size() == 1 && published[0].range.start.line == 2 && published[0].range.start.character == 16,
            "expected one error, at the second x");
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
    // ClassDefinition parents, which other documents share. The overrides
    // below lack their annotation: MT-W2002 names the same ones (MYT-750:
    // those of the compiler) whatever was asked in between.
    harness.addTest("MYT-425 class hierarchy queries leave MT-W2002 as it is", []() {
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
        auto requireMissingOverrides = [&](const std::string& when) {
            handler.publishDiagnostics(uri);
            require(missingOverrideLines(captured) == "6 7 8 14 ",
                    when + ": wrong lines with MT-W2002: " + missingOverrideLines(captured));
        };

        requireMissingOverrides("first parse");

        CompletionHandler completion(docMgr.get());
        (void)completion.handleCompletion(uri, {16, 2});
        HoverHandler hover(docMgr.get());
        (void)hover.handleHover(uri, {16, 3});
        DefinitionHandler definition(docMgr.get());
        (void)definition.handleDefinition(uri, {16, 3});
        requireMissingOverrides("after completion, hover and definition");

        docMgr->updateDocument(uri, src + "\n", 2);
        requireMissingOverrides("after a re-parse");
    });

    // MYT-496 — the same guardrail across every consumer MYT-496 routed
    // through TypeHierarchy (none may link parents), then a direct check
    // that no registry class was linked. MYT-497 extends it with field
    // writes, `super.field`, bare fields, inlay receivers and the outgoing
    // `: super()` call.
    harness.addTest("MYT-496 every hierarchy consumer leaves MT-W2002 as it is", []() {
        const std::string uri = "file:///test/myt496_consumers.mt";
        const std::string src =
            "class Engine {\n"                                          // 0
            "    public function start(int power): void {}\n"           // 1
            "}\n"                                                       // 2
            "class Box<T> {\n"                                          // 3
            "    public T value;\n"                                     // 4
            "    public function get(): T { return null; }\n"           // 5
            "}\n"                                                       // 6
            "class IntBox extends Box<Int> {\n"                         // 7
            "    public function get(): Int { return null; }\n"         // 8
            "    public function probe(): void { super.get(); }\n"      // 9
            "}\n"                                                       // 10
            "class Car {\n"                                             // 11
            "    public Engine engine;\n"                               // 12
            "}\n"                                                       // 13
            "class Sedan extends Car {\n"                               // 14
            "}\n"                                                       // 15
            "class Garage extends Box<Engine> {\n"                      // 16
            "    public constructor() : super() {}\n"                   // 17
            "    public function drive(): void { value.start(1); this.value = null; }\n"  // 18
            "    public function peek(): Engine { return super.value; }\n"                // 19
            "}\n"                                                       // 20
            "IntBox ib = new IntBox();\n"                               // 21
            "Engine[] engines = new Engine[1];\n"                       // 22
            "ib.get();\n"                                               // 23
            "Sedan c = new Sedan();\n"                                  // 24
            "c.engine.start(3);\n"                                      // 25
            "int n = engines.length;\n"                                 // 26
            "c.engine = new Engine();\n";                               // 27
        auto docMgr = makeDocManager(uri, src);
        DiagnosticsHandler handler(docMgr.get());

        std::vector<Diagnostic> captured;
        handler.setPublisher([&](const std::string&, const std::vector<Diagnostic>& diags) {
            captured = diags;
        });
        auto requireMissingOverrides = [&](const std::string& when) {
            handler.publishDiagnostics(uri);
            require(missingOverrideLines(captured) == "9 ",
                    when + ": wrong lines with MT-W2002: " + missingOverrideLines(captured));
        };
        requireMissingOverrides("first parse");

        CompletionHandler completion(docMgr.get());
        (void)completion.handleCompletion(uri, {23, 3});   // ib.
        (void)completion.handleCompletion(uri, {25, 9});   // c.engine.
        (void)completion.handleCompletion(uri, {26, 16});  // engines.
        (void)completion.handleCompletion(uri, {18, 42});  // value. (bare generic field, MYT-497)
        HoverHandler hover(docMgr.get());
        DefinitionHandler definition(docMgr.get());
        const Position memberSites[] = {
            {25, 4},   // c.engine (field read)
            {27, 4},   // c.engine = ... (field write, MYT-497)
            {18, 38},  // bare value (MYT-497)
            {18, 44},  // value.start() (MYT-497)
            {18, 59},  // this.value = ... (MYT-497)
            {19, 52},  // super.value (MYT-497)
        };
        for (const auto& at : memberSites) {
            (void)hover.handleHover(uri, at);
            (void)definition.handleDefinition(uri, at);
        }
        (void)hover.handleHover(uri, {9, 43});             // super.get()
        RenameHandler rename(docMgr.get());
        (void)rename.rename(uri, {5, 21}, "fetch");
        ReferencesHandler references(docMgr.get());
        (void)references.handleReferences(uri, {5, 21}, true);
        CallHierarchyHandler calls(docMgr.get());
        for (const Position at : {Position{9, 22}, Position{17, 13}}) {  // probe(), Garage's `: super()` (MYT-497)
            for (const auto& item : calls.handlePrepare(uri, at)) {
                (void)calls.handleOutgoing(item);
                (void)calls.handleIncoming(item);
            }
        }
        InlayHintHandler hints(docMgr.get());
        (void)hints.handleInlayHint(uri, Range{{0, 0}, {28, 0}});
        CodeActionHandler actions(docMgr.get());
        (void)actions.handleCodeAction(uri, Range{{14, 6}, {14, 6}}, {});
        requireMissingOverrides("after every hierarchy consumer");

        docMgr->updateDocument(uri, src + "\n", 2);
        requireMissingOverrides("after a re-parse");

        auto registry = docMgr->getDocument(uri)->environment->getClassRegistry();
        for (const auto& name : registry->getAllItemNames()) {
            auto cls = registry->findClass(name);
            require(cls == nullptr || cls->getParentClass() == nullptr,
                name + " must stay unlinked (getParentClass() == nullptr)");
        }
    });

    harness.addTest("an unknown field is reported as the compiler does, wherever it is", []() {
        const std::string text = diagnosticsOf(std::string(kFields)
            + "class Leaf extends Base { public function bad(): int { return super.nope; } }\n"  // 10
            + "Child c = new Child();\n"                                                 // 11
            + "print(c.nope); c.nope = 1; c.nope++;\n"                                    // 12
            + "print(new Child().parent().nope);\n"                                       // 13
            + "Child[] row = [c]; print(row[0].nope); print(row.nope);\n"                 // 14
            + "print(Child::nope); Named n = c; print(n.count);\n"                        // 15
            + "function <T extends Base> f(T t): int { return t.nope; }\n"                // 16
            + "function g(Object o): int { return o.count; }\n"                           // 17
            + "print(\"abc\".length);\n"                                                 // 18
            + "function <T extends Base, T extends Named> h(T? t): int { return t?.nope; }\n"); // 19
        for (const char* expected : {
                 "10: cannot find field 'nope' on class 'Base'",
                 "12: cannot find field 'nope' on class 'Child'",
                 "13: cannot find field 'nope' on class 'Base'",
                 "14: cannot find field 'nope' on class 'Child'",
                 "14: cannot find field 'nope' on class 'Child[]'",
                 "15: cannot find field 'nope' on class 'Child'",
                 "15: Field 'count' not found: 'Named' is an interface, which has no fields",
                 "16: Field 'nope' not found on type parameter 'T' (bound: Base)",
                 "17: cannot find field 'count' on class 'Object'",
                 "18: cannot find field 'length' on class 'String'",
                 "19: Field 'nope' not found on type parameter 'T' (bound: Base & Named)"}) {
            require(text.find(expected) != std::string::npos, std::string("expected '") + expected + "', got: " + text);
        }
    });

    harness.addTest("known fields, and receivers of unknown type, are silent", []() {
        const std::string text = diagnosticsOf(std::string(kFields)
            + "Child c = new Child();\n"
            + "print(c.count); print(c.total); c.count = Base::total; print(Child::total);\n"
            + "function <T extends Base> f(T t): int { return t.count; }\n"
            + "function <T extends Named, T extends Base> second(T t): int { return t.count; }\n"
            + "function <T> size(T t): int { return t.length; }\n"
            + "function g(Object o): int { return o.length; }\n"
            + "Missing m = null; print(m.nope);\n"
            + "print((true ? c : c).nope);\n");
        require(text.find("field") == std::string::npos, "unexpected: " + text);
        require(text.find("Field") == std::string::npos, "unexpected: " + text);
    });

    harness.addTest("MYT-731 a type argument outside its bound is reported at each place", []() {
        const std::string text = diagnosticsOf(std::string(kBounded)
            + "class PearBox extends Box<Pear> { }\n"
            + "class Shelf { private Box<Pear>[]? row; }\n");
        const std::string violation = "Type argument 'Pear' of 'Box<Pear>' does not satisfy 'T extends Named'";
        require(text.find("5: " + violation) != std::string::npos, "extends clause not reported: " + text);
        require(text.find("6: " + violation) != std::string::npos, "field type not reported: " + text);
    });

    harness.addTest("MYT-731 type arguments inside their bounds are silent", []() {
        const std::string text = diagnosticsOf(std::string(kBounded)
            + "class FigBox extends Box<Fig> { }\n"
            + "class Open<U extends Named> extends Box<U> { private Box<Fig?>? inner; }\n");
        require(text.find("does not satisfy") == std::string::npos, "unexpected: " + text);
    });

    harness.addTest("MYT-740 a wrong number of type arguments is reported at each place", []() {
        const std::string text = diagnosticsOf(std::string(kBounded)
            + "class Two extends Box<Fig, Fig> { }\n"
            + "class Shelf { private Named<Fig>? named; private Box<Fig>? box; }\n"
            + "function f(Object o): bool { return o isClassOf Box<Fig, Fig>; }\n");
        const std::string wrong = "Class 'Box' expects 1 type argument(s) but 2 provided";
        require(text.find("5: " + wrong) != std::string::npos, "extends clause not reported: " + text);
        require(text.find("6: Interface 'Named' is not generic but used with type arguments") != std::string::npos,
            "field type not reported: " + text);
        require(text.find("7: " + wrong) != std::string::npos, "isClassOf not reported: " + text);
        require(std::count(text.begin(), text.end(), '\n') == 3, "unexpected: " + text);
    });

    harness.addTest("MYT-740 several bounds make one type parameter", []() {
        const std::string text = diagnosticsOf(std::string(kBounded)
            + "interface Sized { function size(): int; }\n"
            + "class Both<T extends Named, T extends Sized> { private Both<T>? next; }\n"
            + "class Shelf { private Both<Fig>? figs; }\n");
        require(text == "7: Type argument 'Fig' of 'Both<Fig>' does not satisfy 'T extends Sized'\n",
            "unexpected: " + text);
    });

    harness.addTest("MYT-740 a type parameter declared twice is reported", []() {
        const std::string text = diagnosticsOf("class Pair<K, K> { }\n");
        require(text.find("1: Type parameter 'K' is declared twice.") == 0, "unexpected: " + text);
    });

    harness.addTest("MYT-731 bounds are not checked while an import is unresolved", []() {
        const std::string text = diagnosticsOf("import { Nope } from \"./Nope.mt\";\n" + std::string(kBounded)
            + "class PearBox extends Box<Pear> { }\n");
        require(text.find("does not satisfy") == std::string::npos, "unexpected: " + text);
    });

    harness.addTest("a generic class with a one-letter name parses in declarations", []() {
        const std::string source =
            "class Apple { }\n"
            "class H<T> { public H<T>? next = null; public function size(): int { return 1; } }\n"
            "class Bag { private H<Apple> kept = new H<Apple>(); }\n"
            "function pick(H<Apple> h, H<Apple>[] all): H<Apple> {\n"
            "    for (H<Apple> each : all) { }\n"
            "    Object o = h;\n"
            "    H<Apple> back = (H<Apple>) o;\n"
            "    return back;\n"
            "}\n"
            "function less(int a, int B): bool { return a < B && B > a; }\n"
            "H<Apple> h = new H<Apple>();\n"
            "h.size();\n";
        const std::string text = diagnosticsOf(source);
        require(text.empty(), "unexpected: " + text);
        auto docMgr = makeDocManager("file:///h.mt", source);
        HoverHandler hover(docMgr.get());
        const auto shown = hover.handleHover("file:///h.mt", {11, 3});
        require(shown.has_value() && shown->contents.find("H::size() : int") != std::string::npos,
                "hover: " + (shown ? shown->contents : std::string("none")));
    });

    harness.addTest("MYT-727 a nested ? does not hide an implemented method", []() {
        const std::string text = diagnosticsOf(
            "class Apple { }\nclass Bag<T> { }\n"
            "interface Sink<T> { function take(T x): void; }\n"
            "class Eat implements Sink<Bag<Apple?>> { public function take(Bag<Apple> x): void { } }\n");
        require(text.find("take") == std::string::npos, "unexpected: " + text);
    });

    harness.addTest("MYT-742 only an import statement can miss its module", []() {
        std::string found = missingModules("// import * from \"a.mt\";\n"
                                           "/* import { A } from \"b.mt\"; */\n"
                                           "string s = \"import * from \\\"c.mt\\\";\";\n"
                                           "import lib { B } from \"D\";\n");
        require(found.empty(), "none is a file that is imported: " + found);

        found = missingModules("import {\n    A, // of the other file\n    B\n}\n  from \"./missing.mt\";\n"
                               "import * from \"later.mt\"\n");
        require(found == "5:9 ./missing.mt\n6:16 later.mt\n",
                "over several lines, and without its semicolon: " + found);
    });

    harness.addTest("MYT-749 the type of an array whose elements may be null", []() {
        const std::string head = "class Apple { }\nfunction find(): Apple? { return null; }\n";
        std::string text = diagnosticsOf(head + "Apple?[] all = new Apple?[2];\nall[0] = find();\nprint(all.length);\n");
        require(text.empty(), "unexpected: " + text);
        text = diagnosticsOf(head + "Missing?[] all = new Missing?[2];\nprint(all.length);\n");
        require(text.find("Missing") != std::string::npos, "the element type has to exist: " + text);
    });

    harness.addTest("MYT-748 MYT-755 a void parameter, and null as an operand of a condition", []() {
        std::string text = diagnosticsOf("function f(void x): void { }\n");
        require(text.find("A parameter cannot be void") != std::string::npos, "void parameter: " + text);
        for (const char* condition : {"null", "flag && null", "null || flag", "!null"}) {
            text = diagnosticsOf("bool flag = true;\nif (" + std::string(condition) + ") { print(1); }\n");
            require(text.find("null") != std::string::npos, std::string(condition) + ": " + text);
        }
    });

    registerMyt735DiagnosticsTests(harness);
    registerDuplicateCaseDiagnosticsTests(harness);
    registerMyt742DiagnosticsTests(harness);
    registerMyt751DiagnosticsTests(harness);
    registerMyt756DiagnosticsTests(harness);
    registerMyt699DiagnosticsTests(harness);
}

} // namespace mtype::lsp::test
