#include "RenameHandlerTestSuite.hpp"
#include "../src/handlers/ReferencesHandler.hpp"
#include "../src/handlers/RenameHandler.hpp"
#include "NavigationFixture.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

const char* const kDog =
    "class Dog {\n"                                 // 0 ('Dog' 6-9)
    "    public function bark(): void {}\n"         // 1 ('bark' 20-24)
    "}\n";                                          // 2

std::string edited(const std::string& uri, const Range& range) {
    return fileAndLine(uri, range.start.line) + ":" + std::to_string(range.start.character);
}

// "file:line:column" of each edit.
std::vector<std::string> renamed(NavigationFixture& f, const std::string& uri, const Position& at,
                                 const std::string& newName = "renamed") {
    RenameHandler handler(&f.docMgr, f.index);
    const auto result = handler.rename(uri, at, newName);
    require(result.ok, "the rename failed: " + result.error);
    std::vector<std::string> edits;
    for (const auto& [file, fileEdits] : result.edit.changes) {
        for (const auto& edit : fileEdits) edits.push_back(edited(file, edit.range));
    }
    return edits;
}

void requireRefused(NavigationFixture& f, const std::string& uri, const Position& at, const std::string& reason) {
    RenameHandler handler(&f.docMgr, f.index);
    const auto result = handler.rename(uri, at, "renamed");
    require(!result.ok && result.edit.changes.empty(), "the rename must be refused");
    require(result.error.find(reason) != std::string::npos, "expected '" + reason + "', got: " + result.error);
}

} // namespace

