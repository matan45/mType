#include "ReferencesHandlerTestSuite.hpp"
#include "../src/handlers/ReferencesHandler.hpp"
#include "MarkedPlaces.hpp"
#include "NavigationFixture.hpp"

#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

const char* const kDog =
    "class Dog {\n"                                 // 0
    "    public function bark(): void {}\n"         // 1 ('bark' 20-24)
    "}\n";                                          // 2
const Position kBark{1, 21};

// "file:line" of each reference to what is at `at`.
std::vector<std::string> referencesTo(NavigationFixture& f, const std::string& uri, const Position& at,
                                      bool includeDeclaration = true) {
    ReferencesHandler handler(&f.docMgr, f.index);
    std::vector<std::string> found;
    for (const auto& ref : handler.handleReferences(uri, at, includeDeclaration)) {
        found.push_back(fileAndLine(ref.uri, ref.range.start.line));
    }
    return found;
}

} // namespace

void registerMyt756ReferencesHandlerTests(LspTestHarness& harness) {
    harness.addTest("MYT-756 a call in a closed file that declares nothing is found", []() {
        NavigationFixture f;
        f.write("Dog.mt", kDog);
        f.write("main.mt",
            "import { Dog } from \"./Dog.mt\";\n"          // 0
            "Dog d = new Dog();\n"                         // 1
            "d.bark();\n");                                // 2
        const std::string dog = f.open("Dog.mt");
        requireSameSet(referencesTo(f, dog, kBark), {"Dog.mt:1", "main.mt:2"}, "bark");
        requireSameSet(referencesTo(f, dog, {0, 7}, false), {"main.mt:0", "main.mt:1", "main.mt:1"}, "Dog");
    });

    harness.addTest("MYT-756 an override is found though its parent's file never names the method", []() {
        NavigationFixture f;
        f.write("Dog.mt", kDog);
        f.write("Hound.mt", "import { Dog } from \"./Dog.mt\";\nclass Hound extends Dog {}\n");
        f.write("Beagle.mt",
            "import { Hound } from \"./Hound.mt\";\n"      // 0
            "class Beagle extends Hound {\n"               // 1
            "    @Override\n"                              // 2
            "    public function bark(): void {}\n"        // 3
            "}\n");                                        // 4
        f.write("main.mt",
            "import { Beagle } from \"./Beagle.mt\";\n"    // 0
            "function walk(Beagle b): void {\n"            // 1
            "    b.bark();\n"                              // 2
            "}\n");                                        // 3
        const std::string dog = f.open("Dog.mt");
        requireSameSet(referencesTo(f, dog, kBark), {"Dog.mt:1", "Beagle.mt:3", "main.mt:2"}, "bark");
    });

    harness.addTest("MYT-756 a request during the workspace scan misses nothing", []() {
        NavigationFixture f;
        f.write("Dog.mt", kDog);
        f.write("Hound.mt",
            "import { Dog } from \"./Dog.mt\";\n"          // 0
            "class Hound extends Dog {\n"                  // 1
            "    @Override\n"                              // 2
            "    public function bark(): void {}\n"        // 3
            "}\n");                                        // 4
        f.write("main.mt",
            "import { Hound } from \"./Hound.mt\";\n"      // 0
            "Hound h = new Hound();\n"                     // 1
            "h.bark();\n");                                // 2
        f.index->cancelBuild();  // stops the scan where it knows the files and has read none
        const std::string dog = f.open("Dog.mt");
        require(f.index->findByName("Hound").empty(), "precondition: Hound.mt is not indexed");
        requireSameSet(referencesTo(f, dog, kBark), {"Dog.mt:1", "Hound.mt:3", "main.mt:2"}, "bark");
    });

    harness.addTest("MYT-756 the name in a comment or a string is no reference to a method", []() {
        NavigationFixture f;
        f.write("Dog.mt", kDog);
        f.write("notes.mt", "// bark\nstring note = \"bark\";\n");
        requireSameSet(referencesTo(f, f.open("Dog.mt"), kBark), {"Dog.mt:1"}, "bark");
    });

    harness.addTest("MYT-756 the text of an open document counts, not the one on disk", []() {
        NavigationFixture f;
        const std::string import = "import { Dog } from \"./Dog.mt\";\n";
        f.write("Dog.mt", kDog);
        f.write("main.mt", import + "Dog d = new Dog();\nd.bark();\n");
        const std::string dog = f.open("Dog.mt");
        f.docMgr.openDocument(f.uriOf("main.mt"), import + "Dog d = new Dog();\n\n\nd.bark();\n", 1);
        requireSameSet(referencesTo(f, dog, kBark), {"Dog.mt:1", "main.mt:4"}, "bark");
        f.docMgr.updateDocument(f.uriOf("main.mt"), "int x = 1;\n", 2);
        requireSameSet(referencesTo(f, dog, kBark), {"Dog.mt:1"}, "bark after the call was deleted");
    });

    harness.addTest("MYT-756 only files that have the name are parsed, and none stays loaded", []() {
        NavigationFixture f;
        f.write("Dog.mt", kDog);
        f.write("main.mt", "import { Dog } from \"./Dog.mt\";\nDog d = new Dog();\nd.bark();\n");
        f.write("barking.mt", "function barking(): int { return 1; }\n");
        f.write("other.mt", "function other(): int { return 2; }\n");
        const std::string dog = f.open("Dog.mt");
        const auto generation = f.docMgr.getDocument(dog)->parseGeneration;
        for (int i = 1; i <= 2; ++i) {
            require(referencesTo(f, dog, kBark).size() == 2, "expected the declaration and one call");
            require(f.docMgr.getAllOpenUris() == std::vector<std::string>{dog}, "a file stayed loaded");
        }
        f.docMgr.parseDocument(dog);
        const auto parsed = f.docMgr.getDocument(dog)->parseGeneration - generation - 1;
        require(parsed == 2, "main.mt once per request, got " + std::to_string(parsed) + " parses");
    });

    harness.addTest("MYT-756 a method of an interface: implementations and calls in all files", []() {
        NavigationFixture f;
        f.write("Shape.mt",
            "interface Shape {\n"                          // 0
            "    function area(): int;\n"                  // 1 ('area' 13-17)
            "}\n");                                        // 2
        f.write("Square.mt",
            "import { Shape } from \"./Shape.mt\";\n"      // 0
            "class Square implements Shape {\n"            // 1
            "    @Override\n"                              // 2
            "    public function area(): int { return 4; }\n"  // 3
            "}\n");                                        // 4
        f.write("Lot.mt", "class Lot {\n    public function area(): int { return 9; }\n}\n");
        f.write("main.mt",
            "import { Shape } from \"./Shape.mt\";\n"      // 0
            "import { Square } from \"./Square.mt\";\n"    // 1
            "import { Lot } from \"./Lot.mt\";\n"          // 2
            "Shape s = new Square();\n"                    // 3
            "print(s.area());\n"                           // 4
            "print(new Square().area());\n"                // 5
            "print(new Lot().area());\n");                 // 6
        const std::string shape = f.open("Shape.mt");
        const std::vector<std::string> expected = {"Shape.mt:1", "Square.mt:3", "main.mt:4", "main.mt:5"};
        requireSameSet(referencesTo(f, shape, {1, 14}), expected, "from the signature");
        f.docMgr.openDocument(f.uriOf("main.mt"), f.files.at("main.mt"), 1);
        requireSameSet(referencesTo(f, f.uriOf("main.mt"), {4, 9}), expected, "from a call");
    });

    harness.addTest("MYT-756 files that start with a byte order mark", []() {
        const std::string mark = "\xEF\xBB\xBF";
        NavigationFixture f;
        f.write("Dog.mt", mark + kDog);
        f.write("main.mt", mark + "import { Dog } from \"./Dog.mt\"; print(new Dog().bark());\n");
        f.write("open.mt", "import { Dog } from \"./Dog.mt\";\nDog d = new Dog();\nd.bark();\n");
        const std::string open = f.open("open.mt");
        requireSameSet(referencesTo(f, open, {2, 3}), {"Dog.mt:1", "main.mt:0", "open.mt:2"}, "bark");
        require(!f.index->listAll(10).empty(), "the class is indexed");
    });

    harness.addTest("MYT-756 the place of a call is its name, also over several lines", []() {
        const std::string source =
            "function add(int a, int b): int { return a + b; }\n"   // 0
            "class Box<T> { public constructor(T v) {} }\n"         // 1
            "int x = add(\n"                                        // 2 ('add' 8-11)
            "    add(1, 2),\n"                                      // 3 ('add' 4-7)
            "    3\n"                                               // 4
            ");\n";                                                 // 5
        NavigationFixture f;
        f.write("main.mt", source);
        const std::string uri = f.open("main.mt");
        ReferencesHandler handler(&f.docMgr, f.index);
        const auto refs = handler.handleReferences(uri, {3, 5}, false);
        require(refs.size() == 2, "expected two calls, got " + std::to_string(refs.size()));
        require(refs[0].range.start.line == 2 && refs[0].range.start.character == 8, "the outer call");
        require(refs[1].range.start.line == 3 && refs[1].range.start.character == 4, "the inner call");
        require(refs[1].range.end.line == 3 && refs[1].range.end.character == 7, "it ends behind the name");
    });

    harness.addTest("MYT-756 a use through an alias of an import is found", []() {
        const Files files = {
            {"a.mt", "class Foo/*class*/ {\n"
                     "    public int age/*field*/ = 1;\n"
                     "    public function bark/*method*/(): int { return this.age/*field*/; }\n"
                     "}\n"
                     "function make/*function*/(): Foo/*class*/ { return new Foo/*class*/(); }\n"},
            {"m.mt", "import { Foo/*class*/ as Bar/*class*/, make/*function*/ as build/*function*/ } from \"./a.mt\";\n"
                     "Bar/*class*/ b = new Bar/*class*/();\n"
                     "print(b.bark/*method*/() + b.age/*field*/);\n"
                     "Bar/*class*/ c = build/*function*/();\n"},
            {"other.mt", "class Bar { public int age = 2; public function bark(): int { return 1; } }\n"
                         "function build(): Bar { return new Bar(); }\nprint(build().bark() + build().age);\n"},
        };
        const std::vector<std::vector<std::string>> cases = {
            {"class", "Foo", "Bar"}, {"function", "make", "build"}, {"method", "bark"}, {"field", "age"}};
        for (const auto& spelling : cases) {
            const std::string& meaning = spelling.front();
            std::vector<Place> places;
            for (std::size_t i = 1; i < spelling.size(); ++i) {
                const auto spelledSo = markedPlaces(files, spelling[i]).at(meaning);
                places.insert(places.end(), spelledSo.begin(), spelledSo.end());
            }
            requireFoundFromEach(files, places, false, meaning);
        }
    });

    harness.addTest("MYT-756 a type parameter is that of its own class, interface or function", []() {
        const Files files = {{"main.mt",
            "class Box<T/*box*/> {\n"                                                                      // 0
            "    private T/*box*/ item; // T here is a word\n"                                             // 1
            "    public constructor(T/*box*/ item) {}\n"                                                   // 2
            "    public function get(): T/*box*/ { return this.item; }\n"                                  // 3
            "    public function <T/*own*/> pick(T/*own*/ a, T/*own*/ b): T/*own*/ { return a; }\n"        // 4
            "    public function same(Box<T/*box*/> o): bool { print(\"T\"); return o == this; }\n"        // 5
            "}\n"
            "interface Source<K, T/*source*/> { function next(K key): T/*source*/; }\n"
            "function <T/*function*/> first(T/*function*/[] all): T/*function*/ { return all[0]; }\n"
            "print(new Box<Int>(new Int(1)).get());\n"}};
        requireByMeaning(files, "T", false);
        NavigationFixture f;
        f.write("main.mt", files.at("main.mt"));
        const std::string uri = f.open("main.mt");
        requireSameSet(referencesTo(f, uri, {1, 12}, false), {"main.mt:1", "main.mt:2", "main.mt:3", "main.mt:5"},
                       "T without its declaration");
    });

    harness.addTest("MYT-756 references keep to the programs with the declaration", []() {
        requireByMeaning({
            {"a.mt", "class Dog/*a*/ { public function bark(): int { return 1; } }\nprint(new Dog/*a*/().bark());\n"},
            {"b.mt", "class Dog/*b*/ { public function bark(): int { return 2; } }\n"},
            {"useB.mt", "import * from \"./b.mt\";\nprint(new Dog/*b*/().bark());\n"},
        }, "Dog", false);
        requireByMeaning({
            {"a.mt", "class Dog { public function bark/*a*/(): int { return 1; } }\nprint(new Dog().bark/*a*/());\n"},
            {"b.mt", "class Dog { public function bark/*b*/(): int { return 2; } }\n"},
            {"useB.mt", "import * from \"./b.mt\";\nprint(new Dog().bark/*b*/());\n"},
        }, "bark", false);
        requireByMeaning({
            {"a.mt", "class Dog { public int age/*a*/ = 1; }\nprint(new Dog().age/*a*/);\n"},
            {"b.mt", "class Dog { public int age/*b*/ = 2; }\n"},
            {"useB.mt", "import * from \"./b.mt\";\nprint(new Dog().age/*b*/);\n"},
        }, "age", false);
    });

    // main.mt has both; use.mt imports nothing.
    harness.addTest("MYT-756 references reach the files that a program brings together", []() {
        requireByMeaning({
            {"limits.mt", "int limit/*variable*/ = 3;\n"},
            {"use.mt", "function over(int n): bool { return n > limit/*variable*/; }\n"},
            {"main.mt", "import { limit/*variable*/ } from \"./limits.mt\";\nimport * from \"./use.mt\";\nprint(over(limit/*variable*/));\n"},
            {"other.mt", "int limit/*other*/ = 4;\nprint(limit/*other*/);\n"},
        }, "limit", false);
    });

    harness.addTest("MYT-756 a workspace behind a link has each file once, in the client's spelling", []() {
        NavigationFixture f;
        if (!f.rootThroughLink()) return;
        f.write("Dog.mt", kDog);
        f.write("main.mt", "import { Dog } from \"./Dog.mt\";\nDog d = new Dog();\nd.bark();\n");
        const std::string dog = f.open("Dog.mt");
        ReferencesHandler handler(&f.docMgr, f.index);
        const auto refs = handler.handleReferences(dog, kBark, true);
        require(refs.size() == 2, "expected two references, got " + std::to_string(refs.size()));
        require(refs[0].uri == dog && refs[1].uri == f.uriOf("main.mt"), "got " + refs[0].uri + ", " + refs[1].uri);
    });
}

} // namespace mtype::lsp::test
