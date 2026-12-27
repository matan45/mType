// MYT-744 — members of the result of an overloaded call, registered into
// CompletionHandlerTestSuite: the arguments choose the overload as they do in
// the compiler, not their number alone.

#include "CompletionHandlerTestSuite.hpp"

#include "CompletionTestHelpers.hpp"

#include <string>

namespace mtype::lsp::test {

namespace {

const std::string kPicks =
    "class Apple { public function peel(): void {} }\n"
    "class Golden extends Apple {}\n"
    "class Pear { public function core(): void {} }\n"
    "interface One { function run(int a): int; }\n"
    "interface Two { function run(int a, int b): int; }\n"
    "class Pick {\n"
    "    public constructor() {}\n"
    "    public static function find(int n): Apple { return new Apple(); }\n"
    "    public static function find(string s): Pear { return new Pear(); }\n"
    "    public function take(Apple a): Pear { return new Pear(); }\n"
    "    public function take(Object o): Apple { return new Apple(); }\n"
    "    public function lend(One f): Apple { return new Apple(); }\n"
    "    public function lend(Two f): Pear { return new Pear(); }\n"
    "    public function <T> make(T value): Apple { return new Apple(); }\n"
    "    public function make(string s): Pear { return new Pear(); }\n"
    "}\n"
    "function grow(int n): Apple { return new Apple(); }\n"
    "function grow(string s): Pear { return new Pear(); }\n"
    "function <T> grow(T[] values): Pear { return new Pear(); }\n";

// `call` has the members of Apple, or those of Pear.
void requireResult(const std::string& before, const std::string& call, bool apple, const std::string& after = "") {
    const auto items = completeMarked("file:///myt744.mt", kPicks + before + call + ".|hashCode();\n" + after);
    require(hasItemWithLabel(items, "peel") == apple, call + (apple ? " is an Apple" : " is no Apple"));
    require(hasItemWithLabel(items, "core") != apple, call + (apple ? " is no Pear" : " is a Pear"));
}

// Two classes and a function that name their type parameters alike.
const std::string kBoxes =
    "class Apple { public function peel(): void {} }\n"
    "class Pear { public function core(): void {} }\n"
    "class Box<T> {\n"
    "    public T item;\n"
    "    public function get(): T { return this.item; }\n"
    "    public function <W> with(W w): Box<W> { return new Box<W>(); }\n"
    "    public function <W> same(W w): W { return w; }\n"
    "}\n"
    "interface Source<T> { function <W> conv(W w): W; }\n"
    "function <T> id(T value): T { return value; }\n"
    "class Use<T extends Pear> {\n"
    "    public function go(Box<Apple> box, Source<Apple> source, T t): void {\n"
    "        ";

void requirePear(const std::string& call) {
    const auto items = completeMarked("file:///myt744.mt", kBoxes + call + ".|hashCode();\n    }\n}\n");
    require(hasItemWithLabel(items, "core"), call + " is a Pear");
    require(!hasItemWithLabel(items, "peel"), call + " is no Apple");
}

} // namespace

void registerMyt744CompletionTests(LspTestHarness& harness) {

    harness.addTest("MYT-744 the arguments choose an overloaded static method", []() {
        requireResult("", "Pick::find(1)", true);
        requireResult("", "Pick::find(\"x\")", false);
        requireResult("string name = \"x\";\n", "Pick::find(name)", false);
    });

    harness.addTest("MYT-744 the arguments choose an overloaded instance method", []() {
        const std::string pick = "Pick pick = new Pick();\n";
        requireResult(pick, "pick.take(new Golden())", false);
        requireResult(pick, "pick.take(new Pear())", true);
        requireResult(pick, "pick.lend(a -> a)", true);
        requireResult(pick, "pick.lend((a, b) -> a)", false);
        requireResult(pick, "pick.make(\"x\")", false);
        requireResult(pick, "pick.make(5)", true);
        requireResult(pick, "pick.make<String>(\"x\")", true);
        requireResult(pick, "pick.take(Pick::find(\"x\"))", true);
    });

    harness.addTest("MYT-744 the arguments choose in a bare call and in one of the parent's method", []() {
        const std::string head = "class Child extends Pick {\n    public constructor() : super() {}\n"
                                 "    public function go(string s, Pear p): void {\n        ";
        const std::string tail = "    }\n}\n";
        requireResult(head, "find(s)", false, tail);
        requireResult(head, "find(3)", true, tail);
        requireResult(head, "take(p)", true, tail);
        requireResult(head, "super.take(p)", true, tail);
        requireResult(head, "super.take(new Apple())", false, tail);
    });

    harness.addTest("MYT-744 the arguments choose an overloaded function", []() {
        requireResult("", "grow(1)", true);
        requireResult("", "grow(\"x\")", false);
        requireResult("Apple[] apples = new Apple[1];\n", "grow(apples)", false);
    });

    harness.addTest("MYT-744 type arguments of a call are the caller's types", []() {
        requirePear("box.same<Pear>(new Pear())");
        requirePear("box.with<Pear>(new Pear()).item");
        requirePear("box.same<T>(t)");
        requirePear("box.with<T>(t).get()");
        requirePear("source.conv<T>(t)");
        requirePear("id<T>(t)");
    });

    harness.addTest("MYT-744 a conditional has the type its branches have in common", []() {
        const std::string classes =
            "class Fruit { public function wash(): void {} }\n"
            "class Apple extends Fruit { public function peel(): void {} }\n"
            "class Pear extends Fruit { public function core(): void {} }\n"
            "class Stone { public function throwIt(): void {} }\n"
            "Apple? found = null;\nbool c = true;\n";
        const auto has = [&classes](const std::string& receiver, const std::string& member) {
            return hasItemWithLabel(completeMarked("file:///myt744.mt", classes + receiver + ".|hashCode();\n"), member);
        };
        const std::string siblings = "(c ? new Apple() : new Pear())";
        require(has(siblings, "wash"), "an Apple or a Pear is a Fruit");
        require(!has(siblings, "peel") && !has(siblings, "core"), "a Fruit is neither of them");
        require(!has("(c ? new Apple() : new Stone())", "peel"), "an Apple or a Stone is an Object");
        require(has("(found != null ? found : new Apple())", "peel"), "both branches are Apples");
        require(has("(c ? new Pear() : null)", "core"), "null beside a Pear");
    });

    harness.addTest("The elements of an array literal choose the overload", []() {
        const std::string pick = "class Rack {\n"
                                 "    public constructor() {}\n"
                                 "    public function hang(Apple[] all): Apple { return new Apple(); }\n"
                                 "    public function hang(Object[] all): Pear { return new Pear(); }\n"
                                 "    public function hang(string[] all): Pear { return new Pear(); }\n"
                                 "}\nRack rack = new Rack();\n";
        requireResult(pick, "rack.hang([new Golden(), new Apple()])", true);
        requireResult(pick, "rack.hang([new Golden(), new Pear()])", false);
        requireResult(pick, "rack.hang([\"x\"])", false);
        requireResult(pick + "Apple[] apples = [new Golden()];\n", "rack.hang(apples)", true);
    });

    harness.addTest("MYT-744 an argument of unknown type leaves the choice to the number of arguments", []() {
        const auto items = completeMarked("file:///myt744.mt", kPicks + "Pick::find(missing).|hashCode();\n");
        require(hasItemWithLabel(items, "peel"), "the first overload with one parameter answers");
    });

    harness.addTest("MYT-744 the type of an operation chooses the overload", []() {
        const std::string head = "class Int {\n    public constructor(int v) {}\n"
                                 "    public function add(Int o): Int { return o; }\n}\n"
                                 "class String {\n    public constructor(string v) {}\n}\n"
                                 "class Bool {\n    public constructor(bool v) {}\n}\n"
                                 "class Scale {\n"
                                 "    public static function of(string s): Pear { return new Pear(); }\n"
                                 "    public static function of(int n): Apple { return new Apple(); }\n"
                                 "    public static function of(float f): Pear { return new Pear(); }\n"
                                 "    public static function of(Int i): Pear { return new Pear(); }\n"
                                 "    public static function of(bool b): Apple { return new Apple(); }\n"
                                 "    public static function of(Apple? a): Apple { return new Apple(); }\n"
                                 "    public static function of(String s): Apple { return new Apple(); }\n"
                                 "}\n"
                                 "int n = 1;\nfloat f = 1.5;\nstring s = \"x\";\nInt boxed = new Int(1);\n"
                                 "String text = new String(\"t\");\nBool flag = new Bool(true);\n"
                                 "function box(): Int { return new Int(1); }\n";
        const auto takes = [&head](const std::string& argument, bool apple) {
            requireResult(head, "Scale::of(" + argument + ")", apple);
        };
        takes("s + n", false);
        takes("n + s", false);
        takes("n + 1", true);
        takes("n * f", false);
        takes("n % 2", true);
        takes("n < f", true);
        takes("n == 1 && f > 1.0", true);
        takes("-n", true);
        takes("-f", false);
        takes("!(n == 1)", true);
        takes("boxed + boxed", false);
        takes("boxed + 1", false);
        takes("boxed + box()", true);
        takes("n + boxed", true);
        takes("text + text", true);
        takes("text + 1.5", false);
        takes("n + flag", false);
        takes("n > 0 ? s : \"y\"", false);
        takes("n > 0 ? n : 2", true);
        takes("n > 0 ? n : 2.5", false);
        takes("n > 0 ? null : new Apple()", true);
        takes("boxed isClassOf Int", true);
    });

    harness.addTest("MYT-750 null and the receiver's type arguments choose the overload", []() {
        const std::string head = "class Int { public constructor(int v) {} }\n"
                                 "class Row<T> {\n"
                                 "    public Int? size;\n"
                                 "    public function remove(int i): Pear { return new Pear(); }\n"
                                 "    public function remove(T x): Apple { return new Apple(); }\n"
                                 "    public function put(Pear p): Pear { return p; }\n"
                                 "    public function put(Object? o): Apple { return new Apple(); }\n"
                                 "    public function add(Int i): Pear { return new Pear(); }\n"
                                 "    public function add(Object? o): Apple { return new Apple(); }\n"
                                 "}\n"
                                 "Row<Int> row = new Row<Int>();\nPear pear = new Pear();\n"
                                 "function none(): Pear? { return null; }\n"
                                 "bool ready = true;\nInt n = new Int(1);\n";
        requireResult(head, "row.remove(new Int(1))", true);
        requireResult(head, "row.remove(1)", false);
        requireResult(head, "row.put(none())", true);
        requireResult(head, "row.put(pear)", false);
        requireResult(head, "row.put(ready ? pear : null)", true);
        requireResult(head, "row.put(ready ? none() : pear)", true);
        requireResult(head, "row.put(ready ? pear : pear)", false);
        requireResult(head, "row.add(row.size)", true);
        requireResult(head, "row.add(n + row.size)", false);  // no operator makes a null
    });

    harness.addTest("MYT-750 an overload whose bound the arguments break is not chosen", []() {
        const std::string bounded = "<T extends Apple> pick(T a, int b): Apple { return new Apple(); }\n";
        const std::string open = "<T> pick(T a, float b): Pear { return new Pear(); }\n";
        const std::string method = "    public function ";
        const std::string methodOfClass = "    public static function ";
        for (const bool boundedFirst : {true, false}) {
            const auto both = [&](const std::string& start) {
                return boundedFirst ? start + bounded + start + open : start + open + start + bounded;
            };
            const std::string head = both("function ") + "class Tray {\n    public constructor() {}\n" + both(method) +
                                     "}\nclass Shelf {\n" + both(methodOfClass) + "}\n" +
                                     "Golden golden = new Golden();\nPear pear = new Pear();\n";
            for (const std::string callee : {"pick", "new Tray().pick", "Shelf::pick"}) {
                requireResult(head, callee + "(golden, 2)", true);
                requireResult(head, callee + "(pear, 2)", false);
                requireResult(head, callee + "<Golden>(golden, 2)", true);
                requireResult(head, callee + "<Pear>(pear, 2)", false);
                requireResult(head + "function <T extends Golden> inside(T a): void {\n", callee + "(a, 2)", true,
                              "}\n");
                requireResult(head + "function <T> inside(T a): void {\n", callee + "(a, 2)", false, "}\n");
            }
        }
    });
}

} // namespace mtype::lsp::test
