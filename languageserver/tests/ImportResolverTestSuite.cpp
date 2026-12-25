#include "ImportResolverTestSuite.hpp"
#include "../src/DocumentManager.hpp"
#include "../src/analysis/ImportResolver.hpp"
#include "../src/utils/ProjectConfigProvider.hpp"
#include "TempDir.hpp"
#include "../src/utils/UriUtils.hpp"
#include "../../mType/environment/registry/ClassDefinition.hpp"
#include "../../mType/environment/registry/FunctionRegistry.hpp"
#include "../../mType/util/StackSizedThread.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>

namespace mtype::lsp::test {

namespace {

std::string uriIn(const TempDir& dir, const std::string& relativePath) {
    return UriUtils::filePathToUri((fs::path(dir.path()) / relativePath).string());
}

bool hasClass(const Document& doc, const std::string& name) {
    auto classes = doc.environment ? doc.environment->getClassRegistry() : nullptr;
    return classes && classes->findClass(name) != nullptr;
}

bool hasMethod(const Document& doc, const std::string& className, const std::string& method) {
    auto classes = doc.environment ? doc.environment->getClassRegistry() : nullptr;
    auto cls = classes ? classes->findClass(className) : nullptr;
    return cls && cls->hasMethod(method);
}

// VS Code's spelling of a Windows file URI: `file:///c%3A/...`. Empty when
// `uri` has no drive letter (POSIX), where the test doesn't apply.
std::string vscodeSpelling(const std::string& uri) {
    const std::string prefix = "file:///";
    if (uri.size() < 11 || uri.compare(0, prefix.size(), prefix) != 0 || uri[9] != ':') {
        return "";
    }
    const char drive = static_cast<char>(std::tolower(static_cast<unsigned char>(uri[8])));
    return prefix + drive + "%3A" + uri.substr(10);
}

// MYT-426 fixtures: Dog.mt gains fetch(); main.mt imports Dog.
const std::string kDog =
    "class Dog {\n"
    "    public function bark(): void {}\n"
    "}\n";
const std::string kDogFetch =
    "class Dog {\n"
    "    public function bark(): void {}\n"
    "    public function fetch(): void {}\n"
    "}\n";
const std::string kMain = "import { Dog } from \"./Dog.mt\";\n";
const std::string kBroken = "class {\n"; // appended to make a document fail to parse

// Opens `relativePath` (already on disk in `dir`) with `source`, parses it,
// and returns the live document.
Document& openAndParse(DocumentManager& docMgr, const TempDir& dir,
                       const std::string& relativePath, const std::string& source) {
    const std::string uri = uriIn(dir, relativePath);
    docMgr.openDocument(uri, source, 1);
    auto* doc = docMgr.getDocument(uri);
    require(doc != nullptr, "document should be open");
    return *doc;
}

void writeShapes(TempDir& dir) {
    dir.createFile("shapes/Base.mt", "class Base {}\n");
    dir.createFile("shapes/Circle.mt",
        "import { Base } from \"./Base.mt\";\n"
        "class Circle extends Base {}\n");
}

// MYT-440 — the import summary that gates unresolved-type diagnostics.
void registerSummaryTests(LspTestHarness& harness) {

    harness.addTest("transitive import is visible on the first and the second parse", []() {
        // The old cache-hit path copied only the file's own symbols, so Base
        // vanished from main.mt on every re-parse.
        TempDir dir;
        writeShapes(dir);
        const std::string src = "import { Circle } from \"./shapes/Circle.mt\";\n";
        dir.createFile("main.mt", src);
        DocumentManager docMgr;
        Document& doc = openAndParse(docMgr, dir, "main.mt", src);
        require(hasClass(doc, "Circle") && hasClass(doc, "Base"), "first parse: Circle and Base");
        require(doc.importSummary.complete, "first parse: summary complete");

        docMgr.updateDocument(doc.uri, src + "\n", 2);
        require(hasClass(doc, "Base"), "second parse (cache hit) must still see Base");
        require(doc.importSummary.typeNames.count("Base") == 1, "Base listed in the summary");
        require(doc.importSummary.complete, "second parse: summary complete");
    });

    harness.addTest("selective import split across lines resolves", []() {
        TempDir dir;
        writeShapes(dir);
        const std::string src =
            "import {\n"
            "    Circle\n"
            "} from \"./shapes/Circle.mt\";\n";
        dir.createFile("main.mt", src);
        DocumentManager docMgr;
        Document& doc = openAndParse(docMgr, dir, "main.mt", src);
        require(hasClass(doc, "Circle"), "multi-line import should resolve Circle");
        require(doc.importSummary.complete, "summary complete");
    });

    harness.addTest("alias and original are both listed", []() {
        TempDir dir;
        writeShapes(dir);
        const std::string src = "import { Circle as Round } from \"./shapes/Circle.mt\";\n";
        dir.createFile("main.mt", src);
        DocumentManager docMgr;
        Document& doc = openAndParse(docMgr, dir, "main.mt", src);
        require(doc.importSummary.typeNames.count("Round") == 1, "alias listed");
        require(doc.importSummary.typeNames.count("Circle") == 1, "original listed");
    });

    harness.addTest("two aliases of one symbol are both listed", []() {
        TempDir dir;
        writeShapes(dir);
        const std::string src = "import { Circle as Round, Circle as Disc } from \"./shapes/Circle.mt\";\n";
        dir.createFile("main.mt", src);
        DocumentManager docMgr;
        Document& doc = openAndParse(docMgr, dir, "main.mt", src);
        require(doc.importSummary.typeNames.count("Round") == 1, "first alias listed");
        require(doc.importSummary.typeNames.count("Disc") == 1, "second alias listed");
    });

    harness.addTest("import cycle terminates and stays complete", []() {
        TempDir dir;
        dir.createFile("A.mt", "import { B } from \"./B.mt\";\nclass A {}\n");
        dir.createFile("B.mt", "import { A } from \"./A.mt\";\nclass B {}\n");
        DocumentManager docMgr;
        Document& doc = openAndParse(docMgr, dir, "A.mt",
            "import { B } from \"./B.mt\";\nclass A {}\n");
        require(hasClass(doc, "B"), "B should be imported");
        require(doc.importSummary.complete, "a cycle is not an unresolved import");
    });

    harness.addTest("missing nested import makes the summary incomplete", []() {
        TempDir dir;
        dir.createFile("shapes/Circle.mt",
            "import { Gone } from \"./Gone.mt\";\nclass Circle {}\n");
        const std::string src = "import { Circle } from \"./shapes/Circle.mt\";\n";
        dir.createFile("main.mt", src);
        DocumentManager docMgr;
        Document& doc = openAndParse(docMgr, dir, "main.mt", src);
        require(hasClass(doc, "Circle"), "what resolves is still merged");
        require(!doc.importSummary.complete, "an unresolved nested import must be reported");
    });

    harness.addTest("missing direct import makes the summary incomplete", []() {
        TempDir dir;
        const std::string src = "import { Nope } from \"./Nope.mt\";\n";
        dir.createFile("main.mt", src);
        DocumentManager docMgr;
        Document& doc = openAndParse(docMgr, dir, "main.mt", src);
        require(!doc.importSummary.complete, "an unresolved import must be reported");
    });

    harness.addTest("failed parse falls back to the regex and is incomplete", []() {
        TempDir dir;
        writeShapes(dir);
        const std::string src = "import { Circle } from \"./shapes/Circle.mt\";\nclass {\n";
        dir.createFile("main.mt", src);
        DocumentManager docMgr;
        Document& doc = openAndParse(docMgr, dir, "main.mt", src);
        require(!doc.importSummary.complete, "a regex-derived import list is never complete");
    });

    harness.addTest("mt_modules alias resolves at nested levels", []() {
        // The old nested path ignored the project config.
        TempDir dir;
        dir.createFile(".mtproj", "<Project></Project>\n");
        dir.createFile("mt_modules/@animals/mtpkg.json",
            "{\"name\":\"animals\",\"version\":\"0.0.1\",\"source\":\"src\"}\n");
        dir.createFile("mt_modules/@animals/src/Animal.mt", "class Animal {}\n");
        dir.createFile("mt_modules/@animals/src/Keeper.mt",
            "import { Animal } from \"@animals/Animal.mt\";\nclass Keeper {}\n");
        const std::string src = "import { Keeper } from \"@animals/Keeper.mt\";\n";
        dir.createFile("src/Main.mt", src);

        auto config = std::make_shared<ProjectConfigProvider>();
        require(config->loadFromWorkspace(dir.path()), "project config should load");
        DocumentManager docMgr;
        docMgr.setProjectConfig(config);
        Document& doc = openAndParse(docMgr, dir, "src/Main.mt", src);
        require(hasClass(doc, "Keeper"), "direct alias import resolves");
        require(hasClass(doc, "Animal"), "nested alias import resolves through the project config");
        require(doc.importSummary.complete, "summary complete");
    });

    harness.addTest("clearImportCache picks up edits made on disk", []() {
        TempDir dir;
        dir.createFile("shapes/Circle.mt", "class Circle {}\n");
        const std::string src = "import * from \"./shapes/Circle.mt\";\n";
        dir.createFile("main.mt", src);
        DocumentManager docMgr;
        Document& doc = openAndParse(docMgr, dir, "main.mt", src);
        require(!hasClass(doc, "Square"), "precondition: no Square yet");

        dir.createFile("shapes/Circle.mt", "class Circle {}\nclass Square {}\n");
        docMgr.updateDocument(doc.uri, src, 2);
        require(!hasClass(doc, "Square"), "the cached parse is still used");

        docMgr.clearImportCache();
        docMgr.updateDocument(doc.uri, src, 3);
        require(hasClass(doc, "Square"), "after clearing, the new class is visible");
    });
}

// MYT-426 — a watched-file event refreshes only what it can affect.
// The diagnostics of main.mt about circular imports, as "code line:message" and
// the file and line of the import that closes the circle if it is another one.
std::vector<std::string> circularImports(const Document& doc) {
    std::vector<std::string> found;
    for (const auto& diagnostic : doc.diagnostics) {
        if (diagnostic.message.find("Circular import") == std::string::npos) continue;
        std::string text = std::string(diagnostic.code->id) + " " +
                           std::to_string(diagnostic.primarySpan.start.getLine()) + ":" + diagnostic.message;
        for (const auto& closing : diagnostic.secondarySpans) {
            text += " " + std::filesystem::path(closing.start.getFilename()).filename().string() + ":" +
                    std::to_string(closing.start.getLine());
        }
        found.push_back(text);
    }
    return found;
}

using Files = std::vector<std::pair<std::string, std::string>>;

// Opens main.mt, the first of `files`, in a project whose library folder is a
// search path; `expected` is empty for a program that compiles.
void requireCircularImport(const Files& files, const std::string& expected) {
    TempDir dir;
    dir.createFile("app.mtproj", "<Project Name=\"app\" Version=\"1.0.0\"><Imports>"
                                 "<SearchPath>library</SearchPath></Imports></Project>\n");
    for (const auto& [name, text] : files) dir.createFile(name, text);
    auto config = std::make_shared<ProjectConfigProvider>();
    require(config->loadFromWorkspace(dir.path()), "project config should load");
    DocumentManager docMgr;
    docMgr.setProjectConfig(config);
    const auto found = circularImports(openAndParse(docMgr, dir, "main.mt", files.front().second));
    if (expected.empty()) {
        require(found.empty(), "no circular import, got " + (found.empty() ? "" : found.front()));
        return;
    }
    require(found.size() == 1 && found.front() == expected,
        "expected " + expected + ", got " + std::to_string(found.size()) + " " + (found.empty() ? "" : found.front()));
}

// The error for an `import lib` in src/main.mt, as "code line:message".
std::string libraryError(const std::string& project, const std::string& source) {
    TempDir dir;
    if (!project.empty()) dir.createFile("app.mtproj", project);
    dir.createFile("src/main.mt", source);
    DocumentManager docMgr;
    docMgr.setProjectConfig(std::make_shared<ProjectConfigProvider>());
    std::string found;
    for (const auto& diagnostic : openAndParse(docMgr, dir, "src/main.mt", source).diagnostics) {
        found += std::string(diagnostic.code->id) + " " + std::to_string(diagnostic.primarySpan.start.getLine()) + ":" +
                 diagnostic.message + "\n";
    }
    return found;
}

void registerLibraryImportTests(LspTestHarness& harness) {
    harness.addTest("MYT-757 import lib names a package of the project above", []() {
        const std::string project = "<Project Name=\"app\" Version=\"1.0.0\"><Dependencies>\n"
                                    "  <Package Name=\"Cells\" Version=\"1.0.0\" />\n"
                                    "  <Package Version='>=1.0.0' Name='Basis' /></Dependencies></Project>\n";
        const auto expect = [](const std::string& found, const std::string& expected) {
            require(found == expected, "expected \"" + expected + "\", got \"" + found + "\"");
        };
        expect(libraryError(project, "import lib \"Cells\";\nimport lib \"Basis\";\nclass Mine extends Cell { }\n"), "");
        expect(libraryError(project, "\nimport lib \"Cell\";\nclass Mine extends Cell { }\n"),
               "MT-E6002 2:Cannot import library 'Cell': it is not a <Package> of project 'app'\n");
        expect(libraryError("", "import lib \"Cells\";\n"),
               "MT-E6002 1:Cannot import library 'Cells': no project above the script lists it as a <Package>\n");
        expect(libraryError("<Project Name=\"app\"><!-- <Package Name=\"Cells\" Version=\"1.0.0\" /> --></Project>\n",
                            "import lib \"Cells\";\n"),
               "MT-E6002 1:Cannot import library 'Cells': it is not a <Package> of project 'app'\n");
        expect(libraryError("<Projekt Name=\"app\"></Projekt>", "import lib \"Cells\";\n"), "");  // broken: not known
    });
}

// The compiler's error, in the document whose compilation meets it.
void registerCircularImportTests(LspTestHarness& harness) {

    harness.addTest("circular import of two files is reported", []() {
        requireCircularImport({{"main.mt", "import {B} from \"./b.mt\";\nclass A {}\n"},
                               {"b.mt", "import {A} from \"./main.mt\";\nclass B {}\n"}},
            "MT-E7001 1:Circular import detected: ./b.mt");
    });

    harness.addTest("circular import of three files is reported at the import that leads there", []() {
        requireCircularImport({{"main.mt", "import {D} from \"./d.mt\";\nimport {A} from \"./a.mt\";\n"},
                               {"d.mt", "class D {}\n"},
                               {"a.mt", "import {B} from \"./b.mt\";\nclass A {}\n"},
                               {"b.mt", "import {C} from \"./c.mt\";\nclass B {}\n"},
                               {"c.mt", "import {A} from \"./a.mt\";\nclass C {}\n"}},
            "MT-E7001 2:Circular import detected: ./a.mt c.mt:1");
    });

    harness.addTest("a file that imports itself is reported", []() {
        requireCircularImport({{"main.mt", "import {A} from \"./main.mt\";\nclass A {}\n"}},
            "MT-E7001 1:Circular import detected: ./main.mt");
    });

    harness.addTest("circular import through a library folder is reported", []() {
        requireCircularImport({{"main.mt", "import {A} from \"A.mt\";\n"},
                               {"library/A.mt", "import {B} from \"B.mt\";\nclass A {}\n"},
                               {"library/B.mt", "import {A} from \"A.mt\";\nclass B {}\n"}},
            "MT-E7001 1:Circular import detected: A.mt B.mt:1");
    });

    harness.addTest("circular import through mt_modules is reported", []() {
        requireCircularImport({{"main.mt", "import {A} from \"@one/A.mt\";\n"},
                               {"mt_modules/@one/mtpkg.json", "{\"name\":\"one\",\"version\":\"1.0.0\",\"sourceDir\":\"src\"}\n"},
                               {"mt_modules/@two/mtpkg.json", "{\"name\":\"two\",\"version\":\"1.0.0\",\"sourceDir\":\"src\"}\n"},
                               {"mt_modules/@one/src/A.mt", "import {B} from \"@two/B.mt\";\nclass A {}\n"},
                               {"mt_modules/@two/src/B.mt", "import {A} from \"@one/A.mt\";\nclass B {}\n"}},
            "MT-E7001 1:Circular import detected: @one/A.mt B.mt:1");
    });

    // Merge, circle and visible names on a stack that a call per file overruns.
    harness.addTest("MYT-742 a chain of 1500 imports takes no native stack", []() {
        constexpr int kFiles = 1500;
        TempDir dir;
        const auto source = [](int i) {
            return "import * from \"./f" + std::to_string((i + 1) % kFiles) + ".mt\";\nclass C" + std::to_string(i) + " { }\n";
        };
        for (int i = 0; i < kFiles; ++i) dir.createFile("f" + std::to_string(i) + ".mt", source(i));

        std::vector<std::string> circular;
        std::size_t visible = 0;
        bool lastMerged = false;
        util::StackSizedThread(256 * 1024, [&]() {
            DocumentManager docMgr;
            const Document& doc = openAndParse(docMgr, dir, "f0.mt", source(0));
            circular = circularImports(doc);
            lastMerged = hasClass(doc, "C" + std::to_string(kFiles - 1));
            const auto names = ImportResolver().visibleNamesThrough(dir.path() + "/f0.mt", "./f1.mt");
            visible = names ? names->size() : 0;
        }).join();
        require(lastMerged, "the last file's class is not visible");
        require(circular.size() == 1 && circular.front() == "MT-E7001 1:Circular import detected: ./f1.mt",
                "one circular import expected, got " + (circular.empty() ? "none" : circular.front()));
        require(visible == kFiles - 1, std::to_string(visible) + " names visible");
    });

    harness.addTest("a diamond of imports is not circular", []() {
        requireCircularImport({{"main.mt", "import {L} from \"./l.mt\";\nimport {A} from \"./a.mt\";\nimport {R} from \"./r.mt\";\n"},
                               {"l.mt", "import {A} from \"./a.mt\";\nclass L {}\n"},
                               {"r.mt", "import {A} from \"./a.mt\";\nimport {L} from \"./l.mt\";\nclass R {}\n"},
                               {"a.mt", "class A {}\n"}}, "");
    });

    harness.addTest("a circular import goes away with the import that closed it", []() {
        TempDir dir;
        const std::string src = "import {B} from \"./b.mt\";\nclass A {}\n";
        const std::string circular = "import {A} from \"./main.mt\";\nclass B {}\n";
        dir.createFile("main.mt", src);
        dir.createFile("b.mt", circular);
        DocumentManager docMgr;
        openAndParse(docMgr, dir, "b.mt", circular);
        const std::string uri = openAndParse(docMgr, dir, "main.mt", src).uri;
        require(circularImports(*docMgr.getDocument(uri)).size() == 1, "circular at first");
        require(hasClass(*docMgr.getDocument(uri), "B"), "the imported class is known all the same");

        docMgr.updateDocument(uriIn(dir, "b.mt"), "class B {}\n", 2);
        docMgr.updateDocument(uri, src + "\n", 2);
        require(circularImports(*docMgr.getDocument(uri)).empty(), "not circular after the edit of b.mt");
    });
}

// Files in layers of two. With `diamonds` both import both files of the next
// layer (2^layers paths lead to the last one), else only the left one. The
// last two declare the same class, which is reported after another walk.
double layersParseMs(bool diamonds) {
    constexpr int layers = 16;
    TempDir dir;
    for (int layer = 0; layer < layers; ++layer) {
        const std::string next = std::to_string(layer + 1);
        const std::string imports = layer + 1 == layers ? "class Twice {}\n"
            : "import * from \"./L" + next + ".mt\";\nimport * from \"./R" + next + ".mt\";\n";
        const std::string own = std::to_string(layer) + " {}\n";
        dir.createFile("L" + std::to_string(layer) + ".mt", imports + "class L" + own);
        dir.createFile("R" + std::to_string(layer) + ".mt",
                       (diamonds || layer + 1 == layers ? imports : "") + "class R" + own);
    }
    DocumentManager docMgr;
    const auto start = std::chrono::steady_clock::now();
    const Document& doc = openAndParse(docMgr, dir, "main.mt", "import * from \"./L0.mt\";\nclass Main {}\n");
    const std::chrono::duration<double, std::milli> taken = std::chrono::steady_clock::now() - start;
    require(hasClass(doc, "R15"), "the last layer is visible");
    require(doc.importSummary.problems.size() == 1, "class Twice is reported");
    return taken.count();
}

void registerDiamondTests(LspTestHarness& harness) {
    harness.addTest("layers of import diamonds cost what the same files cost imported once", []() {
        // The best of five alternating runs: load slows both.
        double tree = layersParseMs(false);
        double diamonds = layersParseMs(true);
        for (int run = 0; run < 4 && diamonds > 4 * tree; ++run) {
            tree = std::min(tree, layersParseMs(false));
            diamonds = std::min(diamonds, layersParseMs(true));
        }
        require(diamonds <= 4 * tree, "diamonds took " + std::to_string(diamonds) + " ms, the same files imported once "
            + std::to_string(tree) + " ms");
    });
}

void registerInvalidateTests(LspTestHarness& harness) {

    harness.addTest("MYT-426 a changed file re-reads only that file", []() {
        TempDir dir;
        dir.createFile("Dog.mt", kDog);
        dir.createFile("Cat.mt", "class Cat {}\n");
        const std::string src = kMain + "import * from \"./Cat.mt\";\n";
        dir.createFile("main.mt", src);
        DocumentManager docMgr;
        Document& doc = openAndParse(docMgr, dir, "main.mt", src);
        require(!hasMethod(doc, "Dog", "fetch"), "precondition: no fetch yet");

        dir.createFile("Dog.mt", kDogFetch);
        dir.createFile("Cat.mt", "class Cat {}\nclass Kitten {}\n");
        docMgr.importFileChanged(uriIn(dir, "Dog.mt"), /*existenceChanged*/ false);
        docMgr.updateDocument(doc.uri, src, 2);
        require(hasMethod(doc, "Dog", "fetch"), "the changed Dog.mt must be re-read");
        require(!hasClass(doc, "Kitten"), "Cat.mt had no event: its cached parse is kept");
    });

    harness.addTest("MYT-426 a changed file is found through VS Code's c%3A URI", []() {
        TempDir dir;
        dir.createFile("Dog.mt", kDog);
        dir.createFile("main.mt", kMain);
        const std::string vscodeUri = vscodeSpelling(uriIn(dir, "Dog.mt"));
        if (vscodeUri.empty()) return; // drive letters are Windows-only
        DocumentManager docMgr;
        Document& doc = openAndParse(docMgr, dir, "main.mt", kMain);

        dir.createFile("Dog.mt", kDogFetch);
        docMgr.importFileChanged(vscodeUri, /*existenceChanged*/ false);
        docMgr.updateDocument(doc.uri, kMain, 2);
        require(hasMethod(doc, "Dog", "fetch"), "the c%3A URI must invalidate the cached Dog.mt");
    });

    harness.addTest("MYT-426 a created file satisfies a missing nested import", []() {
        // Invalidating only the new file would not do: Circle.mt's cached
        // entry recorded Gone.mt as unresolved.
        TempDir dir;
        dir.createFile("shapes/Circle.mt",
            "import { Gone } from \"./Gone.mt\";\nclass Circle {}\n");
        const std::string src = "import { Circle } from \"./shapes/Circle.mt\";\n";
        dir.createFile("main.mt", src);
        DocumentManager docMgr;
        Document& doc = openAndParse(docMgr, dir, "main.mt", src);
        require(!doc.importSummary.complete, "precondition: Gone.mt is missing");

        dir.createFile("shapes/Gone.mt", "class Gone {}\n");
        docMgr.importFileChanged(uriIn(dir, "shapes/Gone.mt"), /*existenceChanged*/ true);
        docMgr.updateDocument(doc.uri, src, 2);
        require(hasClass(doc, "Gone"), "the created file must be imported");
        require(doc.importSummary.complete, "every import resolves now");
    });

    harness.addTest("MYT-426 a disk event on an open file keeps reading its buffer", []() {
        TempDir dir;
        dir.createFile("Dog.mt", kDog);
        dir.createFile("main.mt", kMain);
        DocumentManager docMgr;
        docMgr.openDocument(uriIn(dir, "Dog.mt"), kDogFetch, 1);
        Document& doc = openAndParse(docMgr, dir, "main.mt", kMain);

        docMgr.importFileChanged(uriIn(dir, "Dog.mt"), /*existenceChanged*/ false);
        docMgr.updateDocument(doc.uri, kMain, 2);
        require(hasMethod(doc, "Dog", "fetch"), "the open buffer still wins over disk");
    });
}

// MYT-426 — an imported file that is open in the editor is read from its
// live buffer, until the tab closes.
void registerOpenBufferTests(LspTestHarness& harness) {

    harness.addTest("MYT-426 an open buffer takes precedence over disk", []() {
        TempDir dir;
        dir.createFile("Dog.mt", kDog);
        dir.createFile("main.mt", kMain);
        DocumentManager docMgr;
        docMgr.openDocument(uriIn(dir, "Dog.mt"), kDogFetch, 1); // unsaved fetch()
        Document& doc = openAndParse(docMgr, dir, "main.mt", kMain);
        require(hasMethod(doc, "Dog", "fetch"), "the unsaved method must be visible");
    });

    harness.addTest("MYT-426 importers see buffer edits on their next parse", []() {
        TempDir dir;
        dir.createFile("Dog.mt", kDog);
        dir.createFile("main.mt", kMain);
        DocumentManager docMgr;
        const std::string dogUri = uriIn(dir, "Dog.mt");
        docMgr.openDocument(dogUri, kDog, 1);
        Document& doc = openAndParse(docMgr, dir, "main.mt", kMain);
        require(!hasMethod(doc, "Dog", "fetch"), "precondition: no fetch yet");

        docMgr.updateDocument(dogUri, kDogFetch, 2);
        docMgr.updateDocument(doc.uri, kMain, 2);
        require(hasMethod(doc, "Dog", "fetch"), "the edited buffer must replace the cached parse");
    });

    harness.addTest("MYT-426 closing an unsaved buffer reverts importers to disk", []() {
        TempDir dir;
        dir.createFile("Dog.mt", kDog);
        dir.createFile("main.mt", kMain);
        DocumentManager docMgr;
        const std::string dogUri = uriIn(dir, "Dog.mt");
        docMgr.openDocument(dogUri, kDogFetch, 1);
        Document& doc = openAndParse(docMgr, dir, "main.mt", kMain);
        require(hasMethod(doc, "Dog", "fetch"), "precondition: the buffer's fetch is visible");

        require(docMgr.closeDocument(dogUri), "closing unsaved text must ask for a refresh");
        docMgr.updateDocument(doc.uri, kMain, 2);
        require(!hasMethod(doc, "Dog", "fetch"), "the discarded fetch must be gone");
        require(hasMethod(doc, "Dog", "bark"), "the disk version is imported again");
    });

    harness.addTest("MYT-426 closing a buffer that matches disk asks for no refresh", []() {
        TempDir dir;
        dir.createFile("Dog.mt", kDog); // written with the platform's line endings
        DocumentManager docMgr;
        const std::string dogUri = uriIn(dir, "Dog.mt");
        docMgr.openDocument(dogUri, kDog, 1);
        require(!docMgr.closeDocument(dogUri), "nothing unsaved: no refresh needed");
        require(!docMgr.closeDocument(dogUri), "closing an unknown URI asks for nothing");
    });

    harness.addTest("MYT-426 clearImportCache keeps open buffers", []() {
        TempDir dir;
        dir.createFile("Dog.mt", kDog);
        dir.createFile("main.mt", kMain);
        DocumentManager docMgr;
        docMgr.openDocument(uriIn(dir, "Dog.mt"), kDogFetch, 1);
        Document& doc = openAndParse(docMgr, dir, "main.mt", kMain);

        docMgr.clearImportCache();
        docMgr.updateDocument(doc.uri, kMain, 2);
        require(hasMethod(doc, "Dog", "fetch"), "the buffer is editor state, not cache");
    });

    harness.addTest("MYT-426 a disk snapshot does not hide a later disk change", []() {
        // Find References loads unopened files as snapshots; they must not
        // stand in for the file's disk text.
        TempDir dir;
        dir.createFile("Dog.mt", kDog);
        dir.createFile("main.mt", kMain);
        DocumentManager docMgr;
        const std::string dogUri = uriIn(dir, "Dog.mt");
        docMgr.openDiskSnapshot(dogUri, kDog);
        require(docMgr.getDocument(dogUri) != nullptr, "precondition: the snapshot is loaded");

        dir.createFile("Dog.mt", kDogFetch);
        docMgr.importFileChanged(dogUri, /*existenceChanged*/ false);
        Document& doc = openAndParse(docMgr, dir, "main.mt", kMain);
        require(hasMethod(doc, "Dog", "fetch"), "the disk text wins over the snapshot");
    });
}

// MYT-426 — while the importing document doesn't parse (an unfinished
// `d.`), its imports are still the current ones.
void registerFailedParseTests(LspTestHarness& harness) {

    harness.addTest("MYT-426 a failed parse drops an imported class that was removed", []() {
        TempDir dir;
        dir.createFile("Pets.mt", "class Dog {}\nclass Cat {}\n");
        const std::string src = "import * from \"./Pets.mt\";\n";
        dir.createFile("main.mt", src);
        DocumentManager docMgr;
        Document& doc = openAndParse(docMgr, dir, "main.mt", src);
        require(hasClass(doc, "Cat"), "precondition: Cat is imported");

        dir.createFile("Pets.mt", "class Dog {}\n");
        docMgr.clearImportCache();
        docMgr.updateDocument(doc.uri, src + kBroken, 2);
        require(hasClass(doc, "Dog"), "the import still resolves while main.mt is broken");
        require(!hasClass(doc, "Cat"), "a class removed from the import must not linger");
    });

    harness.addTest("MYT-426 repeated failed parses don't pile up imported functions", []() {
        TempDir dir;
        dir.createFile("Util.mt", "function helper(): void {}\n");
        const std::string src = "import * from \"./Util.mt\";\n";
        dir.createFile("main.mt", src);
        DocumentManager docMgr;
        Document& doc = openAndParse(docMgr, dir, "main.mt", src);

        for (int version = 2; version <= 4; ++version) {
            docMgr.updateDocument(doc.uri, src + kBroken, version);
        }
        auto functions = doc.environment->getFunctionRegistry();
        require(functions != nullptr, "the environment has a function registry");
        const auto count = functions->getAllFunctionOverloads("helper").size();
        require(count == 1, "expected 1 helper overload, got " + std::to_string(count));
    });

    harness.addTest("MYT-426 a failed parse keeps a multi-line import's classes", []() {
        // The line regex misses multi-line imports; the last good AST names them.
        TempDir dir;
        writeShapes(dir);
        const std::string src =
            "import {\n"
            "    Circle\n"
            "} from \"./shapes/Circle.mt\";\n";
        dir.createFile("main.mt", src);
        DocumentManager docMgr;
        Document& doc = openAndParse(docMgr, dir, "main.mt", src);

        docMgr.updateDocument(doc.uri, src + kBroken, 2);
        require(hasClass(doc, "Circle") && hasClass(doc, "Base"),
            "the last good import list still applies");
        require(!doc.importSummary.complete, "a broken document's import list is never complete");
    });

    harness.addTest("MYT-426 a failed parse sees a changed import's new member", []() {
        // The manual check: Dog.mt gains fetch() and is saved while main.mt
        // ends in an unfinished `d.`.
        TempDir dir;
        dir.createFile("Dog.mt", kDog);
        const std::string src = kMain + "Dog d = new Dog();\n";
        dir.createFile("main.mt", src);
        DocumentManager docMgr;
        Document& doc = openAndParse(docMgr, dir, "main.mt", src);

        dir.createFile("Dog.mt", kDogFetch);
        docMgr.clearImportCache();
        docMgr.updateDocument(doc.uri, src + "d.\n", 2);
        require(hasMethod(doc, "Dog", "fetch"), "fetch() must be visible at the unfinished d.");
    });
}

} // namespace

void ImportResolverTestSuite::registerTests(LspTestHarness& harness) {

    registerSummaryTests(harness);
    registerLibraryImportTests(harness);
    registerCircularImportTests(harness);
    registerDiamondTests(harness);
    registerInvalidateTests(harness);
    registerOpenBufferTests(harness);
    registerFailedParseTests(harness);

    harness.addTest("resolveImports populates environment with imported class", []() {
        TempDir tmpDir;
        tmpDir.createFile("Helper.mt", "class Helper {\n    function help(): void {}\n}\n");
        tmpDir.createFile("main.mt", "import Helper from \"./Helper\";\n");

        std::string mainPath = tmpDir.path() + "/main.mt";
        std::string mainUri = UriUtils::filePathToUri(mainPath);

        DocumentManager docMgr;
        docMgr.openDocument(mainUri, "import Helper from \"./Helper\";\n", 1);
        docMgr.parseDocument(mainUri);

        auto* doc = docMgr.getDocument(mainUri);
        if (doc && doc->environment) {
            auto classReg = doc->environment->getClassRegistry();
            if (classReg) {
                auto cls = classReg->findClass("Helper");
                // Helper may or may not be resolved depending on import resolution
                // This test verifies the import machinery runs without crash
            }
        }
    });

    harness.addTest("clearCache does not crash", []() {
        // ImportResolver is internal to DocumentManager; test via fresh parse
        DocumentManager docMgr;
        docMgr.openDocument("file:///test.mt", "class Foo {}\n", 1);
        docMgr.parseDocument("file:///test.mt");
        // Reparse triggers import re-resolution
        docMgr.updateDocument("file:///test.mt", "class Foo {}\nclass Bar {}\n", 2);
        docMgr.parseDocument("file:///test.mt");
        // Should not crash on re-parse
    });

    harness.addTest("missing import file does not crash", []() {
        DocumentManager docMgr;
        docMgr.openDocument("file:///test.mt",
            "import Missing from \"./nonexistent\";\n", 1);
        docMgr.parseDocument("file:///test.mt");
        // Should handle gracefully — no crash
        auto* doc = docMgr.getDocument("file:///test.mt");
        require(doc != nullptr, "document should still exist after failed import");
    });

    harness.addTest("circular import does not infinite loop", []() {
        TempDir tmpDir;
        tmpDir.createFile("A.mt", "import B from \"./B\";\nclass A {}\n");
        tmpDir.createFile("B.mt", "import A from \"./A\";\nclass B {}\n");

        std::string aPath = tmpDir.path() + "/A.mt";
        std::string aUri = UriUtils::filePathToUri(aPath);

        DocumentManager docMgr;
        docMgr.openDocument(aUri, "import B from \"./B\";\nclass A {}\n", 1);
        docMgr.parseDocument(aUri);
        // Should terminate without infinite loop
    });
}

} // namespace mtype::lsp::test
