#include "ImplicitReflectionTestSuite.hpp"
#include "../src/DocumentManager.hpp"
#include "../src/handlers/CodeActionHandler.hpp"
#include "../src/handlers/CompletionHandler.hpp"
#include "../src/handlers/DiagnosticsHandler.hpp"
#include "../src/utils/ProjectConfigProvider.hpp"
#include "../src/utils/UriUtils.hpp"
#include "CompletionTestHelpers.hpp"
#include "FormattingTestHelpers.hpp"
#include "RepoRoot.hpp"
#include "TempDir.hpp"

#include "../../mType/util/StandardLibraryLocations.hpp"

#include <memory>
#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

using util::ScopedStandardLibraryLocations;
using util::StandardLibraryLocations;

const std::string kPoint =
    "class Point {\n"
    "    public constructor() {}\n"
    "}\n"
    "Point p = new Point();\n";

const std::string kImportHint = "getClass() returns a Class: import lib/reflect/Class.mt to use it ";

// Enough of lib/reflect's Class.mt to be recognised.
const std::string kSmallLibrary =
    "class Class {\n"
    "    private int _nativeHandle;\n"
    "    public function getName(): string { return \"\"; }\n"
    "}\n"
    "class Field {}\n";

StandardLibraryLocations realLibrary() {
    const auto root = findRepoRoot();
    require(root.has_value(), "cannot find mType/tests/testFiles/lib above the working directory");
    StandardLibraryLocations locations;
    locations.besideExecutable = (*root / "mType" / "tests" / "testFiles" / "lib").string();
    return locations;
}

// A folder on disk with one document open, and no library but the one a test
// writes or passes.
struct Workspace {
    explicit Workspace(StandardLibraryLocations locations = {}) : scope(std::move(locations)) {}

    std::string at(const std::string& name) const {
        return fs::weakly_canonical(fs::path(dir.path()) / name).generic_string();
    }

    void loadProject(const std::string& folder) {
        project = std::make_shared<ProjectConfigProvider>();
        require(project->loadFromWorkspace(at(folder)), "the .mtproj should load");
        docMgr.setProjectConfig(project);
    }

    void open(const std::string& name, const std::string& source) {
        dir.createFile(name, source);
        uri = UriUtils::filePathToUri(at(name));
        text = source;
        docMgr.openDocument(uri, source, 1);
        docMgr.parseDocument(uri);
    }

    std::vector<Diagnostic> errors() {
        std::vector<Diagnostic> published;
        DiagnosticsHandler handler(&docMgr);
        handler.setPublisher([&](const std::string&, const std::vector<Diagnostic>& all) {
            for (const auto& diagnostic : all) {
                if (diagnostic.severity == 1) published.push_back(diagnostic);
            }
        });
        handler.publishDiagnostics(uri);
        return published;
    }

    Diagnostic onlyError() {
        const auto all = errors();
        require(all.size() == 1, "expected one error, got " + std::to_string(all.size()) + listed(all));
        return all.front();
    }

    void requireClean(const std::string& why) {
        const auto all = errors();
        require(all.empty(), why + ", got" + listed(all));
    }

    static std::string listed(const std::vector<Diagnostic>& all) {
        std::string text;
        for (const auto& diagnostic : all) text += "\n           " + diagnostic.message;
        return text;
    }

    ScopedStandardLibraryLocations scope;
    TempDir dir;
    DocumentManager docMgr;
    std::shared_ptr<ProjectConfigProvider> project;
    std::string uri;
    std::string text;
};

void requireMessage(const Diagnostic& diagnostic, const std::string& expected) {
    require(diagnostic.message.find(expected) != std::string::npos,
        "expected [" + expected + "] but got [" + diagnostic.message + "]");
}

void requireRange(const Diagnostic& diagnostic, int line, int start, int end) {
    const Range& range = diagnostic.range;
    require(range.start.line == line && range.start.character == start
            && range.end.line == line && range.end.character == end,
        "unexpected range " + std::to_string(range.start.line) + ":" + std::to_string(range.start.character) + "-"
            + std::to_string(range.end.line) + ":" + std::to_string(range.end.character));
}

