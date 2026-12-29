// MYT-756 — operands an operator does not take, conditions that are no bool,
// indexing what is no array and case labels that can never match
// (OperandAnalyzer), and calls the compiler refuses (CallAnalyzer), with the
// compiler's texts. Registered into DiagnosticsHandlerTestSuite.

#include "DiagnosticsHandlerTestSuite.hpp"

#include "RepoRoot.hpp"
#include "TestFixtures.hpp"
#include "../src/utils/UriUtils.hpp"
#include "../../mType/services/FileReader.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

namespace fs = std::filesystem;

const std::string BOXES = "import * from \"Int.mt\"; import * from \"Float.mt\"; "
                          "import * from \"Bool.mt\"; import * from \"String.mt\";\n";
const std::string CAST_HINT = " may or may not be a number: cast it, as in '(Int) x'";
const std::string JOIN_HINT = ", or join texts, as in '\"\" + x'";

fs::path testFiles() {
    const auto root = findRepoRoot();
    require(root.has_value(), "cannot find mType/tests/testFiles/lib above the working directory");
    return *root / "mType" / "tests" / "testFiles";
}

// A document that lies beside Int.mt, Float.mt, Bool.mt and String.mt.
std::string besideBoxes() {
    return UriUtils::filePathToUri((testFiles() / "lib" / "primitives" / "__operands__.mt").string());
}

void requireOperandErrors(const std::string& source, const std::string& expected) {
    requireErrors(source, expected, besideBoxes());
}

bool isOperandError(const std::string& message) {
    for (const char* start : {"Invalid operation: cannot apply", "Cannot apply '", "The operand of '", "An operand of '",
                              "Switch case value of type", "Match case value of type", "The condition of '",
                              "Cannot index a value", "Cannot access private constructor",
                              "Cannot access protected constructor", "'this(...)' never ends",
                              "Cannot infer type parameter(s)", "Type parameter '"}) {
        if (message.rfind(start, 0) == 0) return true;
    }
    return false;
}

// Files of `folder` that compile, and what the server says against them.
std::string operandErrorsBelow(const fs::path& folder, std::size_t& files) {
    std::string found;
    DocumentManager docMgr;
    for (const auto& entry : fs::recursive_directory_iterator(folder)) {
        if (entry.path().extension() != ".mt") continue;
        ++files;
        lexer::FileReader reader;
        const std::string uri = UriUtils::filePathToUri(entry.path().string());
        docMgr.openDocument(uri, reader.readFile(entry.path().string()), 1);
        for (const auto& d : docMgr.getDocument(uri)->diagnostics) {
            if (isOperandError(d.message)) {
                found += entry.path().filename().string() + ":" + std::to_string(d.primarySpan.start.getLine()) + " " +
                         d.message + "\n";
            }
        }
        docMgr.closeDocument(uri);
    }
    return found;
}