void registerMyt756RenameHandlerTests(LspTestHarness& harness) {
    harness.addTest("MYT-756 a rename edits closed files, before and after Find References", []() {
        NavigationFixture f;
        f.write("Dog.mt", kDog);
        f.write("main.mt",
            "import { Dog } from \"./Dog.mt\";\n"          // 0
            "Dog d = new Dog();\n"                         // 1
            "d.bark();\n");                                // 2
        const std::string dog = f.open("Dog.mt");
        const std::vector<std::string> expected = {"Dog.mt:0:6", "main.mt:0:9", "main.mt:1:0", "main.mt:1:12"};
        requireSameSet(renamed(f, dog, {0, 7}), expected, "Dog");
        ReferencesHandler references(&f.docMgr, f.index);
        std::vector<std::string> found;
        for (const auto& ref : references.handleReferences(dog, {0, 7}, true)) found.push_back(edited(ref.uri, ref.range));
        requireSameSet(found, expected, "the references of Dog");
        requireSameSet(renamed(f, dog, {0, 7}), expected, "Dog after Find References");
        requireSameSet(renamed(f, dog, {1, 21}), {"Dog.mt:1:20", "main.mt:2:2"}, "bark");
        require(f.docMgr.getAllOpenUris() == std::vector<std::string>{dog}, "a file stayed loaded");
    });

    harness.addTest("MYT-756 a rename from a usage finds the declaration in a closed file", []() {
        NavigationFixture f;
        f.write("Dog.mt", kDog);
        f.write("util.mt", "function helper(): int { return 1; }\n");
        f.write("main.mt",
            "import { Dog } from \"./Dog.mt\";\n"          // 0
            "import { helper } from \"./util.mt\";\n"      // 1
            "Dog d = new Dog();\n"                         // 2
            "d.bark();\n"                                  // 3
            "print(helper());\n");                         // 4
        const std::string main = f.open("main.mt");
        requireSameSet(renamed(f, main, {3, 3}), {"Dog.mt:1:20", "main.mt:3:2"}, "bark from its call");
        requireSameSet(renamed(f, main, {4, 7}), {"util.mt:0:9", "main.mt:1:9", "main.mt:4:6"}, "helper from its call");
        requireSameSet(renamed(f, main, {2, 13}), {"Dog.mt:0:6", "main.mt:0:9", "main.mt:2:0", "main.mt:2:12"},
                       "Dog from new Dog()");
    });

    harness.addTest("MYT-756 a rename leaves files alone that mean something else", []() {
        NavigationFixture f;
        f.write("Dog.mt", kDog);
        f.write("Cat.mt", "class Cat {\n    public function bark(): void {}\n}\nnew Cat().bark();\n");
        f.write("otherDog.mt", "class Dog {}\nDog other = new Dog();\n");
        f.write("local.mt", "function show(string Dog): void { print(Dog); }\n");
        const std::string dog = f.open("Dog.mt");
        requireSameSet(renamed(f, dog, {0, 7}), {"Dog.mt:0:6"}, "Dog");
        requireSameSet(renamed(f, dog, {1, 21}), {"Dog.mt:1:20"}, "bark");
    });

    // A program that imports both files brings the name to a file that does not import it.
    harness.addTest("MYT-756 a rename reaches a use without an import of its own", []() {
        NavigationFixture f;
        f.write("Dog.mt", std::string(kDog) + "function helper(): int { return 1; }\n");
        f.write("part.mt",
            "function part(): int {\n"                     // 0
            "    Dog d = new Dog();\n"                     // 1
            "    d.bark();\n"                              // 2
            "    return helper();\n"                       // 3
            "}\n");                                        // 4
        const std::string dog = f.open("Dog.mt");
        requireSameSet(renamed(f, dog, {0, 7}), {"Dog.mt:0:6", "part.mt:1:4", "part.mt:1:16"}, "Dog");
        requireSameSet(renamed(f, dog, {1, 21}), {"Dog.mt:1:20", "part.mt:2:6"}, "bark");
        requireSameSet(renamed(f, dog, {3, 10}), {"Dog.mt:3:9", "part.mt:3:11"}, "helper");
    });

    harness.addTest("MYT-756 a method is renamed with all it implements and overrides", []() {
        NavigationFixture f;
        f.write("Shape.mt", "interface Shape {\n    function area(): int;\n}\n");
        f.write("Square.mt",
            "import { Shape } from \"./Shape.mt\";\n"
            "class Square implements Shape {\n"
            "    @Override\n"
            "    public function area(): int { return 4; }\n"
            "}\n");
        f.write("Circle.mt",
            "import { Shape } from \"./Shape.mt\";\n"
            "class Circle implements Shape {\n"
            "    @Override\n"
            "    public function area(): int { return 3; }\n"
            "}\n");
        f.write("main.mt", "import { Circle } from \"./Circle.mt\";\nprint(new Circle().area());\n");
        const std::string square = f.open("Square.mt");
        requireSameSet(renamed(f, square, {3, 21}),
            {"Shape.mt:1:13", "Square.mt:3:20", "Circle.mt:3:20", "main.mt:1:19"}, "Square.area");
    });

    // Base.run implements Runner.run through Both, which never names it.
    harness.addTest("MYT-756 an inherited method that implements an interface is renamed with it", []() {
        NavigationFixture f;
        f.write("Runner.mt", "interface Runner {\n    function run(): void;\n}\n");
        f.write("Base.mt", "class Base {\n    public function run(): void {}\n}\n");
        f.write("Both.mt",
            "import { Runner } from \"./Runner.mt\";\n"
            "import { Base } from \"./Base.mt\";\n"
            "class Both extends Base implements Runner {}\n");
        requireSameSet(renamed(f, f.open("Runner.mt"), {1, 14}), {"Runner.mt:1:13", "Base.mt:1:20"}, "run");
    });

    harness.addTest("MYT-756 a rename is refused when it can't be complete", []() {
        NavigationFixture f;
        f.write("lib/Comparable.mt", "interface Comparable {\n    function compareTo(int other): int;\n}\n");
        f.write("Dog.mt", kDog);
        f.write("Cat.mt", "class Cat {\n    public function bark(): void {}\n}\n");
        f.write("both.mt",
            "import { Dog } from \"./Dog.mt\";\n"
            "import { Cat } from \"./Cat.mt\";\n"
            "new Dog().bark();\n"
            "new Cat().bark();\n");
        f.write("Rank.mt",
            "import { Comparable } from \"./lib/Comparable.mt\";\n"  // 0
            "class Rank implements Comparable {\n"                   // 1
            "    @Override\n"                                        // 2
            "    public function compareTo(int other): int { return 0; }\n"  // 3
            "}\n"                                                    // 4
            "function use(Missing m): void {\n"                      // 5
            "    m.fetch();\n"                                       // 6
            "    lost();\n"                                          // 7
            "}\n");                                                  // 8
        const std::string rank = f.open("Rank.mt");
        requireRefused(f, rank, {3, 22}, "'Comparable.compareTo' (defined in lib/)");
        requireRefused(f, rank, {5, 14}, "its declaration was not found");
        requireRefused(f, rank, {6, 7}, "its declaration was not found");
        requireRefused(f, rank, {7, 5}, "its declaration was not found");
        const std::string dog = f.uriOf("Dog.mt");
        f.docMgr.openDocument(dog, kDog, 1);
        requireRefused(f, dog, {1, 21}, "also declared in 'Cat'");
    });

    harness.addTest("MYT-756 a closed file with a syntax error stops a rename only if it uses the name", []() {
        NavigationFixture f;
        f.write("Dog.mt", kDog);
        f.write("unrelated.mt", "string Dog = \"open;\n");
        const std::string dog = f.open("Dog.mt");
        requireSameSet(renamed(f, dog, {0, 7}), {"Dog.mt:0:6"}, "Dog");
        f.write("user.mt", "import { Dog } from \"./Dog.mt\";\nDog d = new Dog();\nstring s = \"open;\nDog e = d;\n");
        f.index->reindexFile(f.uriOf("user.mt"));
        requireRefused(f, dog, {0, 7}, "user.mt has a syntax error");
    });

    harness.addTest("MYT-756 a script variable is renamed in the files that import it", []() {
        NavigationFixture f;
        f.write("config.mt", "int limit = 5;\nfunction isOver(int n): bool { return n > limit; }\n");
        f.write("main.mt",
            "import * from \"./config.mt\";\n"             // 0
            "print(limit);\n"                              // 1
            "limit = 7;\n");                               // 2
        f.write("other.mt", "int limit = 1;\nprint(limit);\n");
        f.write("shadow.mt", "import * from \"./config.mt\";\nfunction f(int limit): int { return limit; }\n");
        const std::vector<std::string> expected =
            {"config.mt:0:4", "config.mt:1:42", "main.mt:1:6", "main.mt:2:0"};
        const std::string config = f.open("config.mt");
        requireRefused(f, config, {0, 5}, "declared in multiple scopes");
        f.write("shadow.mt", "import * from \"./config.mt\";\n");
        requireSameSet(renamed(f, config, {0, 5}), expected, "from the declaration");
        f.docMgr.openDocument(f.uriOf("main.mt"), f.files.at("main.mt"), 1);
        requireSameSet(renamed(f, f.uriOf("main.mt"), {1, 7}), expected, "from a use in another file");
        requireSameSet(renamed(f, f.uriOf("main.mt"), {2, 1}), expected, "from a write in another file");
    });

    harness.addTest("MYT-756 a local variable is renamed without the members and functions of its name", []() {
        NavigationFixture f;
        f.write("lists.mt",
            "class Lines {\n    public function size(): int { return 1; }\n}\n"
            "function count(): int { return 1; }\n");
        f.write("main.mt",
            "import { Lines, count } from \"./lists.mt\";\n"  // 0
            "function f(Lines lines): int {\n"             // 1
            "    int size = lines.size();\n"               // 2 ('size' 8-12)
            "    int count = size + 1;\n"                  // 3 ('count' 8-13)
            "    return count;\n"                          // 4 ('count' 11-16)
            "}\n");                                        // 5
        const std::string main = f.open("main.mt");
        requireSameSet(renamed(f, main, {2, 9}), {"main.mt:2:8", "main.mt:3:16"}, "size");
        requireRefused(f, f.uriOf("missing.mt"), {0, 0}, "document not open");
    });

    harness.addTest("MYT-756 a bare call and every overload name the method", []() {
        const std::string source =
            "class Job {\n"                                          // 0
            "    public function step(): int { return 1; }\n"        // 1
            "    public function step(int n): int { return n; }\n"   // 2
            "    public function run(): int { return step(); }\n"    // 3 ('step' 40-44)
            "}\n";                                                   // 4
        NavigationFixture f;
        f.write("Job.mt", source);
        f.write("main.mt", "import { Job } from \"./Job.mt\";\nprint(new Job().step(2));\n");
        const std::string job = f.open("Job.mt");
        const std::vector<std::string> expected = {"Job.mt:1:20", "Job.mt:2:20", "Job.mt:3:40", "main.mt:1:16"};
        for (const Position at : {Position{1, 21}, Position{2, 21}, Position{3, 41}}) {
            requireSameSet(renamed(f, job, at), expected, "step from line " + std::to_string(at.line));
        }
    });

    harness.addTest("MYT-756 the edits count UTF-16 units, as the protocol does", []() {
        NavigationFixture f;
        f.write("Dog.mt", kDog);
        // é is one unit and two bytes, the dog two units and four bytes.
        f.write("main.mt", "import { Dog } from \"./Dog.mt\";\nstring s = \"\xC3\xA9 \xF0\x9F\x90\x95\"; Dog d = new Dog();\n");
        requireSameSet(renamed(f, f.open("Dog.mt"), {0, 7}),
            {"Dog.mt:0:6", "main.mt:0:9", "main.mt:1:19", "main.mt:1:31"}, "Dog");
    });
}

} // namespace mtype::lsp::test