void registerCompletionTests(LspTestHarness& harness) {
    const std::string uri = "file:///test/myt718_completion.mt";

    harness.addTest("MYT-718 a bare getClass(). in a method offers Class members", [uri]() {
        const ScopedStandardLibraryLocations scope(realLibrary());
        const std::string before = "class A {\n    public function kind(): string {\n        return getClass().";
        require(hasItemWithLabel(completeMarked(uri, before + "|getName();\n    }\n}\n"), "getSuperclass"), "whole");
        require(hasItemWithLabel(completeMarked(uri, before + "|\n    }\n}\n"), "getSuperclass"), "half typed");
    });

    harness.addTest("MYT-718 p.getClass(). offers Class members without an import", [uri]() {
        const ScopedStandardLibraryLocations scope(realLibrary());
        const auto items = completeMarked(uri, kPoint + "p.getClass().|getName();\n");
        for (const char* name : {"getName", "getMethods", "getSuperclass"}) {
            require(hasItemWithLabel(items, name), std::string("missing ") + name);
        }
    });

    harness.addTest("MYT-718 the same while the call is typed", [uri]() {
        const ScopedStandardLibraryLocations scope(realLibrary());
        require(hasItemWithLabel(completeAfterEdit(uri, kPoint, kPoint + "p.getClass().|\n"), "getName"),
            "after an edit of a good text");
        require(hasItemWithLabel(completeMarked(uri, kPoint + "p.getClass().|\n"), "getName"),
            "in a text that never parsed");
    });

    harness.addTest("MYT-718 Class, the call and its members are known without an import", []() {
        Workspace ws(realLibrary());
        ws.open("main.mt", kPoint + "Class c = p.getClass();\nprint(c.getName());\n");
        ws.requireClean("the compiler accepts this");
    });

    harness.addTest("MYT-718 a call in an imported module brings the library in", []() {
        Workspace ws(realLibrary());
        ws.dir.createFile("Kinds.mt",
            "class Kinds { public static function of(Object o): string { return o.getClass().getName(); } }\n");
        ws.open("main.mt", "import * from \"Kinds.mt\";\nClass? c = null;\nprint(Kinds::of(5));\n");
        ws.requireClean("the compiler accepts this");
    });

    harness.addTest("MYT-718 without a call the library stays out", []() {
        Workspace ws(realLibrary());
        ws.open("main.mt", "class Field {}\nClass? c = null;\n");
        requireMessage(ws.onlyError(), "'Class'");
    });
}

void registerMissingLibraryTests(LspTestHarness& harness) {
    harness.addTest("MYT-718 no library: the compiler's message, at the call", []() {
        Workspace ws;
        ws.open("main.mt", kPoint + "print(p.getClass());\n");
        const Diagnostic error = ws.onlyError();
        requireMessage(error, kImportHint
            + "(no standard library found; looked in the files the program imports, the project's search paths and "
              "aliases, MTYPE_LIB (not set)). Set MTYPE_LIB to the folder that holds reflect/Class.mt or "
              "core/reflect/Class.mt");
        requireRange(error, 4, 8, 16);
    });

    harness.addTest("MYT-718 a library nearby: the message spells the import and the quick fix adds it", []() {
        Workspace ws;
        ws.dir.createFile("lib/reflect/Class.mt", kSmallLibrary);
        ws.open("app/src/main.mt", kPoint + "print(p.getClass());\n");
        const Diagnostic error = ws.onlyError();
        requireMessage(error, kImportHint + "(import * from \"../../lib/reflect/Class.mt\";)");

        CodeActionHandler handler(&ws.docMgr);  // no index: the diagnostic names the file
        std::vector<CodeAction> fixes;
        for (const auto& action : handler.handleCodeAction(ws.uri, error.range, {error})) {
            if (action.title.rfind("Add import", 0) == 0) fixes.push_back(action);
        }
        require(fixes.size() == 1, "one Add import expected, got " + std::to_string(fixes.size()));
        require(fixes[0].title == "Add import 'Class' from \"../../lib/reflect/Class.mt\"", fixes[0].title);
        const std::string fixed = formatting::applyEdits(ws.text, fixes[0].edit->changes.at(ws.uri));
        ws.docMgr.updateDocument(ws.uri, fixed, 2);
        ws.requireClean("the fix should resolve the error in\n" + fixed);
    });

    harness.addTest("MYT-718 a library outside the project: the message names the search path", []() {
        Workspace ws;
        ws.dir.createFile("lib/reflect/Class.mt", kSmallLibrary);
        ws.dir.createFile("app/P.mtproj", "<Project Name=\"P\" Version=\"1.0.0\"></Project>\n");
        ws.loadProject("app");
        ws.open("app/src/main.mt", kPoint + "print(p.getClass());\n");
        requireMessage(ws.onlyError(), kImportHint + "(add <SearchPath>../lib</SearchPath> to the project's <Imports>)");
    });

    harness.addTest("MYT-718 a search path this server ignores: no error that may be wrong", []() {
        Workspace ws;
        ws.dir.createFile("lib/reflect/Class.mt", kSmallLibrary);
        ws.dir.createFile("app/P.mtproj",
            "<Project Name=\"P\" Version=\"1.0.0\"><Imports><SearchPath>../lib</SearchPath></Imports></Project>\n");
        ws.loadProject("app");
        ws.open("app/src/main.mt", kPoint + "print(p.getClass());\n");
        ws.requireClean("the compiler finds the library");
    });
}

