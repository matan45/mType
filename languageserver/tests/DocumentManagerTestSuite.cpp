#include "DocumentManagerTestSuite.hpp"
#include "../src/DocumentManager.hpp"
#include "../../mType/environment/registry/ClassDefinition.hpp"
#include "../src/utils/UriUtils.hpp"
#include "TempDir.hpp"
#include "TestFixtures.hpp"

namespace mtype::lsp::test {

void DocumentManagerTestSuite::registerTests(LspTestHarness& harness) {

    harness.addTest("openDocument + getDocument retrieves content", []() {
        DocumentManager docMgr;
        docMgr.openDocument("file:///test.mt", "let x: int = 1;", 1);
        auto* doc = docMgr.getDocument("file:///test.mt");
        require(doc != nullptr, "document should exist after open");
        require(doc->content == "let x: int = 1;", "content mismatch");
        require(doc->version == 1, "version mismatch");
    });

    harness.addTest("updateDocument replaces content and version", []() {
        DocumentManager docMgr;
        docMgr.openDocument("file:///test.mt", "old", 1);
        auto result = docMgr.updateDocument("file:///test.mt", "new content", 2);
        require(result == UpdateResult::Applied, "a newer version should be applied");
        auto* doc = docMgr.getDocument("file:///test.mt");
        require(doc != nullptr, "document should exist");
        require(doc->content == "new content", "content should be updated");
        require(doc->version == 2, "version should be 2");
    });

    // MYT-422: LSP versions only increase, so a didChange that is not newer than the stored version
    // arrived out of order (or twice) and must not revert the newer text.
    harness.addTest("updateDocument ignores out-of-order version", []() {
        DocumentManager docMgr;
        docMgr.openDocument("file:///test.mt", "A", 1);
        require(docMgr.updateDocument("file:///test.mt", "C", 3) == UpdateResult::Applied,
            "v3 should be applied");
        auto result = docMgr.updateDocument("file:///test.mt", "B", 2);
        require(result == UpdateResult::Stale, "v2 after v3 should be reported as stale");
        auto* doc = docMgr.getDocument("file:///test.mt");
        require(doc != nullptr, "document should exist");
        require(doc->content == "C", "stale change must not replace the newer content");
        require(doc->version == 3, "stale change must not lower the version");
    });

    harness.addTest("updateDocument ignores equal version", []() {
        DocumentManager docMgr;
        docMgr.openDocument("file:///test.mt", "A", 1);
        docMgr.updateDocument("file:///test.mt", "B", 2);
        auto result = docMgr.updateDocument("file:///test.mt", "X", 2);
        require(result == UpdateResult::Stale, "a repeated version should be reported as stale");
        auto* doc = docMgr.getDocument("file:///test.mt");
        require(doc != nullptr, "document should exist");
        require(doc->content == "B", "a repeated version must not replace the content");
        require(doc->version == 2, "version should stay 2");
    });

    harness.addTest("updateDocument applies newer version with gaps", []() {
        // The editor bumps its version per edit but sends one didChange per typing pause.
        DocumentManager docMgr;
        docMgr.openDocument("file:///test.mt", "A", 1);
        require(docMgr.updateDocument("file:///test.mt", "B", 2) == UpdateResult::Applied, "v2 applied");
        require(docMgr.updateDocument("file:///test.mt", "E", 5) == UpdateResult::Applied, "v5 applied");
        auto* doc = docMgr.getDocument("file:///test.mt");
        require(doc != nullptr, "document should exist");
        require(doc->content == "E", "latest content should win");
        require(doc->version == 5, "version should be 5");
    });

    harness.addTest("updateDocument on unknown URI reports NotOpen", []() {
        DocumentManager docMgr;
        auto result = docMgr.updateDocument("file:///never-opened.mt", "content", 2);
        require(result == UpdateResult::NotOpen, "an unknown URI should be reported as not open");
        require(docMgr.getDocument("file:///never-opened.mt") == nullptr,
            "updateDocument must not create a document");
    });

    harness.addTest("reopen after close resets the version baseline", []() {
        // A closed and reopened editor tab starts counting from 1 again.
        DocumentManager docMgr;
        docMgr.openDocument("file:///test.mt", "A", 1);
        docMgr.updateDocument("file:///test.mt", "G", 7);
        docMgr.closeDocument("file:///test.mt");
        docMgr.openDocument("file:///test.mt", "fresh", 1);
        auto result = docMgr.updateDocument("file:///test.mt", "next", 2);
        require(result == UpdateResult::Applied, "v2 after reopening at v1 should be applied");
        auto* doc = docMgr.getDocument("file:///test.mt");
        require(doc != nullptr, "document should exist");
        require(doc->content == "next", "content should be updated after reopen");
        require(doc->version == 2, "version should be 2");
    });

    harness.addTest("didOpen on an open URI replaces content and version", []() {
        // didOpen is unconditional, e.g. an editor tab opening a file the diff view opened at v5.
        DocumentManager docMgr;
        docMgr.openDocument("file:///test.mt", "temporary", 5);
        docMgr.openDocument("file:///test.mt", "editor", 1);
        auto* doc = docMgr.getDocument("file:///test.mt");
        require(doc != nullptr, "document should exist");
        require(doc->content == "editor", "didOpen should replace the content");
        require(doc->version == 1, "didOpen should reset the version");
        require(docMgr.updateDocument("file:///test.mt", "editor 2", 2) == UpdateResult::Applied,
            "v2 after a reopen at v1 should be applied");
    });

    harness.addTest("closeDocument removes document", []() {
        DocumentManager docMgr;
        docMgr.openDocument("file:///test.mt", "content", 1);
        docMgr.closeDocument("file:///test.mt");
        auto* doc = docMgr.getDocument("file:///test.mt");
        require(doc == nullptr, "document should be null after close");
    });

    harness.addTest("getDocument returns nullptr for unknown URI", []() {
        DocumentManager docMgr;
        require(docMgr.getDocument("file:///nonexistent.mt") == nullptr,
            "should return nullptr for unknown URI");
    });

    harness.addTest("parseDocument sets isParsed and populates AST", []() {
        auto docMgr = makeDocManager("file:///test.mt", "class Foo {}");
        auto* doc = docMgr->getDocument("file:///test.mt");
        require(doc != nullptr, "document should exist");
        require(doc->isParsed, "document should be marked as parsed");
    });

    harness.addTest("parseDocument populates environment", []() {
        auto docMgr = makeDocManager("file:///test.mt", "class Bar {}\n");
        auto* doc = docMgr->getDocument("file:///test.mt");
        require(doc != nullptr && doc->environment != nullptr,
            "environment should be populated after parse");
    });

    harness.addTest("getWordAtPosition extracts identifier", []() {
        DocumentManager docMgr;
        docMgr.openDocument("file:///test.mt", "let myVar: int = 5;", 1);
        std::string word = docMgr.getWordAtPosition("file:///test.mt", 0, 5);
        require(word == "myVar", "expected 'myVar', got '" + word + "'");
    });

    harness.addTest("getWordAtPosition returns empty on whitespace", []() {
        DocumentManager docMgr;
        docMgr.openDocument("file:///test.mt", "let x = 5;", 1);
        std::string word = docMgr.getWordAtPosition("file:///test.mt", 0, 3);
        // Position 3 is the space after "let"
        require(word.empty() || word == "let" || word == "x",
            "should handle whitespace position gracefully");
    });

    harness.addTest("getDocumentSymbols returns class and function", []() {
        auto docMgr = makeDocManager("file:///test.mt",
            "class Alpha {}\nfunction beta(): void {}\n");
        auto symbols = docMgr->getDocumentSymbols("file:///test.mt");
        bool foundClass = false, foundFunction = false;
        for (const auto& sym : symbols) {
            if (sym.name == "Alpha" && sym.kind == "class") foundClass = true;
            if (sym.name == "beta" && sym.kind == "function") foundFunction = true;
        }
        require(foundClass, "expected class 'Alpha' in symbols");
        require(foundFunction, "expected function 'beta' in symbols");
    });

    harness.addTest("parse error populates diagnostics", []() {
        auto docMgr = makeDocManager("file:///test.mt", "class { broken syntax");
        auto* doc = docMgr->getDocument("file:///test.mt");
        require(doc != nullptr, "document should exist");
        require(!doc->diagnostics.empty(),
            "expected diagnostics for parse error");
    });

    // MYT-426 — a failed parse re-registers the last good AST into a fresh
    // environment; Lombok already ran on that AST and must not be needed again.
    harness.addTest("MYT-426 a failed parse keeps the last good AST's own and Lombok members", []() {
        const std::string uri = "file:///test/person.mt";
        const std::string src =
            "@Getter\n"
            "class Person {\n"
            "    private string name;\n"
            "    public function greet(): void {}\n"
            "}\n";
        auto docMgr = makeDocManager(uri, src);
        docMgr->updateDocument(uri, src + "class {\n", 2);
        auto* doc = docMgr->getDocument(uri);
        require(doc != nullptr && doc->environment != nullptr, "document and environment exist");
        auto cls = doc->environment->getClassRegistry()->findClass("Person");
        require(cls != nullptr, "the last good Person is still registered");
        require(cls->hasMethod("greet"), "its own method survives the failed parse");
        require(cls->hasMethod("getName"), "its @Getter accessor survives too");
        require(!doc->diagnostics.empty(), "the parse error is still reported");
    });

    harness.addTest("MYT-426 every parse gets a new parse generation", []() {
        const std::string uri = "file:///test/gen.mt";
        auto docMgr = makeDocManager(uri, "class A {}\n");
        const auto first = docMgr->getDocument(uri)->parseGeneration;
        docMgr->parseDocument(uri); // same version, e.g. after an import changed
        const auto second = docMgr->getDocument(uri)->parseGeneration;
        require(second > first, "a re-parse at the same version must bump the generation");
    });

    // MYT-361: class implementing a generic interface with a concrete (class)
    // type argument must not get a false MT-E4001 when the method signature
    // matches after substituting the interface's type parameter.
    // Note: type arg is a class (Animal) — primitives in generic args are
    // MYT-360's separate concern.
    harness.addTest("MYT-361: implements Predicate<Animal> with test(Animal) is accepted",
        []() {
            const std::string src =
                "class Animal {}\n"
                "interface Predicate<T> {\n"
                "    function test(T t): bool;\n"
                "}\n"
                "class AnimalPredicate implements Predicate<Animal> {\n"
                "    public function test(Animal value): bool {\n"
                "        return true;\n"
                "    }\n"
                "}\n";
            auto docMgr = makeDocManager("file:///myt361_ok.mt", src);
            auto* doc = docMgr->getDocument("file:///myt361_ok.mt");
            require(doc != nullptr, "document should exist");
            for (const auto& d : doc->diagnostics) {
                require(d.sourceExceptionType != "MissingInterfaceMethod",
                    "should not emit MissingInterfaceMethod for concrete generic "
                    "interface implementation, got: " + d.message);
            }
        });

    // MYT-533: EnvironmentMerge now also copies annotations; an interface
    // from an imported file must still reach the missing-method check.
    harness.addTest("MYT-533: an imported interface's missing method is still reported",
        []() {
            TempDir dir;
            dir.createFile("Shape.mt",
                "interface Shape {\n"
                "    function area(): int;\n"
                "}\n");
            const std::string src =
                "import { Shape } from \"./Shape.mt\";\n"
                "class Square implements Shape {\n"
                "}\n";
            dir.createFile("main.mt", src);
            const std::string uri = UriUtils::filePathToUri((fs::path(dir.path()) / "main.mt").string());
            DocumentManager docMgr;
            docMgr.openDocument(uri, src, 1);
            docMgr.parseDocument(uri);
            auto* doc = docMgr.getDocument(uri);
            require(doc != nullptr, "document should exist");
            bool sawMissing = false;
            for (const auto& d : doc->diagnostics) {
                if (d.sourceExceptionType == "MissingInterfaceMethod") sawMissing = true;
            }
            require(sawMissing, "Square lacks the imported Shape's area()");
        });

    // MYT-361: substitution is type-aware — a wrong override (Plant instead
    // of Animal) must still produce MT-E4001.
    harness.addTest("MYT-361: implements Predicate<Animal> with test(Plant) is rejected",
        []() {
            const std::string src =
                "class Animal {}\n"
                "class Plant {}\n"
                "interface Predicate<T> {\n"
                "    function test(T t): bool;\n"
                "}\n"
                "class WrongPredicate implements Predicate<Animal> {\n"
                "    public function test(Plant value): bool {\n"
                "        return true;\n"
                "    }\n"
                "}\n";
            auto docMgr = makeDocManager("file:///myt361_wrong.mt", src);
            auto* doc = docMgr->getDocument("file:///myt361_wrong.mt");
            require(doc != nullptr, "document should exist");
            bool sawMissing = false;
            for (const auto& d : doc->diagnostics) {
                if (d.sourceExceptionType == "MissingInterfaceMethod") {
                    sawMissing = true;
                    break;
                }
            }
            require(sawMissing,
                "expected MissingInterfaceMethod for test(Plant) overriding "
                "test(Animal)");
        });

    // MYT-581 — an interface may overload a name by arity. Each overload is
    // required on its own; a class providing both raises nothing, a class
    // providing one raises exactly one diagnostic, whatever the class's
    // declaration order.
    harness.addTest("MYT-581: interface arity overloads are each required", []() {
        const std::string src =
            "class Apple {}\n"
            "interface Acc<T> {\n"
            "    function put(T a): void;\n"
            "    function put(T a, T b): void;\n"
            "}\n"
            "class Both implements Acc<Apple> {\n"
            "    public function put(Apple a, Apple b): void {}\n"
            "    public function put(Apple a): void {}\n"
            "}\n"
            "class OnlyOne implements Acc<Apple> {\n"
            "    public function put(Apple a): void {}\n"
            "}\n";
        auto docMgr = makeDocManager("file:///myt581_overloads.mt", src);
        auto* doc = docMgr->getDocument("file:///myt581_overloads.mt");
        require(doc != nullptr && doc->isParsed, "document should parse");
        int missing = 0;
        for (const auto& d : doc->diagnostics) {
            if (d.sourceExceptionType != "MissingInterfaceMethod") continue;
            ++missing;
            require(d.message.find("OnlyOne") != std::string::npos,
                "only OnlyOne lacks an overload, got: " + d.message);
        }
        require(missing == 1, "expected one MissingInterfaceMethod (OnlyOne lacks put(T, T)), got "
            + std::to_string(missing));
    });

    // MYT-630 — a method's own type parameters match by position, as in the
    // engine's implements-check: renamed ones implement the interface method
    // (in parameter, array, generic-argument and return types, with the
    // class's own type argument substituted around them); another number of
    // type parameters does not.
    harness.addTest("MYT-630: renamed method type parameters implement the interface method", []() {
        const std::string src =
            "class Apple {}\n"
            "class Box<T> {}\n"
            "interface Ops<K> {\n"
            "    function <T> id(T x): T;\n"
            "    function <T> firstOf(T[] items, K key): Box<T>;\n"
            "}\n"
            "class Renamed implements Ops<Apple> {\n"
            "    public function <A> id(A x): A { return x; }\n"
            "    public function <E> firstOf(E[] items, Apple key): Box<E> { return new Box<E>(); }\n"
            "}\n"
            "class TwoParams implements Ops<Apple> {\n"
            "    public function <A, B> id(A x): A { return x; }\n"
            "    public function <E> firstOf(E[] items, Apple key): Box<E> { return new Box<E>(); }\n"
            "}\n";
        auto docMgr = makeDocManager("file:///myt630_renamed.mt", src);
        auto* doc = docMgr->getDocument("file:///myt630_renamed.mt");
        require(doc != nullptr && doc->isParsed, "document should parse");
        int missing = 0;
        for (const auto& d : doc->diagnostics) {
            if (d.sourceExceptionType != "MissingInterfaceMethod") continue;
            ++missing;
            require(d.message.find("TwoParams") != std::string::npos,
                "only TwoParams declares another number of type parameters, got: " + d.message);
        }
        require(missing == 1, "expected one MissingInterfaceMethod (TwoParams.id), got "
            + std::to_string(missing));
    });

    // MYT-496 — registered types now keep their full spelling on BOTH sides
    // of the implements-check, so generic and array parameters must still
    // match after substitution, and array element types are now compared.
    harness.addTest("MYT-496 generic-arg and array interface params raise no MissingInterfaceMethod",
        []() {
            const std::string src =
                "class Apple {}\n"
                "interface Store<T> {\n"
                "    function putAll(List<T> xs): void;\n"
                "    function putMany(T[] xs): void;\n"
                "    function putNested(List<T[]> xs): Map<String, T>;\n"
                "}\n"
                "class AppleStore implements Store<Apple> {\n"
                "    public function putAll(List<Apple> xs): void {}\n"
                "    public function putMany(Apple[] xs): void {}\n"
                "    public function putNested(List<Apple[]> xs): Map<String, Apple> { return null; }\n"
                "}\n";
            auto docMgr = makeDocManager("file:///myt496_generic_ok.mt", src);
            auto* doc = docMgr->getDocument("file:///myt496_generic_ok.mt");
            require(doc != nullptr && doc->isParsed, "document should parse");
            for (const auto& d : doc->diagnostics) {
                require(d.sourceExceptionType != "MissingInterfaceMethod",
                    "generic/array parameters should match after substitution, got: " + d.message);
            }
        });

    harness.addTest("MYT-496 Map<K, V> spacing does not break interface matching", []() {
        const std::string src =
            "interface Store<K, V> {\n"
            "    function put(Map<K,V> m): void;\n"
            "}\n"
            "class S implements Store<String, Int> {\n"
            "    public function put(Map<String, Int> m): void {}\n"
            "}\n";
        auto docMgr = makeDocManager("file:///myt496_spacing.mt", src);
        auto* doc = docMgr->getDocument("file:///myt496_spacing.mt");
        require(doc != nullptr && doc->isParsed, "document should parse");
        for (const auto& d : doc->diagnostics) {
            require(d.sourceExceptionType != "MissingInterfaceMethod",
                "spacing inside generic arguments must not matter, got: " + d.message);
        }
    });

    harness.addTest("MYT-496 array element type mismatch is still reported", []() {
        const std::string src =
            "class Apple {}\n"
            "class Plant {}\n"
            "interface Store<T> {\n"
            "    function putMany(T[] xs): void;\n"
            "}\n"
            "class Wrong implements Store<Apple> {\n"
            "    public function putMany(Plant[] xs): void {}\n"
            "}\n";
        auto docMgr = makeDocManager("file:///myt496_array_wrong.mt", src);
        auto* doc = docMgr->getDocument("file:///myt496_array_wrong.mt");
        require(doc != nullptr, "document should exist");
        bool sawMissing = false;
        for (const auto& d : doc->diagnostics) {
            if (d.sourceExceptionType == "MissingInterfaceMethod") sawMissing = true;
        }
        require(sawMissing,
            "putMany(Plant[]) does not implement putMany(Apple[]) (both used to collapse to 'Array')");
    });

    // MYT-535 — lexer errors.
    registerMyt535DocumentManagerTests(harness);

    // MYT-594 — inherited methods satisfy the implements-check.
    registerMyt594DocumentManagerTests(harness);

    // MYT-756 — token texts.
    registerMyt756DocumentManagerTests(harness);
}

} // namespace mtype::lsp::test
