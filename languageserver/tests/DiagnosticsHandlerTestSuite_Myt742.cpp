// MYT-742 — what a type owes those above it (InheritanceAnalyzer): the abstract
// methods it leaves out and hierarchies that are too deep, with the compiler's
// texts, and the call of the parent's constructor. Registered into
// DiagnosticsHandlerTestSuite.

#include "DiagnosticsHandlerTestSuite.hpp"

#include "TempDir.hpp"
#include "TestFixtures.hpp"
#include "../src/handlers/DiagnosticsHandler.hpp"
#include "../src/utils/LspDiagnosticConverter.hpp"
#include "../src/utils/UriUtils.hpp"

#include <set>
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

    // MYT-750: what a class overrides and implements, by the compiler's checks.
    // "" where the compiler accepts the source.
    struct Rule { std::string name, source, error; };
    const std::vector<Rule> rules{
        {"@Override of an interface method with other types",
         "interface F { function f(string x): string; }\n"
         "class C implements F { public function f(string x): string { return x; }\n"
         "@Override public function f(int x): string { return \"i\"; } }\n",
         "Method 'f' in class 'C' is marked with @Override but does not override any method"},
        {"@Override of a parent's private method",
         "class B { private function f(int x): string { return \"b\"; } }\n"
         "class D extends B { @Override public function f(int x): string { return \"d\"; } }\n",
         "'f' of 'B' is private; declare it public or protected"},
        {"one interface with two type arguments",
         "class A { }\nclass P { }\ninterface Mark<T> { }\nclass X implements Mark<A>, Mark<P> { }\n",
         "Class 'X' implements interface 'Mark' twice: as 'Mark<A>' and as 'Mark<P>'"},
        {"inherited interface overloads of one count",
         "interface F { function f(string x): string; }\ninterface G { function f(int x): string; }\n"
         "interface H extends F, G { }\n",
         "Interface 'H' inherits 'f(string)' from 'F' and 'f(int)' from 'G'"},
        {"f(A) and f(A?) in one class",
         "class A { }\nclass K { public function f(A x): string { return \"a\"; }\n"
         "public function f(A? x): string { return \"b\"; } }\n",
         "'f(A)' has already been declared in class 'K'"},
        {"@Override of an abstract method without a modifier",
         "abstract class B { abstract function f(int x): string; }\n"
         "class D extends B { @Override public function f(int x): string { return \"d\"; } }\n", ""},
        {"an overload beside a parent's private method",
         "class B { private function f(int x): string { return \"b\"; } }\n"
         "class D extends B { public function f(float x): string { return \"d\"; } }\n", ""},
        {"an overload beside the interface method",
         "interface F { function f(string x): string; }\n"
         "class C implements F { public function f(int x): string { return \"i\"; }\n"
         "@Override public function f(string x): string { return x; } }\n", ""},
        {"an own T beside the parent's",
         "class A { }\nclass Bag<T> { public function put(T x): string { return \"bag\"; } }\n"
         "class Leaf<T> extends Bag<A> { @Override public function put(A x): string { return \"A\"; }\n"
         "public function put(T x): string { return \"leaf\"; } }\n"
         "class Low extends Leaf<Bag<A>> { @Override public function put(Bag<A> x): string { return \"low\"; } }\n", ""}};
    for (const auto& rule : rules) {
        harness.addTest("MYT-750 " + rule.name, [rule]() {
            const std::string errors = errorsOf(rule.source);
            require(rule.error.empty() ? errors.empty() : errors.find(rule.error) != std::string::npos,
                    "expected:\n" + rule.error + "\ngot:\n" + errors);
        });
    }

    harness.addTest("MYT-750 overrides without @Override are warned of as by the compiler", []() {
        TempDir dir;
        dir.createFile("shelf.mt",
            "public abstract class Shelf<T> {\n"
            "    public function put(T item): void { }\n"
            "    protected abstract function size(): int;\n"
            "    private function sort(): void { }\n"
            "}\n");
        const std::string uri = UriUtils::filePathToUri(dir.path() + "/main.mt");
        auto docMgr = makeDocManager(uri,
            "import * from \"./shelf.mt\";\n"
            "class Apple { }\n"
            "interface Named { function name(): string; }\n"
            "class Apples extends Shelf<Apple> implements Named {\n"
            "    public function put(Apple item): void { }\n"             // 5: warned
            "    public function put(int count): void { }\n"
            "    @Override protected function size(): int { return 0; }\n"
            "    public function sort(): void { }\n"
            "    public function name(): string { return \"apples\"; }\n"
            "    public function toString(): string { return \"\"; }\n"    // 10: warned
            "}\n");
        std::set<std::string> found;
        for (const auto& d : docMgr->getDocument(uri)->diagnostics) {
            const auto lsp = toLspDiagnostic(d, uri);
            found.insert(std::to_string(lsp.range.start.line + 1) + ": " + lsp.message);
        }
        const std::string text = " overrides parent method without '@Override' annotation";
        require(found == std::set<std::string>{"5: method 'put'" + text, "10: method 'toString'" + text},
                "got:\n" + (found.empty() ? "" : *found.begin()) + "\nof " + std::to_string(found.size()));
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

    harness.addTest("MYT-742 an interface method may be implemented with other nullability", []() {
        const std::string clauses =
            "class Apple { }\n"
            "interface Sink<T> { function take(T x): string; }\n"
            "interface Source<T> { function last(): T; function next(): T?; }\n"
            "interface Row<T> { function all(T[] more): T[]; }\n";
        requireErrors(clauses +
            "class WideSink implements Sink<Apple> { public function take(Apple? x): string { return \"\"; } }\n"
            "class SureSource implements Source<Apple?> {\n"
            "    public function last(): Apple { return new Apple(); }\n"
            "    public function next(): Apple { return new Apple(); }\n"
            "}\n"
            "class SureRow implements Row<Apple?> { public function all(Apple[] more): Apple[] { return more; } }\n",
            "");
        requireErrors(clauses +
            "class StrictSink implements Sink<Apple?> { public function take(Apple x): string { return \"\"; } }\n"
            "class VagueSource implements Source<Apple> {\n"
            "    public function last(): Apple? { return null; }\n"
            "    public function next(): Apple? { return null; }\n"
            "}\n",
            "5:7: class 'StrictSink' must implement interface method 'take'\n"
            "6:7: class 'VagueSource' must implement interface method 'last'\n");
    });

    harness.addTest("MYT-742 an import in a comment names no missing module", []() {
        auto docMgr = makeDocManager("file:///comment.mt",
            "// This file stays so `import * from \".../reflect/Annotation.mt\"`\n"
            "// keeps working.\n"
            "import * from \"gone.mt\";\n"
            "  import { A } from \"gone/too.mt\";\n");
        DiagnosticsHandler handler(docMgr.get());
        std::string missing;
        handler.setPublisher([&missing](const std::string&, const std::vector<Diagnostic>& published) {
            for (const auto& d : published) {
                if (d.message.find("cannot find module") == std::string::npos) continue;
                missing += std::to_string(d.range.start.line + 1) + ": " + d.message + "\n";
            }
        });
        handler.publishDiagnostics("file:///comment.mt");
        require(missing.find("Annotation") == std::string::npos && missing.find("3: ") != std::string::npos &&
                    missing.find("4: ") != std::string::npos,
                "only the imports of lines 3 and 4 are missing, got:\n" + missing);
    });

    harness.addTest("MYT-742 @Override on a method of an interface further up", []() {
        requireErrors(
            "interface Source<T> { function next(T last): T; }\n"
            "interface Middle<K, V> extends Source<V> { }\n"
            "class Same<U> implements Middle<int[], U> { @Override public function next(U last): U { return last; } }\n",
            "");
    });

    harness.addTest("MYT-742 abstract methods of an imported class", []() {
        TempDir dir;
        dir.createFile("shape.mt", "public abstract class Shape { public abstract function area(): float; }\n");
        const std::string uri = UriUtils::filePathToUri(dir.path() + "/main.mt");
        const std::string errors = errorsOf("import * from \"./shape.mt\";\nclass Dot extends Shape { }\n", uri);
        require(errors == "2:7: Concrete class 'Dot' must implement all abstract methods: area\n", errors);
    });

    harness.addTest("A constructor that does not call the parent's is reported", []() {
        requireErrors(
            "class Base { public constructor(int n) { print(n); } }\n"
            "class Bare extends Base { }\n"
            "class Kid extends Base {\n"
            "    public constructor() { }\n"
            "    public constructor(int n) : super(n) { }\n"
            "    public constructor(string s) { this(s.length()); }\n"
            "    public constructor(bool b) : super(1) { this(2); }\n"
            "}\n"
            "class Holder<T> { public T value; public constructor(T value) { this.value = value; } }\n"
            "class Box extends Holder<Base> { public constructor() { } }\n",
            "2:7: Class 'Bare' needs a constructor with ': super(...)': 'Base' has no constructor without parameters\n"
            "4:12: The constructor of 'Kid' needs ': super(...)' after its parameters: "
            "'Base' has no constructor without parameters\n"
            "7:12: The constructor of 'Kid' starts with 'this(...)', which runs the one of 'Base': "
            "remove ': super(...)'\n"
            "10:41: The constructor of 'Box' needs ': super(...)' after its parameters: "
            "'Holder' has no constructor without parameters\n");
    });

    harness.addTest("Parents that need no arguments are silent", []() {
        requireErrors(
            "class Plain { }\n"
            "class Both { public constructor() { } public constructor(int n) { print(n); } }\n"
            "class A extends Plain { public constructor(int n) { print(n); } }\n"
            "class B extends Both { }\n"
            "class C extends B { public constructor(int n) { print(n); } }\n"
            "class D extends Missing { public constructor() { } }\n",
            "6:17: use of undeclared type 'Missing'\n");
    });

    harness.addTest("Constructors of an imported parent, written and generated", []() {
        TempDir dir;
        dir.createFile("base.mt",
            "public class Base { public constructor(int n) { print(n); } }\n"
            "@AllArgsConstructor public class Full { protected int id; }\n"
            "@NoArgsConstructor public class Open { public constructor(int n) { print(n); } }\n");
        const std::string uri = UriUtils::filePathToUri(dir.path() + "/main.mt");
        const std::string errors = errorsOf(
            "import * from \"./base.mt\";\n"
            "class Kid extends Base { }\n"
            "@AllArgsConstructor class Whole extends Full { private int n; }\n"
            "@Data class Record extends Base { private int n; public constructor() : super(1) { } }\n"
            "class Free extends Open { }\n", uri);
        require(errors == "2:7: Class 'Kid' needs a constructor with ': super(...)': "
                          "'Base' has no constructor without parameters\n", errors);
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