void registerClashTests(LspTestHarness& harness) {
    harness.addTest("MYT-718 a bare getClass() needs the library in an instance method only", []() {
        const std::string text =
            "class Class {}\n"
            "function getClass(): string { return \"\"; }\n"
            "class A {\n";
        {
            Workspace ws(realLibrary());
            ws.open("main.mt", text + "    public static function f(): string { return getClass(); }\n}\n");
            ws.requireClean("the free function is called");
        }
        Workspace ws(realLibrary());
        ws.open("main.mt", text + "    public function f(): void { print(getClass()); }\n}\n");
        requireMessage(ws.onlyError(), "class 'Class' has the name of a class of the reflection library");
    });

    harness.addTest("MYT-718 a class with a library name: the compiler's message, at the class", []() {
        Workspace ws;
        ws.dir.createFile("machine/reflect/Class.mt", kSmallLibrary);
        StandardLibraryLocations locations;
        locations.environment = ws.at("machine");
        const ScopedStandardLibraryLocations scope(locations);
        ws.open("main.mt", "class Field { public constructor() {} }\nprint(new Field().getClass());\n");
        const Diagnostic error = ws.onlyError();
        requireMessage(error, "class 'Field' has the name of a class of the reflection library ("
            + ws.at("machine/reflect/Class.mt") + ") that getClass() at " + ws.at("main.mt") + ":2 brings in: rename it");
        requireRange(error, 0, 6, 11);
    });

    harness.addTest("MYT-718 two libraries in one program", []() {
        Workspace ws;
        ws.dir.createFile("machine/reflect/Class.mt",
            "import * from \"../exceptions/Exception.mt\";\n" + kSmallLibrary);
        ws.dir.createFile("machine/exceptions/Exception.mt", "class Exception {}\n");
        ws.dir.createFile("other/exceptions/Exception.mt", "class Exception {}\n");
        StandardLibraryLocations locations;
        locations.environment = ws.at("machine");
        const ScopedStandardLibraryLocations scope(locations);
        ws.open("main.mt", "import * from \"other/exceptions/Exception.mt\";\n" + kPoint + "print(p.getClass());\n");
        requireMessage(ws.onlyError(), "two standard libraries in one program: 'Exception' is declared in "
            + ws.at("other/exceptions/Exception.mt") + " and in " + ws.at("machine/exceptions/Exception.mt")
            + "; import everything from one of them");
    });
}

