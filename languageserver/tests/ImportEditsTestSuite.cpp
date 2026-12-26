#include "ImportEditsTestSuite.hpp"
#include "../src/DocumentManager.hpp"
#include "../src/analysis/WorkspaceSymbolIndex.hpp"
#include "../src/handlers/CodeActionHandler.hpp"
#include "../src/imports/ImportEditBuilder.hpp"
#include "../src/imports/ImportStatements.hpp"
#include "../src/utils/ProjectConfigProvider.hpp"
#include "../src/utils/UriUtils.hpp"
#include "FormattingTestHelpers.hpp"
#include "TempDir.hpp"

#include <filesystem>

namespace mtype::lsp::test {

namespace {

using imports::ImportKind;

std::vector<imports::ImportStatement> statementsOf(const std::string& source) {
    DocumentManager docMgr;
    docMgr.openDocument("file:///s.mt", source, 1);
    docMgr.parseDocument("file:///s.mt");
    return imports::scanImports(docMgr.getDocument("file:///s.mt")->tokens, source);
}

// A workspace on disk with one document open, to build import edits for.
struct ImportWorkspace {
    TempDir dir;
    std::shared_ptr<ProjectConfigProvider> config;
    DocumentManager docMgr;
    std::string docUri;
    std::string text;

    std::string pathOf(const std::string& rel) const { return (fs::path(dir.path()) / rel).string(); }

    void open(const std::string& rel, const std::string& source) {
        dir.createFile(rel, source);
        docUri = UriUtils::filePathToUri(pathOf(rel));
        text = source;
        docMgr.openDocument(docUri, source, 1);
        docMgr.parseDocument(docUri);
    }

    void loadConfig() {
        config = std::make_shared<ProjectConfigProvider>();
        require(config->loadFromWorkspace(dir.path()), "project config should load");
    }

    std::vector<TextEdit> edits(const std::vector<std::string>& names, const std::string& symbolRel) const {
        const imports::ImportEditBuilder builder(*docMgr.getDocument(docUri), config);
        return builder.edits(names, pathOf(symbolRel));
    }

