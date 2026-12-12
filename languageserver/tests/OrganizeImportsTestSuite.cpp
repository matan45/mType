#include "OrganizeImportsTestSuite.hpp"
#include "../src/DocumentManager.hpp"
#include "../src/analysis/BestEffortLexer.hpp"
#include "../src/handlers/CodeActionHandler.hpp"
#include "../src/imports/ImportOrganizer.hpp"
#include "../src/utils/UriUtils.hpp"
#include "FormattingTestHelpers.hpp"
#include "TempDir.hpp"

#include "../../mType/diagnostics/SourceFileCache.hpp"

namespace mtype::lsp::test {

namespace {

// The organizer alone, removing nothing: what Format Document does to imports.
std::string organized(const std::string& source) {
    auto lexed = analysis::lexBestEffort("<organize-test>", source);
    diagnostics::SourceFileCache::instance().invalidate("<organize-test>");
    const auto edit = imports::organizeLeadingImports(source, lexed.tokens);
    return edit ? imports::applyOrganizeEdit(source, *edit) : source;
}

void requireOrganized(const std::string& input, const std::string& expected) {
    const std::string once = organized(input);
    require(once == expected, "input:    " + formatting::visible(input) + "\n         got:      "
        + formatting::visible(once) + "\n         expected: " + formatting::visible(expected));
    require(organized(once) == once, "not idempotent: " + formatting::visible(once));
}

// A workspace on disk, its `main.mt` open, organized by the real action.
struct OrganizeWorkspace {
    TempDir dir;
    DocumentManager docMgr;
    std::string uri;
    std::string text;

    void open(const std::string& source) {
        dir.createFile("main.mt", source);
        uri = UriUtils::filePathToUri((fs::path(dir.path()) / "main.mt").string());
        text = source;
        docMgr.openDocument(uri, source, 1);
        docMgr.parseDocument(uri);
    }

    // Runs Organize Imports, applies its edit and re-parses: the new text.
    std::string organize() {
        CodeActionHandler handler(&docMgr);
        const CodeAction action = handler.organizeImportsAction(uri);
        require(action.kind && *action.kind == "source.organizeImports", "kind");
        text = formatting::applyEdits(text, action.edit->changes.at(uri));
        docMgr.updateDocument(uri, text, docMgr.getDocument(uri)->version + 1);
        return text;
    }