void registerProxyTests(LspTestHarness& harness) {
    const std::string source = "@Proxyable\ninterface Calc { function add(int a, int b): int; }\n";

    harness.addTest("MYT-718 @Proxyable without Proxy.mt: the compiler's message and its fix", [source]() {
        Workspace ws;
        ws.dir.createFile("lib/reflect/Class.mt", kSmallLibrary);
        ws.dir.createFile("lib/reflect/Proxy.mt", "interface InvocationHandler {}\nclass Proxy {}\n");
        ws.open("main.mt", source);
        const Diagnostic error = ws.onlyError();
        requireMessage(error, "@Proxyable needs class Proxy: import lib/reflect/Proxy.mt to use it "
            "(import * from \"lib/reflect/Proxy.mt\";)");
        requireRange(error, 1, 10, 14);

        CodeActionHandler handler(&ws.docMgr);
        std::string title;
        for (const auto& action : handler.handleCodeAction(ws.uri, error.range, {error})) {
            if (action.title.rfind("Add import", 0) == 0) title = action.title;
        }
        require(title == "Add import 'Proxy' from \"./lib/reflect/Proxy.mt\"", "the fix is [" + title + "]");
        ws.docMgr.updateDocument(ws.uri, "import { Proxy } from \"lib/reflect/Proxy.mt\";\n" + source, 2);
        ws.requireClean("with the import");
    });

    harness.addTest("MYT-718 @Proxyable that generates no class needs no import", []() {
        Workspace ws;
        ws.open("main.mt", "@Proxyable\ninterface Repo<T> { function get(int id): T; }\n");
        ws.requireClean("the compiler accepts this");
    });
}

// The compiler rejects these across files as the parser does within one.
void registerDuplicateTypeTests(LspTestHarness& harness) {
    const std::string interfaceText = "interface Shape { function area(): int; }\n";
    const std::string classText = "class Shape { public constructor() {} }\n";

    harness.addTest("MYT-718 a class named like an imported interface", [interfaceText, classText]() {
        Workspace ws;
        ws.dir.createFile("ShapeInterface.mt", interfaceText);
        ws.open("main.mt", "import * from \"ShapeInterface.mt\";\n" + classText);
        const Diagnostic error = ws.onlyError();
        requireMessage(error, "duplicate class declaration: 'Shape'");
        requireRange(error, 1, 6, 7);
        require(error.relatedInformation.size() == 1
                && error.relatedInformation[0].message == "first declared here as an interface",
            "the interface should be named as the first declaration");
    });

    harness.addTest("MYT-718 a class and an interface with one name in two imports", [interfaceText, classText]() {
        Workspace ws;
        ws.dir.createFile("A.mt", classText);
        ws.dir.createFile("B.mt", "import * from \"ShapeInterface.mt\";\n");
        ws.dir.createFile("ShapeInterface.mt", interfaceText);
        ws.open("main.mt", "import * from \"A.mt\";\nimport * from \"B.mt\";\nprint(1);\n");
        const Diagnostic error = ws.onlyError();
        requireMessage(error, "duplicate interface declaration: 'Shape'");
        require(error.range.start.line == 1, "expected at the import that brings the second one");
    });

    harness.addTest("MYT-718 two different interfaces with one name", [interfaceText]() {
        Workspace ws;
        ws.dir.createFile("ShapeInterface.mt", interfaceText);
        ws.open("main.mt", "import * from \"ShapeInterface.mt\";\ninterface Shape { function area(): float; }\n");
        const Diagnostic error = ws.onlyError();
        requireMessage(error, "duplicate interface declaration: 'Shape'");
        require(error.range.start.line == 1, "expected at the document's own declaration");
    });

    harness.addTest("MYT-718 an interface repeated with other names, order and import aliases", []() {
        Workspace ws;
        ws.dir.createFile("Item.mt", "class Item { public constructor() {} }\n");
        ws.dir.createFile("Store.mt",
            "import { Item } from \"Item.mt\";\n"
            "interface Store<T> { function put(T value, Item at): void; function <K> get(K key): T?; }\n");
        ws.open("main.mt",
            "import { Item as Slot } from \"Item.mt\";\nimport * from \"Store.mt\";\n"
            "interface Store<E> { function <Q> get(Q q): E?; function put(E e, Slot s): void; }\n");
        ws.requireClean("the compiler accepts this");
        ws.docMgr.updateDocument(ws.uri,
            "import { Item as Slot } from \"Item.mt\";\nimport * from \"Store.mt\";\n"
            "interface Store<E> { function <Q> get(Q q): E; function put(E e, Slot s): void; }\n", 2);
        requireMessage(ws.onlyError(), "duplicate interface declaration: 'Store'");
    });

    harness.addTest("MYT-718 no duplicate: one file imported twice, an interface repeated", [interfaceText]() {
        Workspace ws;
        ws.dir.createFile("ShapeInterface.mt", interfaceText);
        ws.dir.createFile("Again.mt", "import * from \"ShapeInterface.mt\";\n");
        ws.open("main.mt", "import * from \"Again.mt\";\nimport * from \"ShapeInterface.mt\";\n" + interfaceText);
        ws.requireClean("the compiler accepts this");
    });
}