void registerOperandTests(LspTestHarness& harness) {

    harness.addTest("MYT-756 operands an operator does not take are reported", []() {
        requireOperandErrors(BOXES +
            "Object o = new Int(1);\n"
            "print(o + 1);\n"
            "print(o - 1);\n"
            "print(true < false);\n"
            "print(new Int(1) == new String(\"1\"));\n"
            "print(new Bool(true) + 1);\n"
            "print(5.5 & 1);\n"
            "int[] row = [1];\n"
            "print(row * 2);\n",
            "3:9: Invalid operation: cannot apply '+' to Object and int. Object" + CAST_HINT + JOIN_HINT + "\n"
            "4:9: Invalid operation: cannot apply '-' to Object and int. Object" + CAST_HINT + "\n"
            "5:12: Invalid operation: cannot apply '<' to bool and bool\n"
            "6:18: Invalid operation: cannot apply '==' to Int and String\n"
            "7:22: Invalid operation: cannot apply '+' to Bool and int\n"
            "8:11: Invalid operation: cannot apply '&' to float and int\n"
            "10:11: Invalid operation: cannot apply '*' to int[] and int\n");
    });

    harness.addTest("MYT-756 the operand of a unary or logical operator is reported at the operand", []() {
        requireOperandErrors(BOXES +
            "class Door { }\n"
            "Door door = new Door();\n"
            "print(+true);\n"
            "print(~5.5);\n"
            "print(-door);\n"
            "print(!door);\n"
            "print(true && door);\n"
            "print(1 || true);\n",
            "4:8: The operand of '+' must be a number, not bool\n"
            "5:8: The operand of '~' must be an int, not float\n"
            "6:8: The operand of '-' must be a number, not Door\n"
            "7:8: The operand of '!' must be a bool, not Door. Use '!= null' to ask whether it is null.\n"
            "8:15: An operand of '&&' must be a bool, not Door. Use '!= null' to ask whether it is null.\n"
            "9:9: Invalid operation: cannot apply '||' to int and bool\n");
    });

    harness.addTest("MYT-756 operands an operator takes are silent", []() {
        requireOperandErrors(BOXES +
            "class Door { }\n"
            "Object o = new Int(1);\n"
            "Door door = new Door();\n"
            "print(\"\" + o + (o + \"a\") + (door + 1) + (door + o) + ((Int) o + 1) + (o == new Int(1)));\n"
            "print(new Int(1) + 2 * new Float(1.5) % 2 - -new Int(3));\n"
            "print(+new Int(1) < 2 && !new Bool(false) || (new Int(6) & 3) == ~1);\n"
            "print(new Int(1) == new Float(1.0));\n"
            "print(door == null);\n",
            "");
    });

    harness.addTest("MYT-756 a type parameter counts as its bound", []() {
        requireOperandErrors(BOXES +
            "function <T> plain(T a): string { return \"\" + (a + 1); }\n"
            "function <T extends Int> bound(T a, T b): int { return a + b; }\n"
            "class Sum<T, U extends Float> {\n"
            "    private T one; private U two;\n"
            "    public constructor(T one, U two) { this.one = one; this.two = two; }\n"
            "    public function wrong(): bool { return this.one < this.one; }\n"
            "    public function right(): bool { return this.two < 1; }\n"
            "}\n",
            "2:50: Invalid operation: cannot apply '+' to T and int. T" + CAST_HINT + JOIN_HINT + "\n"
            "7:53: Invalid operation: cannot apply '<' to T and T. T" + CAST_HINT + "\n");
    });

    harness.addTest("MYT-756 what is made of a wrong operand is not reported again", []() {
        requireOperandErrors(BOXES +
            "Object o = new Int(1);\n"
            "print(-((o * 1) - 2) < 3);\n",
            "3:12: Invalid operation: cannot apply '*' to Object and int. Object" + CAST_HINT + "\n");
    });

    harness.addTest("MYT-756 a compound assignment is judged as its operator, once", []() {
        requireOperandErrors(BOXES +
            "class Cell { public bool b; public static bool s; }\n"
            "Cell c = new Cell();\n"
            "bool[] flags = [true];\n"
            "int i = 1;\n"
            "flags[i - 1] += true;\n"
            "c.b += true;\n"
            "Cell::s -= true;\n"
            "i += true;\n"
            "i += 1;\n",
            "6:14: Invalid operation: cannot apply '+' to bool and bool\n"
            "7:5: Invalid operation: cannot apply '+' to bool and bool\n"
            "8:9: Invalid operation: cannot apply '-' to bool and bool\n"
            "9:1: Invalid operation: cannot apply '+' to int and bool\n");
    });
}

void registerNullableOperandTests(LspTestHarness& harness) {

    const std::string mayBeNull = " to a nullable operand. Add a null check (if (x != null) { ... }) or change the "
                                  "operand's declared type to non-nullable.\n";

    harness.addTest("MYT-756 a nullable operand that nothing checks is reported", [mayBeNull]() {
        requireOperandErrors(BOXES +
            "class Cell { public Int? n; }\n"
            "function add(Int? n): int { return n + 1; }\n"
            "function less(Cell c): bool { return 2 < c.n; }\n"
            "function not(Bool? b): bool { return !b; }\n"
            "function more(Int? n): void { n += 1; }\n"
            "function join(String? s): string { return s + \"b\"; }\n",
            "3:36: Cannot apply '+'" + mayBeNull +
            "4:44: Cannot apply '<'" + mayBeNull +
            "5:39: Cannot apply '!'" + mayBeNull +
            "6:31: Cannot apply '+'" + mayBeNull +
            "7:43: Cannot apply '+'" + mayBeNull);
    });

    harness.addTest("MYT-756 a nullable operand that may have been checked is silent", []() {
        requireOperandErrors(BOXES +
            "class Cell { public Int? n; }\n"
            "function add(Int? n): int { if (n == null) { return 0; } return n + 1; }\n"
            "function less(Cell c): bool { return c.n != null && 2 < c.n; }\n"
            "function type(Object? o): int { return o isClassOf Int ? 1 : 0; }\n"
            "function store(Int? n): int { n = new Int(1); return n + 1; }\n"
            "function join(String? s): string { return \"a\" + s; }\n"
            "function same(Int? n): bool { return n == 1 || 1 != n; }\n",
            "");
    });
}