    bool organizeChangesNothing() {
        CodeActionHandler handler(&docMgr);
        return handler.organizeImportsAction(uri).edit->changes.at(uri).empty();
    }
};

void registerOrganizerTests(LspTestHarness& harness) {
    harness.addTest("header kept, merged and sorted, one blank line after", []() {
        requireOrganized(
            "// header\n\nimport { B } from \"./u.mt\";\n\nimport * from \"../z.mt\";\nimport { A } from \"./u.mt\";\n\n\nint x = 1;\n",
            "// header\n\nimport { A, B } from \"./u.mt\";\nimport * from \"../z.mt\";\n\nint x = 1;\n");
    });

    harness.addTest("comment lines split groups; lib first; pinned statements verbatim", []() {
        requireOrganized(
            "import * from \"b.mt\";\n"
            "import lib \"Native\";\n"
            "import * from \"a.mt\"; // keep me\n"
            "// network\n"
            "import { Z, Y as W } from \"n.mt\";\n"
            "import { /* why */ X } from \"m.mt\";\n"
            "main();\n",
            "import lib \"Native\";\n"
            "import * from \"a.mt\"; // keep me\n"
            "import * from \"b.mt\";\n"
            "// network\n"
            "import { /* why */ X } from \"m.mt\";\n"
            "import { Y as W, Z } from \"n.mt\";\n"
            "\n"
            "main();\n");
    });

    harness.addTest("late imports, CRLF and a file of imports only", []() {
        requireOrganized("import * from \"b.mt\";\r\nimport * from \"a.mt\";\r\nint x = 1;\r\nimport * from \"c.mt\";\r\n",
                         "import * from \"a.mt\";\r\nimport * from \"b.mt\";\r\n\r\nint x = 1;\r\nimport * from \"c.mt\";\r\n");
        requireOrganized("import * from \"b.mt\";\nimport * from \"a.mt\";",
                         "import * from \"a.mt\";\nimport * from \"b.mt\";");
        require(organized("int x = 1;\nimport * from \"a.mt\";\n") == "int x = 1;\nimport * from \"a.mt\";\n",
            "no leading block");
    });

    harness.addTest("two aliases of one name are not merged", []() {
        requireOrganized(
            "import { Vec as V2 } from \"m.mt\";\nimport { Vec as Point } from \"m.mt\";\nimport { Vec } from \"m.mt\";\nint x = 1;\n",
            "import { Vec as Point } from \"m.mt\";\nimport { Vec as V2 } from \"m.mt\";\nimport { Vec } from \"m.mt\";\n\nint x = 1;\n");
    });

    harness.addTest("already organized text gives no edit", []() {
        const std::string tidy = "import { A } from \"a.mt\";\nimport * from \"b.mt\";\n\nmain();\n";
        auto lexed = analysis::lexBestEffort("<organize-test>", tidy);
        diagnostics::SourceFileCache::instance().invalidate("<organize-test>");
        require(!imports::organizeLeadingImports(tidy, lexed.tokens).has_value(), "nothing to do");
    });
}

void registerRemovalTests(LspTestHarness& harness) {
    harness.addTest("an unused import is removed, a used one stays", []() {
        OrganizeWorkspace ws;
        ws.dir.createFile("lib/a.mt", "class A {}\n");
        ws.dir.createFile("lib/b.mt", "class B {}\n");
        ws.open("import { B } from \"./lib/b.mt\";\nimport { A } from \"./lib/a.mt\";\nA x = new A();\n");
        require(ws.organize() == "import { A } from \"./lib/a.mt\";\n\nA x = new A();\n", "got: " + ws.text);
        require(ws.organizeChangesNothing(), "a second run changes nothing");
    });

    harness.addTest("an import used only through what its file imports stays", []() {
        OrganizeWorkspace ws;
        ws.dir.createFile("lib/b.mt", "class B {}\n");
        ws.dir.createFile("lib/a.mt", "import { B } from \"./b.mt\";\nclass A {}\n");
        ws.open("import { A } from \"./lib/a.mt\";\n\nB y = new B();\n");
        require(ws.organizeChangesNothing(), "B reaches main through a.mt");
    });

    harness.addTest("unused names go only while one stays", []() {
        OrganizeWorkspace ws;
        ws.dir.createFile("lib/u.mt", "class A {}\nclass B {}\nclass C {}\n");
        ws.open("import { C, A, B } from \"./lib/u.mt\";\nA x = new A();\n");
        require(ws.organize() == "import { A } from \"./lib/u.mt\";\n\nA x = new A();\n", "got: " + ws.text);
    });

    harness.addTest("names are pruned after merging, so a second run changes nothing", []() {
        OrganizeWorkspace ws;
        ws.dir.createFile("lib/shapes.mt", "class Circle {}\nclass Square {}\n");
        ws.open("import { Circle } from \"./lib/shapes.mt\";\nimport { Square } from \"./lib/shapes.mt\";\n\n"
                "Circle c = new Circle();\n");
        require(ws.organize() == "import { Circle } from \"./lib/shapes.mt\";\n\nCircle c = new Circle();\n",
            "got: " + ws.text);
        require(ws.organizeChangesNothing(), "a second run changes nothing");
    });

    harness.addTest("a comment whose imports were all removed goes with them", []() {
        OrganizeWorkspace ws;
        ws.dir.createFile("lib/a.mt", "class A {}\n");
        ws.dir.createFile("lib/d.mt", "class D {}\n");
        ws.open("import { A } from \"./lib/a.mt\";\n// Debug\nimport { D } from \"./lib/d.mt\";\n\nA x = new A();\n");
        require(ws.organize() == "import { A } from \"./lib/a.mt\";\n\nA x = new A();\n", "got: " + ws.text);
        require(ws.organizeChangesNothing(), "a second run changes nothing");
    });

    harness.addTest("uses after :: and @ count", []() {
        OrganizeWorkspace ws;
        ws.dir.createFile("lib/m.mt", "class M {\n    public static function f(): int { return 1; }\n}\n");
        ws.open("import { M } from \"./lib/m.mt\";\n\nint v = M::f();\n");
        require(ws.organizeChangesNothing(), "M::f() uses M");
    });

    harness.addTest("an opaque file is never removed", []() {
        OrganizeWorkspace ws;
        ws.dir.createFile("lib/side.mt", "print(\"loaded\");\nclass S {}\n");
        ws.open("import { S } from \"./lib/side.mt\";\n\nint x = 1;\n");
        require(ws.organizeChangesNothing(), "top-level code may have effects");
    });

    harness.addTest("without a complete picture nothing is removed, only sorted", []() {
        OrganizeWorkspace ws;
        ws.dir.createFile("lib/a.mt", "class A {}\n");
        ws.dir.createFile("lib/b.mt", "class B {}\n");
        ws.open("import { B } from \"./lib/b.mt\";\nimport { A } from \"./lib/a.mt\";\nint x = ;\n");
        require(ws.organize() == "import { A } from \"./lib/a.mt\";\nimport { B } from \"./lib/b.mt\";\n\nint x = ;\n",
            "a parse error: sort only, got: " + ws.text);

        OrganizeWorkspace lib;
        lib.dir.createFile("lib/a.mt", "class A {}\n");
        lib.open("import lib \"Native\";\nimport { A } from \"./lib/a.mt\";\n\nint x = 1;\n");
        require(lib.organizeChangesNothing(), "a library import leaves the summary incomplete");
    });
}

void registerVisibilityTests(LspTestHarness& harness) {
    harness.addTest("importVisibleNames: everything a file and its imports declare", []() {
        OrganizeWorkspace ws;
        ws.dir.createFile("lib/b.mt", "class B {}\n");
        ws.dir.createFile("lib/all.mt",
            "import { B as Bee } from \"./b.mt\";\n"
            "class A {}\n"
            "interface I {}\n"
            "function helper(): void {}\n"
            "int LIMIT = 3;\n");
        ws.dir.createFile("lib/builder.mt", "@Builder\nclass P {\n    public int x;\n}\n");
        ws.dir.createFile("lib/global.mt", "function seed(): int { return 1; }\nint computed = seed();\n");
        ws.open("int x = 1;\n");

        const auto all = ws.docMgr.importVisibleNames(ws.uri, "./lib/all.mt");
        require(all.has_value(), "all.mt is certain");
        for (const char* name : {"A", "I", "helper", "LIMIT", "B", "Bee"}) {
            require(all->count(name) == 1, std::string("visible through all.mt: ") + name);
        }
        require(!ws.docMgr.importVisibleNames(ws.uri, "./lib/builder.mt"), "@Builder makes a file opaque");
        require(!ws.docMgr.importVisibleNames(ws.uri, "./lib/global.mt"), "a computed global makes it opaque");
        require(!ws.docMgr.importVisibleNames(ws.uri, "./lib/missing.mt"), "an unresolvable import");
    });
}

void registerActionKindTests(LspTestHarness& harness) {
    harness.addTest("Organize Imports is offered only when asked for", []() {
        OrganizeWorkspace ws;
        ws.open("import * from \"b.mt\";\nimport * from \"a.mt\";\nint x = 1;\n");
        CodeActionHandler handler(&ws.docMgr);
        const Range range{{0, 0}, {0, 0}};
        auto isOrganize = [](const CodeAction& a) { return a.kind && *a.kind == "source.organizeImports"; };

        const auto asked = handler.handleCodeAction(ws.uri, range, {}, {"source.organizeImports"});
        require(asked.size() == 1 && isOrganize(asked[0]), "only the organize action");
        const auto source = handler.handleCodeAction(ws.uri, range, {}, {"source"});
        require(source.size() == 1 && isOrganize(source[0]), "`source` covers it");
        const auto plain = handler.handleCodeAction(ws.uri, range, {});
        require(std::none_of(plain.begin(), plain.end(), isOrganize), "not in an unfiltered request");
        const auto fixes = handler.handleCodeAction(ws.uri, range, {}, {"quickfix"});
        require(std::none_of(fixes.begin(), fixes.end(), isOrganize), "not among quick fixes");
    });
}

} // namespace

void OrganizeImportsTestSuite::registerTests(LspTestHarness& harness) {
    registerOrganizerTests(harness);
    registerRemovalTests(harness);
    registerVisibilityTests(harness);
    registerActionKindTests(harness);
}

} // namespace mtype::lsp::test