    // Applies the edits for `names` and re-parses: the new text.
    std::string apply(const std::vector<std::string>& names, const std::string& symbolRel) {
        text = formatting::applyEdits(text, edits(names, symbolRel));
        docMgr.updateDocument(docUri, text, docMgr.getDocument(docUri)->version + 1);
        return text;
    }
};

void registerStatementTests(LspTestHarness& harness) {
    harness.addTest("every import form, multi-line ones and late ones", []() {
        const std::string src =
            "import { A, B as C, } from \"./x.mt\";\n"
            "import * from \"../y.mt\";\n"
            "import lib \"Native\";\n"
            "import lib { N as M } from \"Native\";\n"
            "import {\n"
            "    D,\n"
            "    E\n"
            "} from \"@pkg/z.mt\"; // trailing note\n"
            "class K {}\n"
            "import { Late } from \"./late.mt\";\n";
        const auto st = statementsOf(src);
        require(st.size() == 6, "six statements, got " + std::to_string(st.size()));
        require(st[0].kind == ImportKind::Selective && st[0].path == "./x.mt" && st[0].names.size() == 2,
            "selective with a trailing comma");
        require(st[0].names[1].name == "B" && st[0].names[1].alias == "C", "B as C");
        require(src.substr(st[0].lastNameEnd - 1, 1) == "C", "last name ends after the alias");
        require(st[1].kind == ImportKind::Wildcard && st[1].path == "../y.mt", "wildcard");
        require(st[2].kind == ImportKind::Library && st[2].path == "Native" && st[2].isLibrary(), "library");
        require(st[3].kind == ImportKind::LibrarySelective && st[3].names[0].alias == "M", "library selective");
        require(st[4].names.size() == 2 && st[4].path == "@pkg/z.mt", "multi-line");
        require(st[4].trailingComment == "// trailing note", "trailing comment: " + st[4].trailingComment);
        require(src.substr(st[4].end - 1, 1) == ";", "end is past the ;");
        require(st[5].names[0].name == "Late", "a late import is scanned too");
    });

    harness.addTest("malformed statements are skipped, comments inside are flagged", []() {
        const auto st = statementsOf(
            "import { A } from \"a.mt\"\n"
            "import { B, /* why */ C } from \"b.mt\";\n"
            "import * from \"c.mt\"; class X {}\n");
        require(st.size() == 2, "the import without ; is skipped, got " + std::to_string(st.size()));
        require(st[0].commentInside && st[0].names.size() == 2, "comment inside");
        require(st[1].codeAfter && st[1].trailingComment.empty(), "code after the ; on the line");
    });
}

void registerBuilderTests(LspTestHarness& harness) {
    harness.addTest("a new import is relative without an alias", []() {
        ImportWorkspace ws;
        ws.dir.createFile("lib/Util.mt", "class Util {}\nclass Other {}\n");
        ws.open("main.mt", "class Main {}\n");
        require(ws.apply({"Util", "Other"}, "lib/Util.mt")
                == "import { Util, Other } from \"./lib/Util.mt\";\nclass Main {}\n", "got: " + ws.text);
    });

    harness.addTest("the longest alias directory spells the import", []() {
        ImportWorkspace ws;
        ws.dir.createFile(".mtproj",
            "<Project>\n  <Imports><Alias Name=\"@lib\" Path=\"lib\" /><Alias Name=\"@ui\" Path=\"lib/ui\" /></Imports>\n</Project>\n");
        ws.dir.createFile("lib/ui/Button.mt", "class Button {}\n");
        ws.loadConfig();
        ws.open("src/Main.mt", "class Main {}\n");
        const imports::ImportEditBuilder builder(*ws.docMgr.getDocument(ws.docUri), ws.config);
        require(builder.spellingFor(ws.pathOf("lib/ui/Button.mt")) == "@ui/Button.mt",
            "got " + builder.spellingFor(ws.pathOf("lib/ui/Button.mt")));
    });

    harness.addTest("names join an existing import of the same file", []() {
        ImportWorkspace ws;
        ws.dir.createFile("lib/Util.mt", "class A {}\nclass B {}\nclass C {}\n");
        ws.open("main.mt", "import { A as X, } from \"./lib/Util.mt\";\nclass Main {}\n");
        require(ws.apply({"B", "C"}, "lib/Util.mt")
                == "import { A as X, B, C, } from \"./lib/Util.mt\";\nclass Main {}\n", "got: " + ws.text);
    });

    harness.addTest("an existing import is matched by file, not spelling", []() {
        ImportWorkspace ws;
        ws.dir.createFile(".mtproj", "<Project><Imports><Alias Name=\"@ui\" Path=\"lib/ui\" /></Imports></Project>\n");
        ws.dir.createFile("lib/ui/Button.mt", "class Button {}\nclass Icon {}\n");
        ws.loadConfig();
        ws.open("src/Main.mt", "import { Button } from \"@ui/Button.mt\";\n");
        require(ws.apply({"Icon"}, "lib/ui/Button.mt") == "import { Button, Icon } from \"@ui/Button.mt\";\n",
            "got: " + ws.text);
    });

    harness.addTest("a new import goes after a multi-line import, not inside it", []() {
        ImportWorkspace ws;
        ws.dir.createFile("lib/a.mt", "class A {}\n");
        ws.dir.createFile("lib/b.mt", "class B {}\n");
        ws.open("main.mt", "import {\n    A\n} from \"./lib/a.mt\";\n\nB b = null;\n");
        require(ws.apply({"B"}, "lib/b.mt")
                == "import {\n    A\n} from \"./lib/a.mt\";\nimport { B } from \"./lib/b.mt\";\n\nB b = null;\n",
            "got: " + ws.text);
    });

    harness.addTest("already listed or wildcard-imported names need no edit", []() {
        ImportWorkspace ws;
        ws.dir.createFile("lib/Util.mt", "class A {}\nclass B {}\n");
        ws.dir.createFile("lib/All.mt", "class Z {}\n");
        ws.open("main.mt", "import { A } from \"./lib/Util.mt\";\nimport * from \"./lib/All.mt\";\n");
        require(ws.edits({"A"}, "lib/Util.mt").empty(), "A is listed");
        require(ws.edits({"Z"}, "lib/All.mt").empty(), "the wildcard covers Z");
    });

    harness.addTest("asking again after applying changes nothing", []() {
        ImportWorkspace ws;
        ws.dir.createFile("lib/Util.mt", "class A {}\nclass B {}\n");
        ws.open("main.mt", "class Main {}\n");
        ws.apply({"A"}, "lib/Util.mt");
        require(ws.edits({"A"}, "lib/Util.mt").empty(), "a new line, then nothing");
        ws.apply({"B"}, "lib/Util.mt");
        require(ws.text == "import { A, B } from \"./lib/Util.mt\";\nclass Main {}\n", "merged: " + ws.text);
        require(ws.edits({"A", "B"}, "lib/Util.mt").empty(), "a merge, then nothing");
    });

    harness.addTest("the missing-import quick fix merges and keeps the alias spelling", []() {
        ImportWorkspace ws;
        ws.dir.createFile(".mtproj", "<Project><Imports><Alias Name=\"@ui\" Path=\"lib/ui\" /></Imports></Project>\n");
        ws.dir.createFile("lib/ui/Button.mt", "class Button {}\nclass Icon {}\n");
        ws.loadConfig();
        ws.docMgr.setProjectConfig(ws.config);
        ws.open("src/Main.mt", "import { Button } from \"@ui/Button.mt\";\nIcon i = new Icon();\n");
        auto index = std::make_shared<analysis::WorkspaceSymbolIndex>();
        index->buildFromWorkspace(ws.dir.path());
        CodeActionHandler handler(&ws.docMgr, index);
        handler.setProjectConfig(ws.config);

        Diagnostic diag;
        diag.range = {{1, 13}, {1, 17}};
        diag.severity = 1;
        diag.message = "Undefined class 'Icon'";
        diag.data = nlohmann::json{{"exceptionType", "ClassNotFoundException"}};
        const CodeAction* fix = nullptr;
        const auto actions = handler.handleCodeAction(ws.docUri, diag.range, {diag});
        for (const auto& action : actions) {
            if (action.title.find("Add import 'Icon'") != std::string::npos) fix = &action;
        }
        require(fix && fix->edit, "expected the Add import fix");
        require(fix->title.find("@ui/Button.mt") != std::string::npos, "title: " + fix->title);
        const std::string fixed = formatting::applyEdits(ws.text, fix->edit->changes.at(ws.docUri));
        require(fixed == "import { Button, Icon } from \"@ui/Button.mt\";\nIcon i = new Icon();\n", "got: " + fixed);
    });
}

void registerProximityTests(LspTestHarness& harness) {
    harness.addTest("same-named symbols rank nearest first, before the cap", []() {
        TempDir root;
        root.createFile("a/Util.mt", "class Util {}\n");
        root.createFile("b/c/Util.mt", "class Util {}\n");
        root.createFile("b/Main.mt", "class Main {}\n");
        analysis::WorkspaceSymbolIndex index;
        index.buildFromWorkspace(root.path());
        const auto from = UriUtils::filePathToUri((fs::path(root.path()) / "b" / "Main.mt").string());
        const auto near = UriUtils::filePathToUri((fs::path(root.path()) / "b" / "c" / "Util.mt").string());
        const auto far = UriUtils::filePathToUri((fs::path(root.path()) / "a" / "Util.mt").string());

        const auto ranked = index.findByName("Util", 5, from);
        require(ranked.size() == 2 && ranked[0].fileUri == near && ranked[1].fileUri == far, "nearest first");
        const auto capped = index.findByName("Util", 1, from);
        require(capped.size() == 1 && capped[0].fileUri == near, "the cap keeps the nearest");
        require(index.findByName("Util", 5)[0].fileUri == far, "without a referencing file: by URI");
        const auto prefixed = index.findByPrefix("Uti", 20, from);
        require(prefixed.size() == 2 && prefixed[0].fileUri == near, "prefix matches tie-break by proximity");
    });
}

} // namespace

void ImportEditsTestSuite::registerTests(LspTestHarness& harness) {
    registerStatementTests(harness);
    registerBuilderTests(harness);
    registerProximityTests(harness);
}

} // namespace mtype::lsp::test
