// MYT-699 — `await` belongs in async code and at the top level, takes a
// promise, and blockOn(promise) waits elsewhere: the compiler's texts, and an
// editor that goes on working while a file has such an error. Registered into
// DiagnosticsHandlerTestSuite.

#include "DiagnosticsHandlerTestSuite.hpp"

#include "TempDir.hpp"
#include "TestFixtures.hpp"
#include "../src/utils/UriUtils.hpp"
#include "../../mType/environment/registry/ClassRegistry.hpp"

#include <string>

namespace mtype::lsp::test {

namespace {

const std::string RULE = "'await' can only be used inside async functions or at the top level: ";
const std::string OPERAND = "The operand of 'await' must be a Promise, not ";

const std::string ONE = "class Dog { }\n"
                        "function async one(): Promise<Dog> { return new Dog(); }\n";

// Every place where `await` may not stand, and one where it may.
const std::string CAT = ONE +
    "interface Source { function get(): Dog; }\n"
    "class Cat extends Dog {\n"
    "    public Dog d = await one();\n"
    "    public constructor() { print(await one()); }\n"
    "    public function a(): Dog { return await one(); }\n"
    "    public static function b(): Dog { return await one(); }\n"
    "    public function async c(): Promise<Dog> { return await one(); }\n"
    "}\n"
    "function plain(): Dog { return await one(); }\n"
    "Source source = () -> await one();\n"
    "Dog dog = await one();\n";

void registerMisplacedAwaitTests(LspTestHarness& harness) {

    harness.addTest("MYT-699 every await in code that is not async is reported", []() {
        requireErrors(CAT,
            "5:20: " + RULE + "a field initializer cannot be async. Wait with blockOn(promise)\n"
            "6:34: " + RULE + "a constructor cannot be async. Await before you create the object, "
                              "or wait with blockOn(promise)\n"
            "7:39: " + RULE + "this method is not async. Write 'function async', or wait with blockOn(promise)\n"
            "8:46: " + RULE + "this method is not async. Write 'function async', or wait with blockOn(promise)\n"
            "11:32: " + RULE + "this function is not async. Write 'function async', or wait with blockOn(promise)\n"
            "12:23: " + RULE + "this lambda is not async. Write 'async' in front of it, "
                               "or wait with blockOn(promise)\n");
    });

    harness.addTest("MYT-699 a file with a misplaced await is still understood", []() {
        const std::string uri = "file:///await.mt";
        auto docMgr = makeDocManager(uri, ONE);
        docMgr->updateDocument(uri, CAT, 2);
        const Document& doc = *docMgr->getDocument(uri);
        require(doc.lastParseSucceeded, "the parse goes on after the await");
        require(doc.environment->getClassRegistry()->findClass("Cat") != nullptr, "the class with it is known");
    });
}

void registerAwaitedValueTests(LspTestHarness& harness) {

    harness.addTest("MYT-699 the await of a value that is no promise is reported", []() {
        requireErrors(ONE +
            "int n = 5;\n"
            "await n;\n"
            "print(await \"text\");\n"
            "await new Dog();\n"
            "function async both(Promise<Dog>[] all): Promise<void> { await all; }\n",
            "4:7: " + OPERAND + "int\n"
            "5:13: " + OPERAND + "string\n"
            "6:16: " + OPERAND + "Dog\n"
            "7:64: " + OPERAND + "Promise<Dog>[]\n");
    });

    harness.addTest("MYT-699 the await of what may be a promise is not reported", []() {
        requireErrors(ONE +
            "class Task<T> {\n"
            "    private T work;\n"
            "    public constructor(T work) { this.work = work; }\n"
            "    public function async result(): Promise<Object> { return await this.work; }\n"
            "}\n"
            "Object o = one();\n"
            "print(await o);\n"
            "Dog d = await one();\n"
            "await delay(1);\n"
            "print(await new Task<Promise<Dog>>(one()).result());\n"
            "print(await unknown());\n", "");
    });

}

void registerBlockOnTests(LspTestHarness& harness) {

    harness.addTest("MYT-699 blockOn of a value that is no promise is reported", []() {
        const std::string wrong = "Function 'blockOn' parameter 1 expects Promise<T> but got ";
        requireErrors(ONE +
            "blockOn(5);\n"
            "Dog d = blockOn(new Dog());\n"
            "Dog e = blockOn(one());\n"
            "blockOn(delay(1));\n",
            "3:11: " + wrong + "int\n"
            "4:27: " + wrong + "Dog\n");
    });

    harness.addTest("MYT-699 a function of the document called blockOn is its own", []() {
        requireErrors("function blockOn(int n): int { return n; }\nprint(blockOn(5));\n", "");
    });

    harness.addTest("MYT-699 a generic call whose parameter takes null is not reported", []() {
        requireErrors("class Box<T> { }\n"
            "function <T> open(Box<T>? box, T other): T { return other; }\n"
            "print(open(null, \"text\"));\n", "");
    });
}

void registerValueClassChangeTests(LspTestHarness& harness) {

    static const std::string REST = " in an async method of value class 'Counter': the caller gets the value object back "
                                    "at the first wait, so the change would be lost. "
                                    "Change it before the first 'await', or return the new value.\n";

    harness.addTest("MYT-699 value objects changed after an await are reported", []() {
        const std::string source =
            "value class Step { public int size; public function grow(): void { this.size = this.size + 1; } }\n"
            "value class Counter {\n"
            "    public int n;\n"
            "    public Step step = new Step();\n"
            "    public function grow(int by): void { n += by; }\n"
            "    public function async late(): Promise<void> {\n"
            "        while (this.n < 3) { n++; await delay(1); }\n"
            "        this.n = 5;\n"
            "        grow(1);\n"
            "        this.step.grow();\n"
            "    }\n"
            "}\n";
        requireErrors(source,
            "7:31: Cannot change field 'n' in a loop that has an 'await'" + REST +
            "8:16: Cannot change field 'n' after an 'await'" + REST +
            "9:16: Cannot call 'grow', which changes the value object, after an 'await'" + REST +
            "10:19: Cannot call 'grow', which changes the value object, after an 'await'" + REST);
    });

    harness.addTest("MYT-699 changes that reach the caller are not reported", []() {
        requireErrors(
            "class Log { public int lines = 0; public function add(): void { this.lines = this.lines + 1; } }\n"
            "value class Counter {\n"
            "    public int n;\n"
            "    public int[] seen = new int[1];\n"
            "    public Log log = new Log();\n"
            "    public function note(): void { this.log.add(); }\n"
            "    public function async early(): Promise<void> {\n"
            "        this.n = 5;\n"
            "        await delay(1);\n"
            "        int n = 3;\n"
            "        n = n + 1;\n"
            "        this.seen[0] = n;\n"
            "        this.log.lines = 7;\n"
            "        this.note();\n"
            "    }\n"
            "}\n"
            "class Tally {\n"
            "    public int n = 0;\n"
            "    public function async late(): Promise<void> { await delay(1); this.n = 5; }\n"
            "}\n", "");
    });
}

// An @EntryPoint class `Main` with these members, on line 3.
std::string entryPointClass(const std::string& members, const std::string& kind = "class") {
    return ONE + "@EntryPoint " + kind + " Main { " + members + " }\n";
}

const std::string NO_MAIN =
    "3:2: Class 'Main' is marked with @EntryPoint but does not have the required main method.\n\n"
    "@EntryPoint classes must have a static main method with signature:\n"
    " public static function main(string[] args): void\n"
    "or, to use 'await' in it:\n"
    " public static function async main(string[] args): Promise<void>\n\n"
    "Please add this method to your class.\n";

void registerEntryPointTests(LspTestHarness& harness) {

    harness.addTest("MYT-699 an @EntryPoint class without a main that can run is reported", []() {
        for (const std::string main : {
                 "",
                 "public function main(string[] args): void { }",
                 "static function main(string[] args): void { }",
                 "public static function main(): void { }",
                 "public static function main(int n): void { }",
                 "public static function main(Object o): void { }",
                 "public static function main(string[][] args): void { }",
                 "public static function main(string[] args, int n): void { }",
                 "public static function main(string[] args): int { return 0; }",
                 "public static function main(string[] args): Promise<void> { return delay(1); }",
                 "public static function async main(string[] args): Promise<Dog> { return await one(); }"}) {
            requireErrors(entryPointClass(main), NO_MAIN);
        }
    });

    harness.addTest("MYT-699 an abstract @EntryPoint class is reported", []() {
        requireErrors(entryPointClass("public static function main(string[] args): void { }", "abstract class"),
            "3:2: Class 'Main' is marked with @EntryPoint but is abstract.\n\n"
            "@EntryPoint classes must be concrete classes.\n"
            "Please remove the 'abstract' modifier or the @EntryPoint annotation.\n");
    });

    harness.addTest("MYT-699 a main that can run is not reported", []() {
        requireErrors(entryPointClass("public static function main(string[] args): void { }"), "");
        requireErrors(entryPointClass("public static function async main(string[] args): Promise<void> "
                                      "{ await delay(1); }"), "");
        requireErrors(entryPointClass("public static function main(string[]? args): void { } "
                                      "public static function main(int n): void { }"), "");
        requireErrors("class Main { }\n", "");
    });

    harness.addTest("MYT-699 the @EntryPoint class of an imported file is reported in that file", []() {
        TempDir dir;
        const std::string wrong = "class Helper { }\nclass Other { }\n@EntryPoint class Main { }\n";
        dir.createFile("wrong.mt", wrong);
        const std::string uri = UriUtils::filePathToUri(dir.path() + "/main.mt");
        requireErrors("import { Helper } from \"./wrong.mt\";\nprint(new Helper());\n", "", uri);
        requireErrors(wrong, NO_MAIN, UriUtils::filePathToUri(dir.path() + "/wrong.mt"));
        // One of the same name does not take the place of the document's own.
        requireErrors("import { Helper } from \"./wrong.mt\";\n@EntryPoint\n"
                      "class Main { public static function main(string[] args): void { } }\n",
                      "3:7: duplicate class declaration: 'Main'\n", uri);
    });
}

} // namespace

void registerMyt699DiagnosticsTests(LspTestHarness& harness) {
    registerMisplacedAwaitTests(harness);
    registerAwaitedValueTests(harness);
    registerBlockOnTests(harness);
    registerValueClassChangeTests(harness);
    registerEntryPointTests(harness);
}

} // namespace mtype::lsp::test
