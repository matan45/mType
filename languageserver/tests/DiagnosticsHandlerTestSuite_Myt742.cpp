// MYT-742 — what a type owes those above it (InheritanceAnalyzer): the abstract
// methods it leaves out and hierarchies that are too deep, with the compiler's
// texts. Registered into DiagnosticsHandlerTestSuite.

#include "DiagnosticsHandlerTestSuite.hpp"

#include "TempDir.hpp"
#include "TestFixtures.hpp"
#include "../src/utils/LspDiagnosticConverter.hpp"
#include "../src/utils/UriUtils.hpp"

#include <string>

namespace mtype::lsp::test {

namespace {

// The errors of the document, one a line: 1-based line and column, code, message.
std::string errorsOf(const std::string& source, const std::string& uri = "file:///inherit.mt") {
    auto docMgr = makeDocManager(uri, source);
    std::string text;
    for (const auto& d : docMgr->getDocument(uri)->diagnostics) {
        const auto lsp = toLspDiagnostic(d, uri);
        if (lsp.severity != 1) continue;
        text += std::to_string(lsp.range.start.line + 1) + ":" + std::to_string(lsp.range.start.character + 1) +
                ": " + lsp.message + "\n";
    }
    return text;
}

void requireErrors(const std::string& source, const std::string& expected) {
    const std::string errors = errorsOf(source);
    require(errors == expected, "expected:\n" + expected + "got:\n" + errors);
}

// `count` types named prefix0 to prefix<count - 1>, each extending the one before.
std::string chainOf(const std::string& keyword, const std::string& prefix, int count) {
    std::string source = keyword + " " + prefix + "0 { }\n";
    for (int i = 1; i < count; ++i) {
        source += keyword + " " + prefix + std::to_string(i) + " extends " + prefix + std::to_string(i - 1) + " { }\n";
    }
    return source;
}

} // namespace

void registerMyt742DiagnosticsTests(LspTestHarness& harness) {

    harness.addTest("MYT-742 an abstract method that is left out is reported at the class", []() {
        requireErrors(
            "class Late extends Middle { }\n"
            "class Done extends Middle { public function area(): float { return 1.0; } }\n"
            "abstract class Middle extends Shape { public function name(): string { return \"m\"; } }\n"
            "abstract class Shape {\n"
            "    public abstract function area(): float;\n"
            "    public abstract function name(): string;\n"
            "}\n",
            "1:7: Concrete class 'Late' must implement all abstract methods: area\n");
    });

    harness.addTest("MYT-742 each arity of an abstract method needs its own implementation", []() {
        requireErrors(
            "abstract class Shape {\n"
            "    public abstract function scale(int by): int;\n"
            "    public abstract function scale(int x, int y): int;\n"
            "}\n"
            "class Half extends Shape { public function scale(int by): int { return by; } }\n"
            "class Both extends Half { public function scale(int x, int y): int { return x * y; } }\n",
            "5:7: Concrete class 'Half' must implement all abstract methods: scale(int,int)\n");
    });

    harness.addTest("MYT-742 abstract overloads of one arity are told apart by their types", []() {
        const std::string bag =
            "class Apple { }\n"
            "abstract class Bag<T> {\n"
            "    public abstract function put(T x): string;\n"
            "    public abstract function put(int x): string;\n"
            "    public abstract function <A> pick(A a, T b): A;\n"
            "}\n"
            "abstract class Mid<K, V> extends Bag<V> { public function put(int x): string { return \"int\"; } }\n";
        requireErrors(bag +
            "class Full extends Mid<int[], Apple?> {\n"
            "    public function put(Apple x): string { return \"Apple\"; }\n"
            "    public function <B> pick(B a, Apple? b): B { return a; }\n"
            "}\n",
            "");
        requireErrors(bag +
            "class Part extends Mid<int[], Apple> {\n"
            "    public function put(Apple x): string { return \"Apple\"; }\n"
            "    public function <B> pick(Apple a, B b): B { return b; }\n"
            "}\n",
            "8:7: Concrete class 'Part' must implement all abstract methods: pick(A,Apple)\n");
    });

    harness.addTest("MYT-742 a concrete class with an abstract method of its own", []() {
        requireErrors("class Shape { public abstract function area(): float; }\n",
                      "1:7: Concrete class 'Shape' cannot have abstract methods: area\n");
    });

    harness.addTest("MYT-742 generated and generic methods implement abstract ones", []() {
        requireErrors(
            "abstract class Named { public abstract function getName(): string; }\n"
            "class Tag extends Named { @Getter private string name = \"n\"; }\n"
            "abstract class Source<T> { public abstract function next(T last): T; }\n"
            "class Same<U> extends Source<U> { public function next(U last): U { return last; } }\n",
            "");
    });

    harness.addTest("MYT-742 abstract methods of an imported class", []() {
        TempDir dir;
        dir.createFile("shape.mt", "public abstract class Shape { public abstract function area(): float; }\n");
        const std::string uri = UriUtils::filePathToUri(dir.path() + "/main.mt");
        const std::string errors = errorsOf("import * from \"./shape.mt\";\nclass Dot extends Shape { }\n", uri);
        require(errors == "2:7: Concrete class 'Dot' must implement all abstract methods: area\n", errors);
    });

    harness.addTest("MYT-742 an import that is not at the top level", []() {
        requireErrors("function f(): int {\n    import * from \"./shape.mt\";\n    return 1;\n}\n",
                      "2:5: import is only allowed at the top level of a file\n");
    });

    harness.addTest("MYT-742 types with 100 levels above them are silent", []() {
        requireErrors(chainOf("class", "C", 100) + chainOf("interface", "I", 101), "");
    });

    harness.addTest("MYT-742 a hierarchy that is too deep is reported where it gets so", []() {
        requireErrors(chainOf("class", "C", 101),
                      "101:7: Inheritance chain exceeds maximum depth of 100 levels above 'C100'\n");
        requireErrors(chainOf("interface", "I", 102),
                      "102:11: Inheritance chain exceeds maximum depth of 100 levels above 'I101'\n");
    });
}

} // namespace mtype::lsp::test
