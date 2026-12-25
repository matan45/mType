#include "ImplementationHandlerTestSuite.hpp"
#include "../src/handlers/ImplementationHandler.hpp"
#include "NavigationFixture.hpp"

namespace mtype::lsp::test {

namespace {

std::vector<std::string> implementationsAt(NavigationFixture& ws, const std::string& file, int line, int character) {
    const std::string uri = ws.open(file);
    ImplementationHandler handler(&ws.docMgr, ws.index);
    std::vector<std::string> out;
    for (const auto& loc : handler.handleImplementation(uri, {line, character})) {
        out.push_back(fileAndLine(loc.uri, loc.range.start.line));
    }
    return out;
}

void writeShapes(NavigationFixture& ws) {
    ws.write("shapes/Shape.mt",
        "interface Shape {\n"
        "    function area(): float;\n"
        "}\n");
    ws.write("shapes/Circle.mt",
        "import { Shape } from \"./Shape.mt\";\n"
        "class Circle implements Shape {\n"
        "    public function area(): float { return 3.14; }\n"
        "}\n");
    ws.write("shapes/Square.mt",
        "import { Shape } from \"./Shape.mt\";\n"
        "class Square implements Shape {\n"
        "    public function area(): float { return 1.0; }\n"
        "}\n");
}

void registerMethodTests(LspTestHarness& harness) {
    harness.addTest("interface method call lists the implementations in closed files", []() {
        NavigationFixture ws;
        writeShapes(ws);
        ws.write("main.mt",
            "import { Shape } from \"./shapes/Shape.mt\";\n"
            "import { Circle } from \"./shapes/Circle.mt\";\n"
            "Shape s = new Circle();\n"
            "s.area();\n");
        requireSameSet(implementationsAt(ws, "main.mt", 3, 3), {"Circle.mt:2", "Square.mt:2"}, "s.area()");
    });

    harness.addTest("interface method declaration lists its implementations", []() {
        NavigationFixture ws;
        writeShapes(ws);
        requireSameSet(implementationsAt(ws, "shapes/Shape.mt", 1, 15), {"Circle.mt:2", "Square.mt:2"},
            "Shape.area declaration");
    });

    harness.addTest("abstract method lists concrete overrides only, through an abstract middle", []() {
        NavigationFixture ws;
        ws.write("main.mt",
            "abstract class Base {\n"                            // 0
            "    public abstract function run(): void;\n"        // 1
            "}\n"                                                // 2
            "abstract class Mid extends Base {\n"                // 3
            "    public abstract function run(): void;\n"        // 4  (abstract: not an implementation)
            "}\n"                                                // 5
            "class Leaf extends Mid {\n"                         // 6
            "    public function run(): void {}\n"               // 7
            "}\n"                                                // 8
            "class Other extends Base {\n"                       // 9
            "    public function run(): void {}\n"               // 10
            "    public function walk(): void {}\n"              // 11
            "}\n");                                              // 12
        requireSameSet(implementationsAt(ws, "main.mt", 1, 31), {"main.mt:7", "main.mt:10"}, "Base.run");
    });

    harness.addTest("generic parent: parameter types are compared through the type arguments", []() {
        NavigationFixture ws;
        ws.write("main.mt",
            "class Item {\n"                                             // 0
            "}\n"                                                        // 1
            "abstract class Container<T> {\n"                            // 2
            "    public abstract function put(T value): void;\n"         // 3
            "    public abstract function put(T value, int n): void;\n"  // 4
            "}\n"                                                        // 5
            "class Box<T> extends Container<T> {\n"                      // 6
            "    public function put(T value): void {}\n"                // 7
            "    public function put(T value, int n): void {}\n"         // 8
            "}\n"                                                        // 9
            "class ItemBox extends Box<Item> {\n"                        // 10
            "    public function put(Item value): void {}\n"             // 11
            "    public function put(string label): void {}\n"          // 12
            "}\n");                                                      // 13
        requireSameSet(implementationsAt(ws, "main.mt", 3, 31), {"main.mt:7", "main.mt:11"},
            "Container.put(T) reaches Box.put(T) and ItemBox.put(Item), not put(string)");
        requireSameSet(implementationsAt(ws, "main.mt", 4, 31), {"main.mt:8"}, "the two-parameter overload");
    });

    harness.addTest("generic methods: declared as function <R> m(, type parameters renamed", []() {
        NavigationFixture ws;
        ws.write("main.mt",
            "class Item {\n"                                                       // 0
            "}\n"                                                                  // 1
            "interface Mapper<T> {\n"                                              // 2
            "    function <R> apply(T value, R seed): R;\n"                        // 3
            "}\n"                                                                  // 4
            "class ItemMapper implements Mapper<Item> {\n"                         // 5
            "    public function <U> apply(Item value, U seed): U { return seed; }\n"  // 6
            "}\n"                                                                  // 7
            "Mapper<Item> m = new ItemMapper();\n"                                 // 8
            "m.apply(new Item(), 1);\n");                                          // 9
        requireSameSet(implementationsAt(ws, "main.mt", 3, 18), {"main.mt:6"}, "the generic declaration");
        requireSameSet(implementationsAt(ws, "main.mt", 9, 3), {"main.mt:6"}, "a call of it");
    });

    harness.addTest("a type imported under an alias", []() {
        NavigationFixture ws;
        writeShapes(ws);
        ws.write("main.mt",
            "import { Shape as Sh } from \"./shapes/Shape.mt\";\n"
            "import { Circle } from \"./shapes/Circle.mt\";\n"
            "Sh s = new Circle();\n"
            "s.area();\n");
        requireSameSet(implementationsAt(ws, "main.mt", 2, 1), {"Circle.mt:1", "Square.mt:1"}, "on the alias");
        requireSameSet(implementationsAt(ws, "main.mt", 3, 3), {"Circle.mt:2", "Square.mt:2"}, "a call through it");
    });

    harness.addTest("a call on a class includes the concrete method it inherits", []() {
        NavigationFixture ws;
        ws.write("main.mt",
            "class Animal {\n"                                   // 0
            "    public function speak(): void {}\n"             // 1
            "}\n"                                                // 2
            "class Dog extends Animal {\n"                       // 3
            "}\n"                                                // 4
            "class Puppy extends Dog {\n"                        // 5
            "    public function speak(): void {}\n"             // 6
            "}\n"                                                // 7
            "Dog d = new Dog();\n"                               // 8
            "d.speak();\n");                                     // 9
        requireSameSet(implementationsAt(ws, "main.mt", 9, 3), {"main.mt:1", "main.mt:6"}, "d.speak()");
    });

    harness.addTest("static members, fields and plain text give an empty list", []() {
        NavigationFixture ws;
        ws.write("main.mt",
            "class Util {\n"                                     // 0
            "    public static function helper(): void {}\n"     // 1
            "}\n"                                                // 2
            "Util::helper();\n"                                  // 3
            "int x = 5;\n");                                     // 4
        require(implementationsAt(ws, "main.mt", 3, 8).empty(), "static call");
        require(implementationsAt(ws, "main.mt", 1, 29).empty(), "static declaration");
        require(implementationsAt(ws, "main.mt", 4, 0).empty(), "a keyword");
        require(implementationsAt(ws, "main.mt", 4, 9).empty(), "past the end of the line");
    });

    harness.addTest("MYT-756 the declaration of an async method lists its implementations", []() {
        NavigationFixture ws;
        ws.write("Loader.mt",
            "interface Loader {\n"
            "    function async load(): Promise<Int>;\n"
            "    function async <T> later(T value): Promise<T>;\n"
            "}\n");
        ws.write("Disk.mt",
            "import { Loader } from \"./Loader.mt\";\n"
            "class Disk implements Loader {\n"
            "    public function async load(): Promise<Int> { return 1; }\n"
            "    public function async <T> later(T value): Promise<T> { return value; }\n"
            "}\n");
        requireSameSet(implementationsAt(ws, "Loader.mt", 1, 20), {"Disk.mt:2"}, "Loader.load");
        requireSameSet(implementationsAt(ws, "Loader.mt", 2, 24), {"Disk.mt:3"}, "Loader.later");
    });
}

void registerTypeTests(LspTestHarness& harness) {
    harness.addTest("class lists its transitive subclasses", []() {
        NavigationFixture ws;
        ws.write("main.mt",
            "class A {\n"                   // 0
            "}\n"                           // 1
            "class B extends A {\n"         // 2
            "}\n"                           // 3
            "class C extends B {\n"         // 4
            "}\n");                         // 5
        requireSameSet(implementationsAt(ws, "main.mt", 0, 6), {"main.mt:2", "main.mt:4"}, "subclasses of A");
    });

    harness.addTest("interface lists implementers and sub-interfaces", []() {
        NavigationFixture ws;
        ws.write("api/I.mt", "interface I {\n}\n");
        ws.write("main.mt",
            "import { I } from \"./api/I.mt\";\n"   // 0
            "interface J extends I {\n"             // 1
            "}\n"                                   // 2
            "class K implements J {\n"              // 3
            "}\n"                                   // 4
            "I x = new K();\n");                    // 5
        requireSameSet(implementationsAt(ws, "main.mt", 5, 0), {"main.mt:1", "main.mt:3"}, "below I");
    });

    // An import records the file's canonical path; the index keeps the
    // linked spelling the scan walked (as under macOS /var or RUNNER~1 on CI).
    harness.addTest("a workspace reached through a directory link", []() {
        NavigationFixture ws;
        if (!ws.rootThroughLink()) {
            std::cout << "         (no directory link here: nothing to check)\n";
            return;
        }
        ws.write("api/I.mt", "interface I {\n    function run(): void;\n}\n");
        ws.write("other/I.mt", "interface I {\n    function run(): void;\n}\n");
        ws.write("other/Z.mt",
            "import { I } from \"./I.mt\";\n"
            "class Z implements I {\n"
            "    public function run(): void {}\n"
            "}\n");
        ws.write("main.mt",
            "import { I } from \"./api/I.mt\";\n"     // 0
            "interface J extends I {\n"               // 1
            "}\n"                                     // 2
            "class K implements J {\n"                // 3
            "    public function run(): void {}\n"    // 4
            "}\n"                                     // 5
            "I x = new K();\n"                        // 6
            "x.run();\n");                            // 7
        requireSameSet(implementationsAt(ws, "main.mt", 6, 0), {"main.mt:1", "main.mt:3"}, "below the imported I");
        requireSameSet(implementationsAt(ws, "main.mt", 7, 3), {"main.mt:4"}, "x.run(), not the other I's Z");
    });
}

} // namespace

void ImplementationHandlerTestSuite::registerTests(LspTestHarness& harness) {
    registerMethodTests(harness);
    registerTypeTests(harness);
}

} // namespace mtype::lsp::test