void registerConditionTests(LspTestHarness& harness) {

    harness.addTest("MYT-756 a condition that is no bool is reported", []() {
        const std::string isNull = ". Use '!= null' to ask whether it is null.\n";
        requireOperandErrors(BOXES +
            "class Door { }\n"
            "Door d = new Door();\n"
            "if (d) { print(1); }\n"
            "string s = d ? \"a\" : \"b\";\n"
            "while (s) { print(2); }\n"
            "do { print(3); } while (1);\n"
            "for (int i = 0; i; i++) { print(new Int(4) ? 1 : 2); }\n"
            "class Bag<T> { public T item; public constructor(T item) { this.item = item; }\n"
            "    public function m(): void { if (this.item) { print(5); } } }\n",
            "4:5: The condition of 'if' must be a bool, not Door" + isNull +
            "5:12: The condition of '?:' must be a bool, not Door" + isNull +
            "6:8: The condition of 'while' must be a bool, not string.\n"
            "7:25: The condition of 'do ... while' must be a bool, not int.\n"
            "8:17: The condition of 'for' must be a bool, not int.\n"
            "8:44: The condition of '?:' must be a bool, not Int" + isNull +
            "10:42: The condition of 'if' must be a bool, not T" + isNull);
    });

    harness.addTest("MYT-756 a condition that may be null is reported when nothing checks it", []() {
        requireOperandErrors(BOXES +
            "function open(Bool? b): void { if (b) { print(1); } }\n"
            "function wait(Bool? b): int { while (b) { return 1; } return 2; }\n"
            "function safe(Bool? b): int { if (b != null && b) { return 1; } return b == true ? 2 : 3; }\n"
            "function left(Bool? b): int { if (b == null) { return 0; } return b ? 1 : 2; }\n",
            "2:36: The condition of 'if' may be null. Add a null check, or compare it with 'true'.\n"
            "3:38: The condition of 'while' may be null. Add a null check, or compare it with 'true'.\n");
    });

    harness.addTest("MYT-756 a bool, a Bool and what is not certain are conditions", []() {
        requireOperandErrors(BOXES +
            "function pick(int n): bool { return n == 1; }\n"
            "for (bool on = true; on; on = false) { print(on ? 1 : 2); }\n"
            "if (pick(1)) { print(3); } else if (new Bool(false)) { print(4); }\n"
            "for (;;) { break; }\n"
            "do { print(5); } while (!true);\n",
            "");
    });
}

void registerElementTests(LspTestHarness& harness) {

    harness.addTest("MYT-748 indexing something that is no array is reported", []() {
        const std::string only = "': only arrays have elements";
        requireOperandErrors(BOXES +
            "class Door { public int[] f = [1]; public function m(): void { print(this[0]); print(this.f[0]); } }\n"
            "class Row<T> { public function get(int i): int { return i; } public function set(int i, T v): void { } }\n"
            "class Dict { public function get(string k): int { return 1; } public function put(string k, int v): void { } }\n"
            "string s = \"a\";\n"
            "Row<Int> row = new Row<Int>();\n"
            "Dict dict = new Dict();\n"
            "int[] cells = [1];\n"
            "print(s[0]);\n"
            "row[0] = new Int(1);\n"
            "row[0] += 1;\n"
            "print(dict[1] + 1);\n"
            "print(cells[0][1]);\n"
            "s[0]++;\n"
            "print(new Int(5)[0]);\n",
            "2:70: Cannot index a value of type 'Door" + only + "\n"
            "9:7: Cannot index a value of type 'string" + only + "\n"
            "10:1: Cannot index a value of type 'Row<Int>" + only + ". Use get(...) and set(...)\n"
            "11:1: Cannot index a value of type 'Row<Int>" + only + ". Use get(...) and set(...)\n"
            "12:7: Cannot index a value of type 'Dict" + only + ". Use get(...) and put(...)\n"
            "13:12: Cannot index a value of type 'int" + only + "\n"
            "14:1: Cannot index a value of type 'string" + only + "\n"
            "15:17: Cannot index a value of type 'Int" + only + "\n");
    });

    harness.addTest("MYT-748 indexing an array and what may be one is silent", []() {
        requireOperandErrors(BOXES +
            "class Door { }\n"
            "Door[][] doors = new Door[2][2];\n"
            "print(doors[0][1] == null);\n"
            "Object o = new int[2];\n"
            "print(o[0]);\n"
            "function <T> first(T t): Object { return t[0]; }\n"
            "function <T extends Int> bound(T t): Object { return t[0]; }\n"
            "print([1, 2][0]);\n",
            "");
    });
}

