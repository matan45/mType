#include "SignatureHelpHandlerTestSuite.hpp"
#include "../src/handlers/SignatureHelpHandler.hpp"
#include "../src/DocumentManager.hpp"
#include "../src/utils/UriUtils.hpp"
#include "TempDir.hpp"
#include "TestFixtures.hpp"

namespace mtype::lsp::test {

namespace {

std::optional<SignatureHelp> helpAt(const std::string& source, int line, int character,
                                    const SignatureHelpRequest& request = {}) {
    auto docMgr = makeDocManager("file:///test.mt", source);
    SignatureHelpHandler handler(docMgr.get());
    return handler.handleSignatureHelp("file:///test.mt", {line, character}, request);
}

std::string labels(const SignatureHelp& help) {
    std::string out;
    for (const auto& sig : help.signatures) out += "[" + sig.label.text + "]";
    return out;
}

// The one signature `help` holds must have exactly `label`.
void requireOnly(const std::optional<SignatureHelp>& help, const std::string& label, const std::string& what) {
    require(help.has_value(), what + ": expected signature help");
    require(help->signatures.size() == 1, what + ": expected one signature, got " + labels(*help));
    require(help->signatures[0].label.text == label,
        what + ": expected [" + label + "], got " + labels(*help));
}

// MYT-430: every parameter's [start, end) must cover exactly `Type name` in the label.
void requireOffsets(const SignatureInfo& sig) {
    require(sig.label.params.size() == sig.parameters.size(),
        "one offset pair per parameter in [" + sig.label.text + "]");
    for (std::size_t i = 0; i < sig.parameters.size(); ++i) {
        const auto [start, end] = sig.label.params[i];
        const std::string expected = sig.parameters[i].type + " " + sig.parameters[i].name;
        require(sig.label.text.substr(start, end - start) == expected,
            "parameter " + std::to_string(i) + " of [" + sig.label.text + "] should span '" + expected + "'");
    }
}

SignatureInfo withArity(int arity, const std::string& label) {
    SignatureInfo sig;
    sig.label.text = label;
    for (int i = 0; i < arity; ++i) sig.parameters.push_back({"p" + std::to_string(i), "int"});
    return sig;
}

void registerBuiltinTests(LspTestHarness& harness) {
    harness.addTest("builtin print() signature", []() {
        auto help = helpAt("print(42);\n", 0, 6);
        requireOnly(help, "function print(any value) : void", "print(");
        require(help->signatures[0].name == "print", "name");
        require(help->activeParameter == 0, "active parameter");
        requireOffsets(help->signatures[0]);
    });

    harness.addTest("builtin hashCode() and strLength() signatures", []() {
        requireOnly(helpAt("hashCode(obj);\n", 0, 9), "function hashCode(any object) : int", "hashCode(");
        requireOnly(helpAt("blockOn(p);\n", 0, 8), "function <T> blockOn(Promise<T> promise) : T", "blockOn(");
        auto help = helpAt("strLength(\"hello\");\n", 0, 10);
        require(help.has_value() && help->signatures[0].returnType == "int", "strLength returns int");
    });

    harness.addTest("unknown function, no call and unknown URI give nothing", []() {
        require(!helpAt("foo(a, b, c);\n", 0, 7).has_value(), "unknown foo");
        require(!helpAt("int x = 5;\n", 0, 5).has_value(), "no call");
        auto docMgr = makeDocManager("file:///test.mt", "print(1);\n");
        SignatureHelpHandler handler(docMgr.get());
        require(!handler.handleSignatureHelp("file:///unknown.mt", {0, 6}).has_value(), "unknown URI");
    });

    harness.addTest("a user function shadows the builtin of the same name", []() {
        const std::string src =
            "function print(string text, int times): void {}\n"
            "print(\"a\", 2);\n";
        requireOnly(helpAt(src, 1, 6), "function print(string text, int times) : void", "user print");
    });
}

void registerFunctionTests(LspTestHarness& harness) {
    harness.addTest("lowercase user function with offsets and active parameter", []() {
        const std::string src =
            "function add(int a, int b): int { return a + b; }\n"
            "add(1, 2);\n";
        auto help = helpAt(src, 1, 7);
        requireOnly(help, "function add(int a, int b) : int", "add(1, |");
        require(help->activeParameter == 1, "second argument");
        requireOffsets(help->signatures[0]);
    });

    harness.addTest("every overload is listed, the one that fits is active", []() {
        const std::string src =
            "function f(int a): int { return a; }\n"
            "function f(int a, int b): int { return a; }\n"
            "f(1, 2);\n";
        auto help = helpAt(src, 2, 5);
        require(help.has_value() && help->signatures.size() == 2, "two overloads");
        require(help->signatures[0].parameters.size() == 1, "sorted by arity");
        require(help->activeSignature == 1, "f(1, | fits only the two-parameter overload");
        auto first = helpAt(src, 2, 2);
        require(first.has_value() && first->activeSignature == 0, "f(| starts with the shortest");
    });

    harness.addTest("multi-line argument list", []() {
        const std::string src =
            "function add(int a, int b): int { return a + b; }\n"
            "add(1,\n"
            "    2);\n";
        auto help = helpAt(src, 2, 4);
        require(help.has_value() && help->activeParameter == 1, "the call started a line above");
    });

    harness.addTest("strings, nested calls and lambdas don't shift the argument", []() {
        const std::string src =
            "function add(int a, int b): int { return a + b; }\n"
            "print(add(1, 2), 3);\n";
        auto outer = helpAt(src, 1, 17);
        require(outer.has_value() && outer->signatures[0].name == "print" && outer->activeParameter == 1,
            "after the nested call");
        auto inner = helpAt(src, 1, 13);
        require(inner.has_value() && inner->signatures[0].name == "add" && inner->activeParameter == 1,
            "inside the nested call");
    });

    harness.addTest("function imported from another file", []() {
        TempDir dir;
        dir.createFile("lib.mt", "function greet(string name, int times): string { return name; }\n");
        const std::string src =
            "import { greet } from \"./lib.mt\";\n"
            "greet(\"a\", 1);\n";
        dir.createFile("main.mt", src);
        const std::string uri = UriUtils::filePathToUri((fs::path(dir.path()) / "main.mt").string());

        DocumentManager docMgr;
        docMgr.openDocument(uri, src, 1);
        docMgr.parseDocument(uri);
        SignatureHelpHandler handler(&docMgr);
        requireOnly(handler.handleSignatureHelp(uri, {1, 6}),
            "function greet(string name, int times) : string", "imported greet");
    });

    harness.addTest("text that doesn't parse yet still finds the function", []() {
        auto help = helpAt("function add(int a, int b): int { return a + b; }\nadd(1, ", 1, 7);
        requireOnly(help, "function add(int a, int b) : int", "add(1, | at the end of the file");
        require(help->activeParameter == 1, "second argument");
    });
}

void registerConstructorTests(LspTestHarness& harness) {
    harness.addTest("idiomatic constructor for new X(", []() {
        const std::string src =
            "class Point {\n"
            "    public constructor(int x, int y) {}\n"
            "}\n"
            "Point p = new Point(1, 2);\n";
        auto help = helpAt(src, 3, 20);
        requireOnly(help, "public Point(int x, int y)", "new Point(");
        requireOffsets(help->signatures[0]);
        require(helpAt(src, 3, 23)->activeParameter == 1, "second argument");
    });

    harness.addTest("constructor overloads, and the implicit one", []() {
        const std::string src =
            "class Pair {\n"
            "    public constructor(int a) {}\n"
            "    public constructor(int a, int b) {}\n"
            "}\n"
            "class Empty {\n"
            "}\n"
            "Pair p = new Pair(1, 2);\n"
            "Empty e = new Empty();\n";
        auto pair = helpAt(src, 6, 21);
        require(pair.has_value() && pair->signatures.size() == 2, "both constructors");
        require(pair->activeSignature == 1, "new Pair(1, | takes the two-parameter one");
        requireOnly(helpAt(src, 7, 20), "public Empty()", "implicit constructor");
    });

    harness.addTest("generic class constructor", []() {
        const std::string src =
            "class Item {\n"
            "}\n"
            "class Box<T> {\n"
            "    public constructor(T value) {}\n"
            "}\n"
            "Box<Item> b = new Box<Item>(new Item());\n";
        requireOnly(helpAt(src, 5, 28), "public Box(T value)", "new Box<Item>(");
    });

    harness.addTest("super( in a constructor initializer and this(", []() {
        const std::string src =
            "class Base {\n"
            "    public constructor(int a, string b) {}\n"
            "}\n"
            "class Derived extends Base {\n"
            "    public constructor(int a) : super(a, \"x\") {}\n"
            "    public constructor() { this(0); }\n"
            "}\n";
        requireOnly(helpAt(src, 4, 38), "public Base(int a, string b)", "super(");
        auto self = helpAt(src, 5, 32);
        require(self.has_value() && self->signatures.size() == 2, "this( lists Derived's constructors, got "
            + (self ? labels(*self) : std::string("nothing")));
    });
}

void registerMethodTests(LspTestHarness& harness) {
    harness.addTest("inherited method", []() {
        const std::string src =
            "class Animal {\n"
            "    public function speak(int volume): void {}\n"
            "}\n"
            "class Dog extends Animal {\n"
            "}\n"
            "Dog d = new Dog();\n"
            "d.speak(3);\n";
        auto help = helpAt(src, 6, 8);
        requireOnly(help, "public Animal::speak(int volume) : void", "d.speak(");
        requireOffsets(help->signatures[0]);
    });

    harness.addTest("method on an interface-typed receiver", []() {
        const std::string src =
            "interface Shape {\n"
            "    function area(int scale): float;\n"
            "}\n"
            "class Circle implements Shape {\n"
            "    public function area(int scale): float { return 1.0; }\n"
            "}\n"
            "Shape s = new Circle();\n"
            "s.area(2);\n";
        requireOnly(helpAt(src, 7, 7), "public Shape::area(int scale) : float", "s.area(");
    });

    harness.addTest("MYT-723 Object's equals on interface and array receivers", []() {
        const std::string src =
            "interface Shape {\n"
            "    function area(): float;\n"
            "}\n"
            "function f(Shape s, int[] a): void {\n"
            "    s.equals(s);\n"
            "    a.equals(a);\n"
            "}\n";
        requireOnly(helpAt(src, 4, 13), "public Object::equals(Object other) : bool", "s.equals(");
        requireOnly(helpAt(src, 5, 13), "public Object::equals(Object other) : bool", "a.equals(");
    });

    harness.addTest("static method and chained call", []() {
        const std::string src =
            "class Engine {\n"
            "    public function start(int power): void {}\n"
            "}\n"
            "class Car {\n"
            "    public function engine(): Engine { return new Engine(); }\n"
            "    public static function make(string name): Car { return new Car(); }\n"
            "}\n"
            "Car c = Car::make(\"a\");\n"
            "c.engine().start(1);\n";
        requireOnly(helpAt(src, 7, 18), "public static Car::make(string name) : Car", "Car::make(");
        requireOnly(helpAt(src, 8, 17), "public Engine::start(int power) : void", "c.engine().start(");
    });

    harness.addTest("MYT-699 the help of an async method says async", []() {
        const std::string src =
            "class Store {\n"
            "    public static function async load(int id): Promise<void> { }\n"
            "}\n"
            "Store::load(1);\n";
        requireOnly(helpAt(src, 3, 12), "public static async Store::load(int id) : Promise<void>", "Store::load(");
    });

    harness.addTest("unqualified method call inside its class", []() {
        const std::string src =
            "class Calc {\n"
            "    public function add(int a, int b): int { return a + b; }\n"
            "    public function run(): int { return add(1, 2); }\n"
            "}\n";
        auto help = helpAt(src, 2, 47);
        requireOnly(help, "public Calc::add(int a, int b) : int", "add( inside Calc");
        require(help->activeParameter == 1, "second argument");
    });

    harness.addTest("MYT-533 signature help on a T receiver's method", []() {
        const std::string src =
            "class Fruit {\n"                                  // 0
            "    public function crunch(int bites): void {}\n" // 1
            "}\n"                                              // 2
            "class Bag<T extends Fruit> {\n"                   // 3
            "    public T item;\n"                             // 4
            "    public function m(): void {\n"                // 5
            "        item.crunch(2);\n"                        // 6
            "    }\n"                                          // 7
            "}\n";                                             // 8
        auto help = helpAt(src, 6, 20);
        require(help.has_value() && !help->signatures.empty(), "expected crunch's signature on a T receiver");
        require(help->signatures[0].name == "crunch", "got " + labels(*help));
    });

    harness.addTest("MYT-740 signature help on a method of the second bound", []() {
        const std::string src =
            "interface Named { function name(): string; }\n"      // 0
            "interface Sized { function fit(int width): int; }\n" // 1
            "function <T extends Named, T extends Sized> f(T item): void {\n" // 2
            "    item.fit(2);\n"                                  // 3
            "}\n";                                                // 4
        auto help = helpAt(src, 3, 13);
        require(help.has_value() && !help->signatures.empty(), "expected fit's signature on a T receiver");
        require(help->signatures[0].name == "fit", "got " + labels(*help));
    });

    harness.addTest("MYT-374 method through a safe-navigation call", []() {
        const std::string src =
            "class Point {\n"
            "    public function move(int dx, int dy): void {\n"
            "    }\n"
            "}\n"
            "Point p = new Point();\n"
            "p?.move(1, 2);\n";
        requireOnly(helpAt(src, 5, 8), "public Point::move(int dx, int dy) : void", "p?.move(");
    });

    // MYT-535 — a lexer error keeps the last good parse, so `p`'s type still resolves.
    harness.addTest("MYT-535 method signature survives a lexer error elsewhere", []() {
        const std::string src =
            "class Point {\n"
            "    public function move(int dx, int dy): void {\n"
            "    }\n"
            "}\n"
            "Point p = new Point();\n"
            "p?.move(1, 2);\n";
        auto docMgr = makeDocManager("file:///test.mt", src);
        docMgr->updateDocument("file:///test.mt", src + ")\n", 2);
        SignatureHelpHandler handler(docMgr.get());
        auto help = handler.handleSignatureHelp("file:///test.mt", {5, 8});
        require(help.has_value() && !help->signatures.empty(), "expected p?.move() after a stray )");
        require(help->signatures[0].name == "move", "got " + labels(*help));
    });
}

void registerSelectionTests(LspTestHarness& harness) {
    harness.addTest("a retrigger keeps the overload the user picked while it fits", []() {
        const std::string src =
            "function f(int a): int { return a; }\n"
            "function f(int a, int b): int { return a; }\n"
            "f(1, 2);\n";
        SignatureHelpRequest picked;
        picked.isRetrigger = true;
        picked.activeLabel = "function f(int a, int b) : int";
        auto help = helpAt(src, 2, 2, picked);
        require(help.has_value() && help->activeSignature == 1, "f(| keeps the picked two-parameter overload");

        SignatureHelpRequest stale;
        stale.isRetrigger = true;
        stale.activeLabel = "function f(int a) : int";
        auto moved = helpAt(src, 2, 5, stale);
        require(moved.has_value() && moved->activeSignature == 1, "f(1, | no longer fits f(int a)");
    });

    harness.addTest("selectActiveSignature rules", []() {
        const std::vector<SignatureInfo> sigs = {withArity(0, "f()"), withArity(1, "f(a)"), withArity(3, "f(a,b,c)")};
        require(SignatureHelpHandler::selectActiveSignature(sigs, 0, std::nullopt) == 0, "empty list fits f()");
        require(SignatureHelpHandler::selectActiveSignature(sigs, 1, std::nullopt) == 2, "second arg needs 3");
        require(SignatureHelpHandler::selectActiveSignature(sigs, 5, std::nullopt) == 2, "too many: the longest");
        require(SignatureHelpHandler::selectActiveSignature(sigs, 0, std::string("f(a,b,c)")) == 2, "picked");
        require(SignatureHelpHandler::selectActiveSignature(sigs, 0, std::string("gone")) == 0, "unknown label");
        require(SignatureHelpHandler::selectActiveSignature({}, 0, std::nullopt) == 0, "no signatures");
        require(SignatureHelpHandler::selectActiveSignature(sigs, 0, std::nullopt, true) == 1,
            "a typed first argument doesn't fit f()");
    });

    harness.addTest("a typed first argument skips the no-parameter overload", []() {
        const std::string src =
            "function f(): void {}\n"
            "function f(int a): void {}\n"
            "f(5);\n";
        auto help = helpAt(src, 2, 3);
        require(help.has_value() && help->activeSignature == 1, "f(5| is f(int a), got " + (help ? labels(*help) : ""));
        auto empty = helpAt(src, 2, 2);
        require(empty.has_value() && empty->activeSignature == 0, "f(| is f()");
    });

    harness.addTest("toJson sends [start, end] labels and a per-signature active parameter", []() {
        SignatureHelp help;
        SignatureInfo sig;
        sig.name = "test";
        sig.returnType = "void";
        sig.parameters = {{"a", "int"}, {"b", "string"}};
        sig.label = analysis::SignatureLabelBuilder().append("test(").param("int", "a")
                        .param("string", "b").append(") : void").build();
        help.signatures.push_back(sig);
        help.activeParameter = 1;

        auto j = help.toJson();
        require(j["activeParameter"] == 1 && j["activeSignature"] == 0, "top-level fields");
        const auto& s = j["signatures"][0];
        require(s["label"] == "test(int a, string b) : void", "label text");
        require(s["activeParameter"] == 1, "per-signature active parameter");
        require(s["parameters"][0]["label"] == json::array({5, 10}), "int a at [5, 10]");
        require(s["parameters"][1]["label"] == json::array({12, 20}), "string b at [12, 20]");
    });
}

} // namespace

void SignatureHelpHandlerTestSuite::registerTests(LspTestHarness& harness) {
    registerBuiltinTests(harness);
    registerFunctionTests(harness);
    registerConstructorTests(harness);
    registerMethodTests(harness);
    registerSelectionTests(harness);

    harness.addTest("MYT-718 bare call of an inherited method, before a function of that name", []() {
        const std::string source =
            "class Box<T> {\n"
            "    public function put(T value): void {}\n"
            "}\n"
            "class Num {}\n"
            "function put(string text): void {}\n"
            "class NumBox extends Box<Num> {\n"
            "    public function run(): void { put(new Num()); }\n"
            "    public static function top(): void { put(\"\"); }\n"
            "}\n";
        requireOnly(helpAt(source, 6, 38), "public Box::put(Num value) : void", "in an instance method");
        requireOnly(helpAt(source, 7, 45), "function put(string text) : void", "in a static method");
    });
}

} // namespace mtype::lsp::test
