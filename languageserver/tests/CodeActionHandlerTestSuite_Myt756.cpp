// MYT-756 — the "Implement interface methods" quick fix declares a method as
// its interface does: with its type parameters, their bounds and async.

#include "CodeActionHandlerTestSuite.hpp"

#include "../src/handlers/CodeActionHandler.hpp"
#include "../src/DocumentManager.hpp"
#include "../src/analysis/WorkspaceSymbolIndex.hpp"
#include "../src/utils/LSPTypes.hpp"
#include "TestFixtures.hpp"

#include <memory>
#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

const std::string kUri = "file:///myt756_stub.mt";

// The edits of the quick fix for the class declared on the last line but one
// of source: its closing brace has a line of its own.
std::vector<TextEdit> implementEdits(DocumentManager& docMgr, const std::string& source,
                                     std::shared_ptr<analysis::WorkspaceSymbolIndex> index = nullptr) {
    docMgr.openDocument(kUri, source, 1);
    int line = -2;
    for (const char c : source) line += c == '\n';
    CodeActionHandler handler(&docMgr, std::move(index));
    for (const auto& action : handler.handleCodeAction(kUri, Range{{line, 0}, {line, 5}}, {})) {
        if (action.title == "Implement interface methods" && action.edit) return action.edit->changes.at(kUri);
    }
    return {};
}

// The one stub header the quick fix writes for the class.
std::string stubHeader(const std::string& source) {
    DocumentManager docMgr;
    const auto edits = implementEdits(docMgr, source);
    require(edits.size() == 1, "expected one edit, got " + std::to_string(edits.size()));
    const std::string& text = edits.front().newText;
    const std::size_t start = text.find("public function ");
    const std::size_t end = text.find(" {\n", start);
    require(start != std::string::npos && end != std::string::npos, "no method in: " + text);
    require(text.find("public function ", end) == std::string::npos, "more than one method in: " + text);
    return text.substr(start, end - start);
}

void requireStub(const std::string& source, const std::string& expected) {
    const std::string got = stubHeader(source);
    require(got == expected, "expected '" + expected + "', got '" + got + "'");
}

} // namespace

void registerMyt756CodeActionTests(LspTestHarness& harness) {

    harness.addTest("MYT-756 implement interface: a generic method keeps its type parameters", []() {
        requireStub("interface Repo { function <A, B> pair(A a, B b): A; }\n"
                    "class Impl implements Repo {\n}\n",
                    "public function <A, B> pair(A a, B b): A");
    });

    harness.addTest("MYT-756 implement interface: bounds, nullable and array types", []() {
        const std::string named = "interface Named { function name(): string; }\n";
        requireStub(named + "interface Repo<K> { function <T extends Named> best(T? a, K key, T[] all): T?; }\n"
                    "class Impl implements Repo<Named> {\n}\n",
                    "public function <T extends Named> best(T? a, Named key, T[] all): T?");
        requireStub(named + "interface Repo { function <T extends Named, T extends Object> best(T a): int[]; }\n"
                    "class Impl implements Repo {\n}\n",
                    "public function <T extends Named, T extends Object> best(T a): int[]");
    });

    harness.addTest("MYT-756 implement interface: a bound that names the interface's parameter", []() {
        requireStub("class Box<V> {}\nclass Item {}\n"
                    "interface Repo<K> { function <E extends Box<K>> pick(E a): K; }\n"
                    "class Impl implements Repo<Item> {\n}\n",
                    "public function <E extends Box<Item>> pick(E a): Item");
    });

    // The compiler refuses a method type parameter named like the class's.
    harness.addTest("MYT-756 implement interface: a type parameter named like the class's", []() {
        const std::string repo = "class Item {}\n"
                                 "interface Repo<K> { function <T extends K> pick(T a, K key): T; }\n";
        requireStub(repo + "class Impl<T> implements Repo<T> {\n}\n",
                    "public function <T1 extends T> pick(T1 a, T key): T1");
        requireStub(repo + "class Impl<T> implements Repo<Item> {\n}\n",
                    "public function <T1 extends Item> pick(T1 a, Item key): T1");
    });

    harness.addTest("MYT-756 implement interface: an async method", []() {
        requireStub("interface Loader { function async <T> load(T key): Promise<T>; }\n"
                    "class Impl implements Loader {\n}\n",
                    "public function async <T> load(T key): Promise<T>");
    });

    harness.addTest("MYT-756 implement interface: bounds are imported, type parameters are not", []() {
        auto index = std::make_shared<analysis::WorkspaceSymbolIndex>();
        index->reindexFile("file:///T.mt", "class T {}\n");
        index->reindexFile("file:///Named.mt", "interface Named {}\n");
        DocumentManager docMgr;
        const auto edits = implementEdits(docMgr,
            "interface Repo { function <T extends Named> pick(T a): T; }\n"
            "class Impl implements Repo {\n}\n", index);
        std::string all;
        for (const auto& edit : edits) all += edit.newText + "\n---\n";
        require(edits.size() == 2 && all.find("import { Named }") != std::string::npos,
            "expected the stub and the import of Named, got: " + all);
    });

    harness.addTest("MYT-756 implement interface: the class is complete afterwards", []() {
        const std::string before =
            "class Item {}\n"
            "interface Repo<K> {\n"
            "    function <T extends K> pick(T a, K key): T;\n"
            "    function async <T> load(T[] keys): Promise<T?>;\n"
            "    function plain(K? key): void;\n"
            "}\n"
            "class Impl<T> implements Repo<T> {\n}\n";
        DocumentManager docMgr;
        const auto edits = implementEdits(docMgr, before);
        require(edits.size() == 1, "expected one edit");
        // The class's closing brace is the text's last line.
        docMgr.updateDocument(kUri, before.substr(0, before.size() - 2) + edits.front().newText + "}\n", 2);
        const Document& doc = *docMgr.getDocument(kUri);
        require(doc.lastParseSucceeded, "the stubs must parse: " + edits.front().newText);
        for (const auto& diagnostic : doc.diagnostics) {
            require(diagnostic.sourceExceptionType != "MissingInterfaceMethod", diagnostic.message);
        }
        CodeActionHandler handler(&docMgr);
        for (const auto& action : handler.handleCodeAction(kUri, Range{{6, 0}, {6, 5}}, {})) {
            require(action.title != "Implement interface methods", "nothing is left to implement");
        }
    });
}

} // namespace mtype::lsp::test
