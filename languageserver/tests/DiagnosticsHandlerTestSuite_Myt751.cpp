// MYT-751, MYT-753 and MYT-748: the checks of the compiler that the editor
// makes too, with its texts, and syntax that must not be reported any more.
// Registered into DiagnosticsHandlerTestSuite.

#include "DiagnosticsHandlerTestSuite.hpp"

#include "TempDir.hpp"
#include "TestFixtures.hpp"
#include "../src/utils/UriUtils.hpp"

#include <string>

namespace mtype::lsp::test {

namespace {

void registerConstructorTests(LspTestHarness& harness) {
    harness.addTest("MYT-751 this(...) that is not the first statement", []() {
        requireErrors(
            "class Kid {\n"
            "    public constructor(int n) { print(n); }\n"
            "    public constructor(string s) { print(s); this(1); }\n"
            "    public constructor(bool b) { if (b) { this(2); } }\n"
            "}\n",
            "3:46: 'this(...)' must be the first statement of the constructor\n");
        requireErrors(
            "class Kid {\n"
            "    public constructor(int n) { print(n); }\n"
            "    public function m(): void { this(5); }\n"
            "}\n",
            "3:33: 'this(...)' calls another constructor of the class: "
            "it can only be the first statement of a constructor\n");
    });

    harness.addTest("MYT-751 a parent whose constructors are private", []() {
        requireErrors(
            "class Closed { private constructor() { } private constructor(int n) { print(n); } }\n"
            "class Kid extends Closed { }\n"
            "class Son extends Closed { public constructor() : super(1) { } }\n"
            "class Half { private constructor() { } public constructor(int n) { print(n); } }\n"
            "class Bare extends Half { }\n"
            "class Full extends Half { public constructor() : super(1) { } }\n",
            "2:7: Class 'Kid' cannot extend 'Closed': every constructor of 'Closed' is private\n"
            "3:7: Class 'Son' cannot extend 'Closed': every constructor of 'Closed' is private\n"
            "5:7: Class 'Bare' needs a constructor with ': super(...)': "
            "the constructor of 'Half' without parameters is private\n");
    });
}

void registerSyntaxTests(LspTestHarness& harness) {
    harness.addTest("MYT-753 type arguments of a super call, type patterns and async lambdas", []() {
        requireErrors(
            "class Box<T> { public function <R> id(R r): R { return r; } }\n"
            "class Kid extends Box<Box<bool[]>> {\n"
            "    @Override public function <R> id(R r): R { return super.id<R>(r); }\n"
            "}\n"
            "interface Job { function run(int n): Promise<Box<Kid>>; }\n"
            "function kind(Object? o): string {\n"
            "    match (o) {\n"
            "        case Box<Kid> b -> return \"box\";\n"
            "        case int[][] rows -> return \"rows\" + rows.length;\n"
            "        case null -> return \"null\";\n"
            "        default -> return \"no\";\n"
            "    }\n"
            "}\n"
            "Job a = (Job) async n -> new Box<Kid>();\n"
            "Job b = (Job) async (n -> new Box<Kid>());\n",
            "");
        requireErrors("function f(Object o): void { match (o) { case Kid? k -> print(1); } }\nclass Kid { }\n",
                      "1:50: A type pattern cannot be nullable: only 'case null' matches null. Write 'case Kid'\n");
    });
}

void registerUnknownTypeTests(LspTestHarness& harness) {
    harness.addTest("MYT-748 the unknown type of a test is reported", []() {
        requireErrors(
            "class Box<T> { }\n"
            "function <T> f(Object o): bool {\n"
            "    if (o isClassOf T || o isClassOf Box<T[]>) return true;\n"
            "    match (o) { case T t -> return true; case Gone[] g -> return true; default -> return false; }\n"
            "}\n"
            "print(f<Box<int[]>>(new Box<string[]>()) || new Box<int[]>() isClassOf Missing);\n",
            "4:47: use of undeclared type 'Gone'\n"
            "6:72: use of undeclared type 'Missing'\n");
    });

    harness.addTest("MYT-748 the imported type of a test is known", []() {
        TempDir dir;
        dir.createFile("dog.mt", "public class Dog { }\n");
        const std::string uri = UriUtils::filePathToUri(dir.path() + "/main.mt");
        const std::string errors = errorsOf(
            "import * from \"./dog.mt\";\n"
            "Object o = new Dog();\n"
            "print(o isClassOf Dog);\n"
            "match (o) { case Dog d -> print(1); default -> print(0); }\n", uri);
        require(errors.empty(), errors);
    });
}

} // namespace

void registerMyt751DiagnosticsTests(LspTestHarness& harness) {
    registerConstructorTests(harness);
    registerSyntaxTests(harness);
    registerUnknownTypeTests(harness);
}

} // namespace mtype::lsp::test
