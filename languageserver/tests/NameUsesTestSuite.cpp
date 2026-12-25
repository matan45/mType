#include "NameUsesTestSuite.hpp"
#include "../src/handlers/ReferencesHandler.hpp"
#include "../src/handlers/RenameHandler.hpp"
#include "NavigationFixture.hpp"

#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

using Files = std::map<std::string, std::string>;

struct Place {
    std::string file;
    Position at;
};

// In the sources below a comment behind each use of a name says what it
// means: `n/*param*/`. The places by that comment.
std::map<std::string, std::vector<Place>> markedPlaces(const Files& files, const std::string& name) {
    std::map<std::string, std::vector<Place>> places;
    const std::string mark = name + "/*";
    for (const auto& [file, text] : files) {
        for (std::size_t at = text.find(mark); at != std::string::npos; at = text.find(mark, at + 1)) {
            const std::size_t meaning = at + mark.size();
            const auto line = static_cast<int>(std::count(text.begin(), text.begin() + static_cast<std::ptrdiff_t>(at), '\n'));
            const std::size_t lineStart = text.rfind('\n', at) + 1;  // npos + 1 is 0
            places[text.substr(meaning, text.find("*/", meaning) - meaning)].push_back(
                {file, {line, static_cast<int>(at - lineStart)}});
        }
    }
    return places;
}

std::string spelled(const std::string& uri, const Position& at) {
    return fileAndLine(uri, at.line) + ":" + std::to_string(at.character);
}

std::vector<std::string> found(NavigationFixture& f, const std::string& uri, const Position& at, bool isRename) {
    std::vector<std::string> places;
    if (!isRename) {
        for (const auto& ref : ReferencesHandler(&f.docMgr, f.index).handleReferences(uri, at, true)) {
            places.push_back(spelled(ref.uri, ref.range.start));
        }
        return places;
    }
    const auto result = RenameHandler(&f.docMgr, f.index).rename(uri, at, "renamed");
    require(result.ok, "the rename from " + spelled(uri, at) + " failed: " + result.error);
    for (const auto& [file, edits] : result.edit.changes) {
        for (const auto& edit : edits) places.push_back(spelled(file, edit.range.start));
    }
    return places;
}

// From each marked place exactly those with the same mark are found.
void requireByMeaning(const Files& files, const std::string& name, bool isRename) {
    for (const auto& [meaning, places] : markedPlaces(files, name)) {
        std::vector<std::string> expected;
        for (const auto& place : places) expected.push_back(spelled(place.file, place.at));
        for (const auto& place : places) {
            NavigationFixture f;
            for (const auto& [file, text] : files) f.write(file, text);
            const std::string uri = f.open(place.file);
            const std::string what = std::string(isRename ? "rename" : "references") + " of '" + meaning + "' from ";
            requireSameSet(found(f, uri, place.at, isRename), expected, what + spelled(uri, place.at));
        }
    }
}

void requireFoundAndRenamed(const Files& files, const std::string& name) {
    requireByMeaning(files, name, false);
    requireByMeaning(files, name, true);
}

} // namespace