void registerConstructorCallTests(LspTestHarness& harness) {

    const std::string BASE = "class Base { public constructor(string s) { } private constructor(int n) { }\n"
                             "             protected constructor(bool a, bool b) { }\n"
                             "    public static function of(): Base { return new Base(1); } }\n";

    harness.addTest("MYT-751 a constructor that may not be called there is reported", [BASE]() {
        const std::string hidden = "Cannot access private constructor 'Base constructor' of class 'Base' from ";
        requireOperandErrors(BASE +
            "class Kid extends Base { public constructor() : super(5) { } }\n"
            "Base a = new Base(5);\n"
            "class Other { public function m(): Base { return new Base(2 + 3); } }\n"
            "Base b = new Base(true, false);\n",
            "4:49: " + hidden + "class 'Kid'\n"
            "5:21: " + hidden + "global scope\n"
            "6:65: " + hidden + "class 'Other'\n"
            "7:31: Cannot access protected constructor 'Base constructor' of class 'Base' from global scope\n");
    });

    harness.addTest("MYT-751 a constructor that may be called, or is not certain, is silent", [BASE]() {
        requireOperandErrors(BASE +
            "function <T> same(T t): T { return t; }\n"
            "class Kid extends Base {\n"
            "    public constructor() : super(\"s\") { }\n"
            "    public constructor(int n) : super(true, false) { }\n"
            "    public function m(): Base { return new Base(true, true); }\n"
            "}\n"
            "class Grandkid extends Kid { public function m(): Base { return new Base(true, false); } }\n"
            "class Bag<T> { protected constructor(T item) { } }\n"
            "class Sack extends Bag<int[]> { public constructor() : super([1]) { }\n"
            "    public function m(): Bag<int[]> { return new Bag<int[]>([2]); } }\n"
            "class Pen { private constructor(Kid k) { } public constructor(Base b) { } }\n"
            "Pen pen = new Pen(new Kid());\n"
            "Base a = new Base(\"s\");\n"
            "Base b = new Base(same(\"s\"));\n",
            "");
    });

    harness.addTest("MYT-751 a generated builder that may not call the constructor is reported at @Builder", []() {
        requireOperandErrors(
            "// built\n"
            "@Builder\n"
            "class Part { public int z; private constructor(int z) { this.z = z; } }\n",
            "2:2: Cannot access private constructor 'Part constructor' of class 'Part' from class 'PartBuilder'\n");
    });

    harness.addTest("MYT-751 this(...) that comes back to where it started is reported", []() {
        const std::string circle = "'this(...)' never ends: this constructor of '";
        requireOperandErrors(
            "class Kid { public constructor(int n) { this(true); }\n"
            "            public constructor(bool b) { this(5); }\n"
            "            public constructor(string s) { this(1); } }\n"
            "class Self { public constructor(int n) { this(n + 1); } }\n"
            "class Good<T> { public constructor(int n) { this(true); }\n"
            "                public constructor(bool b) { this(\"s\"); }\n"
            "                public constructor(string s) { } }\n",
            "2:42: " + circle + "Kid' calls itself\n"
            "4:42: " + circle + "Self' calls itself\n");
    });
}

