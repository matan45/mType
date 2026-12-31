// MYT-699 — `await` belongs in async code and at the top level, takes a
// promise, and blockOn(promise) waits elsewhere: the compiler's texts, and an
// editor that goes on working while a file has such an error. Registered into
// DiagnosticsHandlerTestSuite.

#include "DiagnosticsHandlerTestSuite.hpp"

#include "TestFixtures.hpp"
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

} // namespace

void registerMyt699DiagnosticsTests(LspTestHarness& harness) {
    registerMisplacedAwaitTests(harness);
    registerAwaitedValueTests(harness);
    registerBlockOnTests(harness);
}

} // namespace mtype::lsp::test