void NameUsesTestSuite::registerTests(LspTestHarness& harness) {

    harness.addTest("MYT-756 a variable is found by its scope", []() {
        requireFoundAndRenamed({{"main.mt",
            "function f(): int {\n    int x/*f*/ = 1;\n    return x/*f*/;\n}\n"
            "function g(): int {\n    int x/*g*/ = 2;\n    x/*g*/ += 1;\n    x/*g*/++;\n    return x/*g*/;\n}\n"
            "print(\"x\"); // x\n"}}, "x");
    });

    harness.addTest("MYT-756 every construct that declares a variable", []() {
        requireFoundAndRenamed({{"main.mt",
            "interface Fn { function apply(int n/*signature*/): int; }\n"
            "class Dog { public constructor() {} }\n"
            "int n/*script*/ = 0;\n"
            "function f(int[] n/*param*/, Object dog, Dog[] dogs): int {\n"
            "    Fn g = n/*lambda*/ -> n/*lambda*/ + 1;\n"
            "    Fn h = (n/*lambda2*/) -> { return n/*lambda2*/; };\n"
            "    for (int n/*for*/ = 0; n/*for*/ < 3; n/*for*/++) { print(n/*for*/); }\n"
            "    for (int n/*each*/ : n/*param*/) { print($\"{n/*each*/} of n\"); }\n"
            "    for (Dog n/*object*/ : dogs) { print(n/*object*/); }\n"
            "    try { n/*param*/ = [2]; } catch (Exception n/*catch*/) { print(n/*catch*/.getMessage()); }\n"
            "    match (dog) { case Dog n/*match*/ -> print(n/*match*/); default -> print(n/*param*/[0]); }\n"
            "    if (n/*param*/[0] > 1) { int n/*block*/ = n/*param*/[1]; n/*block*/ = n/*block*/ + 1; }\n"
            "    n/*param*/[0] = 4;\n"
            "    n/*param*/[1] += 4;\n"
            "    return g.apply(n/*param*/[0]);\n"
            "}\n"
            "print(n/*script*/);\n"}}, "n");
    });

    harness.addTest("MYT-756 parameters behind generic types, and of methods and constructors", []() {
        requireFoundAndRenamed({{"main.mt",
            "class Pair<K, V> {\n"
            "    public K key;\n"
            "    public constructor(K v/*constructor*/) { this.key = v/*constructor*/; }\n"
            "    public static function <T> of(Pair<K, Pair<K, V>> a, T v/*static*/, V b): T { return v/*static*/; }\n"
            "    @Deprecated\n"
            "    public function set(V v/*method*/): V { return v/*method*/; }\n"
            "}\n"}}, "v");
    });

    harness.addTest("MYT-756 a first assignment without a type declares a local variable", []() {
        requireFoundAndRenamed({{"main.mt",
            "class Counter {\n    int total = 0;\n"
            "    public function run(): int { t/*run*/ = 1; t/*run*/ = t/*run*/ + 1; return t/*run*/; }\n}\n"
            "function g(): int { t/*g*/ = 2; if (t/*g*/ > 1) { t/*g*/ = 3; } return t/*g*/; }\n"}}, "t");
        // Which of these are the same variable is not known: all of them are renamed.
        requireByMeaning({{"main.mt",
            "function g(): int { while ((t/*all*/ = 5) < 4) {} t/*all*/ = 3; return t/*all*/; }\n"}}, "t", true);
    });

    harness.addTest("MYT-756 a call of a lambda variable is a use of the variable", []() {
        requireFoundAndRenamed({{"main.mt",
            "interface Fn { function apply(int n): int; }\n"
            "function twice(int n): int { return n * 2; }\n"
            "function f(Fn twice/*param*/): int { return twice/*param*/(1) + twice/*param*/.apply(2); }\n"}}, "twice");
    });

    harness.addTest("MYT-756 a script variable is found in the files that import it", []() {
        requireFoundAndRenamed({
            {"config.mt", "int limit/*config*/ = 5;\n"
                          "function isOver(int n): bool { return n > limit/*config*/; }\n"},
            {"main.mt", "import { limit/*config*/, isOver } from \"./config.mt\";\n"
                        "print(limit/*config*/);\nlimit/*config*/ = 7;\n"
                        "function set(): void { limit/*config*/ = 8; }\n"
                        "function own(int limit/*param*/): int { return limit/*param*/; }\n"},
            {"other.mt", "int limit/*other*/ = 1;\nprint(limit/*other*/);\n"},
        }, "limit");
    });

    harness.addTest("MYT-756 a field is found by the class that declares it", []() {
        requireByMeaning({
            {"Box.mt", "class Box {\n    public int size/*box*/ = 1;\n    public Box? next = null;\n"
                       "    public constructor(int size/*param*/) { this.size/*box*/ = size/*param*/; }\n"
                       "    public function grow(): void { size/*box*/ += 1; this.size/*box*/++; this.size/*box*/ *= 2; }\n"
                       "    public function size(): int { return size/*box*/; }\n}\n"
                       "class Big extends Box {\n    public constructor() : super(1) {}\n"
                       "    public function area(): int { super.size/*box*/ = 2; return size/*box*/ * super.size/*box*/; }\n}\n"},
            {"Crate.mt", "class Crate { public int size/*crate*/ = 2; public int twice = size/*crate*/ * 2; }\n"},
            {"main.mt", "import { Box, Big } from \"./Box.mt\";\nimport { Crate } from \"./Crate.mt\";\n"
                        "Big box = new Big();\nCrate crate = new Crate();\n"
                        "print(box.size/*box*/ + crate.size/*crate*/);\nbox.size/*box*/ = 3;\ncrate.size/*crate*/ += 1;\n"
                        "print(box.size());\nint size/*script*/ = new Box(2).size/*box*/;\n"},
        }, "size", false);
        requireByMeaning({
            {"Id.mt", "class Id {\n    public static int next/*id*/ = 1;\n"
                      "    public static function take(): int { next/*id*/ = next/*id*/ + 1; return Id::next/*id*/; }\n}\n"},
            {"main.mt", "import { Id } from \"./Id.mt\";\nId::next/*id*/ = 5;\nId::next/*id*/ += 1;\nprint(Id::next/*id*/);\n"},
        }, "next", false);
    });

    harness.addTest("MYT-756 a field or method is renamed without the variables of its name", []() {
        const Files files = {
            {"Box.mt", "class Box {\n    public int size/*box*/ = 1;\n"
                       "    public constructor(int size/*param*/) { this.size/*box*/ = size/*param*/; }\n}\n"},
            {"main.mt", "import { Box } from \"./Box.mt\";\nint size/*script*/ = new Box(2).size/*box*/;\nprint(size/*script*/);\n"},
        };
        requireFoundAndRenamed(files, "size");
        requireByMeaning({{"main.mt",
            "function count/*function*/(): int { return 1; }\n"
            "function f(): int { int count/*local*/ = 2; return count/*local*/; }\nprint(count/*function*/());\n"}},
            "count", true);
    });

    harness.addTest("MYT-756 a constructor parameter that fills its field by name is renamed with it", []() {
        const std::string source =
            "class Box {\n"                                                             // 0
            "    public int k/*field*/;\n"                                             // 1 ('k' 15)
            "    public int z/*own*/;\n"                                               // 2
            "    public constructor(int k/*field*/) { print(k/*field*/); }\n"          // 3 ('k' 27)
            "    public constructor(int z/*param*/, bool b) { this.z/*own*/ = z/*param*/; }\n"
            "}\nprint(new Box(5).k/*field*/);\n";
        requireByMeaning({{"main.mt", source}}, "z", true);
        NavigationFixture f;
        f.write("main.mt", source);
        const std::string uri = f.open("main.mt");
        requireSameSet(found(f, uri, {1, 15}, true),
                       {"main.mt:1:15", "main.mt:3:27", "main.mt:3:47", "main.mt:6:17"}, "the field k");
        const auto refused = RenameHandler(&f.docMgr, f.index).rename(uri, {3, 27}, "renamed");
        require(!refused.ok && refused.error.find("rename the field") != std::string::npos, "got: " + refused.error);
    });

    harness.addTest("MYT-756 what @Getter and @Setter generate is no use of the field's name", []() {
        requireByMeaning({{"main.mt",
            "@Getter @Setter\nclass Dog {\n    private int age/*field*/ = 1;\n"
            "    public function older(int age/*param*/): bool { return this.age/*field*/ > age/*param*/; }\n}\n"}}, "age", false);
    });

    harness.addTest("MYT-756 without the declaration, and in a file that does not parse", []() {
        NavigationFixture f;
        f.write("main.mt", "function f(int x): int {\n    int y = x;\n    return x + y;\n}\n");
        const std::string uri = f.open("main.mt");
        ReferencesHandler handler(&f.docMgr, f.index);
        require(handler.handleReferences(uri, {1, 8}, false).size() == 1, "y is used once");
        require(handler.handleReferences(uri, {2, 11}, false).size() == 2, "x is used twice");
        f.docMgr.updateDocument(uri, "function f(int x): int {\n    int y = x;\n    return x + ;\n}\n", 2);
        f.docMgr.parseDocument(uri);
        require(handler.handleReferences(uri, {1, 12}, true).size() == 3, "x by its text");
    });
}

} // namespace mtype::lsp::test