void registerTypeArgumentTests(LspTestHarness& harness) {

    const std::string GENERIC =
        "interface Step<A, B> { function run(A a): B; }\n"
        "class Door { }\n"
        "class Bag<T> { public T item; public constructor(T item) { this.item = item; }\n"
        "    public function <R> make(): R? { return null; }\n"
        "    public function <R> map(Step<T, R> step): R { return step.run(this.item); }\n"
        "    public function <R> both(R a, R b): R { return a; } }\n"
        "function <T> none(int n): void { }\n"
        "function <T> made(): T? { return null; }\n"
        "function <T> pick(T a, T b): T { return a; }\n"
        "Bag<Int> bag = new Bag<Int>(new Int(1));\n";

    harness.addTest("MYT-752 a call for which nothing says the type arguments is reported", [GENERIC]() {
        const auto open = [](const std::string& name, const std::string& typeParameter, const std::string& kind) {
            return "Cannot infer type parameter(s) '" + typeParameter + "' for " + kind + " '" + name +
                   "'. Provide explicit type arguments like '" + name + "<Type>(...)'\n";
        };
        requireOperandErrors(BOXES + GENERIC +
            "none(1);\n"
            "made();\n"
            "bag.make();\n"
            "bag.map(n -> n + 1);\n"
            "pick(new Int(1), new Door());\n"
            "int i = bag.both(\"a\", 1);\n",
            "12:8: " + open("none", "T", "function") +
            "13:7: " + open("made", "T", "function") +
            "14:5: " + open("make", "R", "method") +
            "15:5: " + open("map", "R", "method") +
            "16:29: Type parameter 'T' cannot be both 'Int' and 'Door'\n"
            "17:13: Type parameter 'R' cannot be both 'string' and 'int'\n");
    });

    harness.addTest("MYT-752 a call whose use or arguments may say the type arguments is silent", [GENERIC]() {
        requireOperandErrors(BOXES + GENERIC +
            "function door(): Door { return new Door(); }\n"
            "Door? d = made();\n"
            "Int? i = bag.make();\n"
            "print(bag.map<Int>(n -> n + 1));\n"
            "pick(new Int(1), new Int(2));\n"
            "pick(door(), new Door());\n"
            "pick(5, new Int(1));\n"
            "none<Int>(1);\n"
            "class Own { public function made(): int { return 1; } public function m(): void { made(); } }\n",
            "");
    });

    harness.addTest("MYT-752 a new with <> is silent where its use or its arguments say the type arguments", [GENERIC]() {
        requireOperandErrors(BOXES + GENERIC +
            "class Two<T> { public constructor(T a, int n) { } public constructor(Object a, float n) { } }\n"
            "function take(Bag<Door> bag): void { }\n"
            "function make(): Bag<Door> { return new Bag<>(new Door()); }\n"
            "Bag<Door> b = new Bag<>(new Door());\n"
            "b = new Bag<>(new Door());\n"
            "take(new Bag<>(new Door()));\n"
            "Bag<Int> i = new Bag<>(5);\n"
            "Bag<Int?> n = new Bag<>(null);\n"
            "Bag<Door>[] row = [new Bag<>(new Door())];\n"
            "Two<Door> two = new Two<>(new Door(), 2);\n"
            "Object o = new Bag<>(null);\n"
            "pick(new Bag<>(new Door()), b);\n"
            "print(new Bag<>(5).item + 1);\n",
            "");
    });

    harness.addTest("MYT-752 a call and a new with <> are silent where their target takes all arguments", [GENERIC]() {
        requireOperandErrors(BOXES + GENERIC +
            "class Gate extends Door { }\n"
            "class Both<T> { public constructor(T a, T b) { } }\n"
            "function <T> bagOf(T item): Bag<T> { return new Bag<T>(item); }\n"
            "function <T> bothOf(T a, T b): Both<T> { return new Both<T>(a, b); }\n"
            "function take(Bag<Door> bag): void { }\n"
            "function take(Int number): void { }\n"
            "function make(): Bag<Door> { return new Bag<>(new Gate()); }\n"
            "function call(): Bag<Door> { return bagOf(new Gate()); }\n"
            "Bag<Door> b = new Bag<>(new Gate());\n"
            "b = bagOf(new Gate());\n"
            "take(new Bag<>(new Gate()));\n"
            "take(bagOf(new Gate()));\n"
            "Bag<Door>[] row = [new Bag<>(new Gate()), bagOf(new Gate())];\n"
            "Bag<Bag<Door>> nested = new Bag<>(new Bag<>(new Gate()));\n"
            "Both<Door> doors = new Both<>(new Gate(), new Door());\n"
            "Both<Object> objects = new Both<>(new Gate(), new Int(1));\n"
            "objects = bothOf(new Gate(), new Int(1));\n"
            "Object o = pick(new Gate(), new Int(1));\n",
            "");
    });

    harness.addTest("MYT-752 this of a generic class and an array literal say the type arguments", [GENERIC]() {
        requireOperandErrors(BOXES + GENERIC +
            "function <U> show(Node<U> node, U value): void { }\n"
            "function <U> count(Node<U> node): int { return 1; }\n"
            "function <U> first(U[] items): U { return items[0]; }\n"
            "function <U> add(U[] items, U item): void { }\n"
            "class Node<T> { public T item; public constructor(T item) { this.item = item; }\n"
            "    public function m(): void { count(this); show(this, this.item); } }\n"
            "first([1, 2]);\n"
            "add([1, 2], new Int(3));\n"
            "add(true ? [1] : [2], new Int(3));\n",
            "");
    });
}