// MYT-742: and functions, whose parameter types count too.
void registerDuplicateFunctionTests(LspTestHarness& harness) {
    const std::string area = "function area(int side): int { return side * side; }\n";

    harness.addTest("MYT-742 a function declared here and in an imported file", [area]() {
        Workspace ws;
        ws.dir.createFile("Area.mt", area);
        ws.open("main.mt", "import * from \"Area.mt\";\n" + area + "function area(string side): int { return 0; }\n");
        const Diagnostic error = ws.onlyError();
        requireMessage(error, "duplicate function signature: 'area(int)'");
        require(error.range.start.line == 1, "expected at the document's own declaration");
    });

    harness.addTest("MYT-742 a function declared twice in one file, and in two imports", [area]() {
        Workspace ws;
        ws.open("main.mt", area + area);
        requireMessage(ws.onlyError(), "duplicate function signature: 'area(int)'");

        Workspace imports;
        imports.dir.createFile("A.mt", area);
        imports.dir.createFile("B.mt", area);
        imports.open("main.mt", "import * from \"A.mt\";\nimport * from \"B.mt\";\nprint(1);\n");
        const Diagnostic error = imports.onlyError();
        requireMessage(error, "duplicate function signature: 'area(int)'");
        require(error.range.start.line == 1, "expected at the import that brings the second one");
    });

    harness.addTest("MYT-742 no duplicate: overloads, one file imported twice, an alias of another class", [area]() {
        Workspace ws;
        ws.dir.createFile("Item.mt", "class Item { public constructor() {} }\nclass Thing { public constructor() {} }\n");
        ws.dir.createFile("Area.mt", area + "import { Item as It } from \"Item.mt\";\nfunction use(It it): void {}\n");
        ws.dir.createFile("Again.mt", "import * from \"Area.mt\";\n");
        ws.open("main.mt", "import * from \"Again.mt\";\nimport * from \"Area.mt\";\n"
                           "import { Thing as It } from \"Item.mt\";\n"
                           "function area(float side): float { return side; }\nfunction use(It it): void {}\n");
        ws.requireClean("the compiler accepts this");
    });
}

void registerOrganizeTests(LspTestHarness& harness) {
    harness.addTest("MYT-718 Organize Imports keeps the import getClass() uses", []() {
        Workspace ws;
        ws.dir.createFile("lib/reflect/Class.mt", kSmallLibrary);
        const std::string import = "import { Class } from \"lib/reflect/Class.mt\";\n\n";
        ws.open("main.mt", import + kPoint + "print(p.getClass());\n");
        CodeActionHandler handler(&ws.docMgr);
        require(handler.organizeImportsAction(ws.uri).edit->changes.at(ws.uri).empty(), "nothing to change");
    });
}

} // namespace

void ImplicitReflectionTestSuite::registerTests(LspTestHarness& harness) {
    registerCompletionTests(harness);
    registerMissingLibraryTests(harness);
    registerClashTests(harness);
    registerProxyTests(harness);
    registerDuplicateTypeTests(harness);
    registerDuplicateFunctionTests(harness);
    registerOrganizeTests(harness);
}

} // namespace mtype::lsp::test