// A type that a signature names by an import alias.
void registerAliasCallTests(LspTestHarness& harness) {

    harness.addTest("MYT-752 a parameter whose type is written with an import alias is silent", []() {
        requireOperandErrors(
            "import {Int as Num} from \"../../lib/primitives/Int.mt\";\n"
            "import {ArrayList as Vec} from \"../../lib/collections/ArrayList.mt\";\n"
            "function <T> count(Vec<T> items): int { return items.size(); }\n"
            "class Pack { public constructor(Vec<Num> items) { } private constructor(Object o) { } }\n"
            "Vec<Num> nums = new Vec<Num>();\n"
            "print(count(nums));\n"
            "Pack p = new Pack(nums);\n"
            "if (nums) { }\n",
            "8:5: The condition of 'if' must be a bool, not ArrayList<Int>. Use '!= null' to ask whether it is null.\n");
    });
}

void registerCaseLabelTests(LspTestHarness& harness) {

    harness.addTest("MYT-756 a case label that can never match is reported", []() {
        requireOperandErrors(BOXES +
            "int n = 1;\n"
            "switch (n) { case 1: break; case \"a\": break; default: break; }\n"
            "match (n) { case 2 -> { print(\"two\"); } case true -> { print(\"yes\"); } }\n",
            "3:34: Switch case value of type string cannot match a switch on int\n"
            "4:46: Match case value of type bool cannot match a match on int\n");
    });
}

void registerUncertainOperandTests(LspTestHarness& harness) {

    // Two aliases of a class are one class, reported by its name.
    harness.addTest("MYT-756 an import alias is the class it stands for", []() {
        requireOperandErrors(
            "import { Int as Number, Int as Count } from \"Int.mt\"; import { String as Text } from \"String.mt\";\n"
            "Number a = new Number(1); Count b = new Count(2);\n"
            "print(a == b); print(a + b); print(new Text(\"t\") + a);\n"
            "print(a < new Text(\"t\"));\n",
            "4:9: Invalid operation: cannot apply '<' to Int and String\n");
    });

    harness.addTest("MYT-756 operands whose type is not certain are silent", []() {
        requireOperandErrors(BOXES +
            "function pick(int n): Object { return new Int(n); }\n"
            "function pick(string s): int { return 1; }\n"
            "class Bag { public function get(int i): Object { return new Int(i); }\n"
            "            public function get(string s): int { return 1; } }\n"
            "print(pick(\"a\") + 1);\n"
            "print(new Bag().get(\"a\") + 1);\n"
            "print((1 < 2 ? 1 : 2) + 1);\n",
            "");
    });

    // The variable is its own initializer: this ran out of stack.
    harness.addTest("MYT-756 a variable that is never declared does not end the server", []() {
        errorsOf("function f(): void { x = 1 + x; y = z + 1; z = y + 1; x = x * 2; }\n",
                 besideBoxes());
    });

    harness.addTest("MYT-756 a chain of untyped variables is judged in linear time", []() {
        std::string source = "function f(): int {\n    v0 = 1;\n";
        for (int i = 1; i <= 60; ++i) {
            source += "    v" + std::to_string(i) + " = v" + std::to_string(i - 1) + " * v" + std::to_string(i - 1) + ";\n";
        }
        requireOperandErrors(source + "    v60 = v60 + 1;\n    return 1 & 1.5;\n}\n",
                      "64:14: Invalid operation: cannot apply '&' to int and float\n");
    });
}

} // namespace

void registerMyt756DiagnosticsTests(LspTestHarness& harness) {
    registerOperandTests(harness);
    registerNullableOperandTests(harness);
    registerConditionTests(harness);
    registerElementTests(harness);
    registerCaseLabelTests(harness);
    registerUncertainOperandTests(harness);
    registerConstructorCallTests(harness);
    registerTypeArgumentTests(harness);
    registerAliasCallTests(harness);

    harness.addTest("MYT-756 no operand of a program that compiles is reported", []() {
        std::size_t files = 0;
        std::string found;
        for (const char* folder : {"typeChecking/pass", "nullSafety/pass", "numerics/pass", "import/pass/alias",
                                   "class/pass", "controlFlow/pass", "generics/pass"}) {
            found += operandErrorsBelow(testFiles() / folder, files);
        }
        require(files > 200, "expected at least 200 files, found " + std::to_string(files));
        require(found.empty(), found);
    });
}

} // namespace mtype::lsp::test
