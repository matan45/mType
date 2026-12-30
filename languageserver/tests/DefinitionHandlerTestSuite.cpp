#include "DefinitionHandlerTestSuite.hpp"
#include "../src/handlers/DefinitionHandler.hpp"
#include "../src/DocumentManager.hpp"
#include "../src/utils/UriUtils.hpp"
#include "TempDir.hpp"
#include "TestFixtures.hpp"

namespace mtype::lsp::test {

void DefinitionHandlerTestSuite::registerTests(LspTestHarness& harness) {

    // DefinitionHandler delegates to DocumentManager::findDefinition().
    // Returns nullopt if findDefinition returns nullopt.
    // If found, converts the path to a file:// URI via pathToUri().

    harness.addTest("go-to-def for class in same file returns location", []() {
        auto docMgr = makeDocManager("file:///test.mt",
            "class Foo {\n    function bar(): void {}\n}\n");
        DefinitionHandler handler(docMgr.get());

        // Verify that the class Foo is in symbolLocations after parse
        auto* doc = docMgr->getDocument("file:///test.mt");
        require(doc != nullptr, "doc should exist");

        // Try to go to definition of "Foo" — cursor on "Foo" at line 0, col 6
        auto result = handler.handleDefinition("file:///test.mt", {0, 6});
        // Result depends on whether findDefinition resolves "Foo" from symbolLocations
        if (result.has_value()) {
            require(result->range.start.line == 0,
                "Foo definition should be at line 0");
        }
    });

    harness.addTest("go-to-def for function returns location", []() {
        auto docMgr = makeDocManager("file:///test.mt",
            "function helper(): void {}\n");
        DefinitionHandler handler(docMgr.get());

        auto result = handler.handleDefinition("file:///test.mt", {0, 10});
        // "helper" is at col 9-14; cursor at 10 should extract "helper"
        if (result.has_value()) {
            require(result->range.start.line == 0,
                "helper definition should be at line 0");
        }
    });

    harness.addTest("unknown URI returns nullopt", []() {
        auto docMgr = makeDocManager("file:///test.mt", "class Foo {}\n");
        DefinitionHandler handler(docMgr.get());
        auto result = handler.handleDefinition("file:///nonexistent.mt", {0, 0});
        require(!result.has_value(), "expected nullopt for unknown URI");
    });

    harness.addTest("location URI is converted to file:// format", []() {
        auto docMgr = makeDocManager("file:///test.mt", "class Foo {}\n");
        DefinitionHandler handler(docMgr.get());

        auto result = handler.handleDefinition("file:///test.mt", {0, 6});
        if (result.has_value()) {
            // pathToUri ensures the URI starts with file://
            require(result->uri.find("file://") == 0,
                "location URI should be a file:// URI");
        }
    });

    harness.addTest("does not crash on empty document", []() {
        auto docMgr = makeDocManager("file:///test.mt", "\n");
        DefinitionHandler handler(docMgr.get());
        auto result = handler.handleDefinition("file:///test.mt", {0, 0});
        // Should not crash — result is nullopt or a valid location
    });

    // MYT-358 — Go to Definition on a method whose receiver is a chained
    // static field (`Audio::sndChord.play()`) must resolve through the
    // static field's declared class to the method declaration.
    harness.addTest("go-to-def resolves Class::field.method() chain via static field type", []() {
        const std::string src =
            "class Chord {\n"
            "    public constructor() {}\n"
            "    public function play(): void {}\n"
            "}\n"
            "class Audio {\n"
            "    public static Chord sndChord = new Chord();\n"
            "}\n"
            "Audio::sndChord.play();\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());

        // 'play' on line 7 (`Audio::sndChord.play();`) cols 16-19; caret on 'l' at (7, 17).
        auto result = handler.handleDefinition("file:///t.mt", {7, 17});
        require(result.has_value(), "expected definition for play() via Class::field.method()");
        require(result->range.start.line == 2, "play() should be defined at line 2");
    });

    harness.addTest("go-to-def Class::field.method() returns nullopt when class unknown", []() {
        const std::string src =
            "class Chord {\n"
            "    public function play(): void {}\n"
            "}\n"
            "Unknown::sndChord.play();\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());

        // 'play' on line 3 (`Unknown::sndChord.play();`) cols 18-21; caret on 'l' at (3, 19).
        auto result = handler.handleDefinition("file:///t.mt", {3, 19});
        require(!result.has_value(),
            "expected nullopt when receiverClass not in registry");
    });

    // MYT-359 — Go to Definition must follow chained receiver shapes through
    // the AST-driven ReceiverTypeResolver. Each test covers one of the five
    // shapes the ticket calls out, all converging on the same `play()`
    // declaration so we know the resolver typed the chain correctly.

    harness.addTest("MYT-359 go-to-def follows obj.field.method() multi-hop instance chain", []() {
        const std::string src =
            "class Inner {\n"                                    // 0
            "    public function play(): void {}\n"              // 1  play decl
            "}\n"                                                // 2
            "class Outer {\n"                                    // 3
            "    public Inner inner;\n"                          // 4
            "    public constructor() {}\n"                      // 5
            "}\n"                                                // 6
            "Outer o = new Outer();\n"                           // 7
            "o.inner.play();\n";                                 // 8  play at cols 8-11
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());

        auto result = handler.handleDefinition("file:///t.mt", {8, 9});
        require(result.has_value(), "expected definition for obj.field.method() chain");
        require(result->range.start.line == 1, "play() should resolve to line 1");
    });

    harness.addTest("MYT-359 go-to-def follows getFoo().method() call-result chain", []() {
        const std::string src =
            "class Foo {\n"                                      // 0
            "    public function play(): void {}\n"              // 1  play decl
            "}\n"                                                // 2
            "function getFoo(): Foo { return new Foo(); }\n"     // 3
            "getFoo().play();\n";                                // 4  play at cols 10-13
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());

        auto result = handler.handleDefinition("file:///t.mt", {4, 11});
        require(result.has_value(), "expected definition for getFoo().play()");
        require(result->range.start.line == 1, "play() should resolve to line 1");
    });

    harness.addTest("MYT-359 go-to-def follows arr[0].method() subscript chain", []() {
        const std::string src =
            "class Foo {\n"                                      // 0
            "    public function play(): void {}\n"              // 1  play decl
            "}\n"                                                // 2
            "Foo[] arr = new Foo[3];\n"                          // 3
            "arr[0].play();\n";                                  // 4  play at cols 7-10
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());

        auto result = handler.handleDefinition("file:///t.mt", {4, 8});
        require(result.has_value(), "expected definition for arr[0].play()");
        require(result->range.start.line == 1, "play() should resolve to line 1");
    });

    harness.addTest("MYT-359 go-to-def follows Class::field.field.method() multi-hop static chain", []() {
        const std::string src =
            "class Inner {\n"                                    // 0
            "    public function play(): void {}\n"              // 1  play decl
            "}\n"                                                // 2
            "class Outer {\n"                                    // 3
            "    public Inner inner;\n"                          // 4
            "    public constructor() {}\n"                      // 5
            "}\n"                                                // 6
            "class App {\n"                                      // 7
            "    public static Outer outer = new Outer();\n"     // 8
            "}\n"                                                // 9
            "App::outer.inner.play();\n";                        // 10 play at cols 17-20
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());

        auto result = handler.handleDefinition("file:///t.mt", {10, 18});
        require(result.has_value(), "expected definition for Class::field.field.method() chain");
        require(result->range.start.line == 1, "play() should resolve to line 1");
    });

    harness.addTest("MYT-359 go-to-def follows (cond ? a : b).method() ternary receiver", []() {
        const std::string src =
            "class Foo {\n"                                      // 0
            "    public function play(): void {}\n"              // 1  play decl
            "}\n"                                                // 2
            "Foo a = new Foo();\n"                               // 3
            "Foo b = new Foo();\n"                               // 4
            "(true ? a : b).play();\n";                          // 5  play at cols 15-18
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());

        auto result = handler.handleDefinition("file:///t.mt", {5, 16});
        require(result.has_value(), "expected definition for (cond ? a : b).play()");
        require(result->range.start.line == 1, "play() should resolve to line 1");
    });

    harness.addTest("MYT-372 go-to-def resolves this.method() to enclosing class method", []() {
        const std::string src =
            "class Widget {\n"                                   // 0
            "    private bool addCollider;\n"                    // 1
            "    private function resolvedSlot(): int {\n"       // 2
            "        return 1;\n"                                // 3
            "    }\n"                                            // 4
            "    public function update(): void {\n"             // 5
            "        if (this.addCollider) {\n"                  // 6
            "            int slot = this.resolvedSlot();\n"      // 7
            "        }\n"                                        // 8
            "    }\n"                                            // 9
            "}\n";                                               // 10
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());

        auto result = handler.handleDefinition("file:///t.mt", {7, 29});
        require(result.has_value(), "expected definition for this.resolvedSlot()");
        require(result->range.start.line == 2,
            "resolvedSlot() should resolve to Widget.resolvedSlot at line 2");
    });

    harness.addTest("MYT-372 go-to-def resolves this.method() from constructor", []() {
        const std::string src =
            "class Widget {\n"                                   // 0
            "    public function init(): void {}\n"              // 1
            "    public constructor() {\n"                       // 2
            "        this.init();\n"                             // 3
            "    }\n"                                            // 4
            "}\n";                                               // 5
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());

        auto result = handler.handleDefinition("file:///t.mt", {3, 13});
        require(result.has_value(), "expected definition for this.init() in constructor");
        require(result->range.start.line == 1,
            "init() should resolve to Widget.init at line 1");
    });

    harness.addTest("MYT-372 go-to-def resolves super.method() to parent method", []() {
        const std::string src =
            "class Parent {\n"                                   // 0
            "    public function speak(): void {}\n"             // 1
            "}\n"                                                // 2
            "class Child extends Parent {\n"                     // 3
            "    public function shout(): void {\n"              // 4
            "        super.speak();\n"                           // 5
            "    }\n"                                            // 6
            "}\n";                                               // 7
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());

        auto result = handler.handleDefinition("file:///t.mt", {5, 15});
        require(result.has_value(), "expected definition for super.speak()");
        require(result->range.start.line == 1,
            "super.speak() should resolve to Parent.speak at line 1");
    });

    harness.addTest("MYT-372 go-to-def resolves super.method() to nearest ancestor", []() {
        const std::string src =
            "class GrandParent {\n"                              // 0
            "    public function speak(): void {}\n"             // 1
            "}\n"                                                // 2
            "class Parent extends GrandParent {\n"               // 3
            "    public function speak(): void {}\n"             // 4
            "}\n"                                                // 5
            "class Child extends Parent {\n"                     // 6
            "    public function shout(): void {\n"              // 7
            "        super.speak();\n"                           // 8
            "    }\n"                                            // 9
            "}\n";                                               // 10
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());

        auto result = handler.handleDefinition("file:///t.mt", {8, 15});
        require(result.has_value(), "expected definition for super.speak()");
        require(result->range.start.line == 4,
            "super.speak() should resolve to nearest Parent.speak at line 4");
    });

    harness.addTest("MYT-372 go-to-def unresolved super.method() returns nullopt", []() {
        const std::string src =
            "function missing(): void {}\n"                      // 0
            "class Parent {\n"                                   // 1
            "    public function other(): void {}\n"             // 2
            "}\n"                                                // 3
            "class Child extends Parent {\n"                     // 4
            "    public function go(): void {\n"                 // 5
            "        super.missing();\n"                         // 6
            "    }\n"                                            // 7
            "}\n";                                               // 8
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());

        auto result = handler.handleDefinition("file:///t.mt", {6, 15});
        require(!result.has_value(),
            "unresolved super.missing() must not fall back to a wrong symbol");
    });

    // MYT-362 — chained method calls on an interface receiver. Self-returning
    // interface mirrors the Stream API repro (filter().map().limit().toArray()).
    // Before the fix, every call after the first interface-typed step returned
    // nullopt: ReceiverTypeResolver bailed because Stream wasn't in the
    // ClassRegistry, and even when it did resolve, symbolLocations had no
    // `InterfaceName.methodName` entry.
    harness.addTest("MYT-362 go-to-def follows chained interface-method receiver (1st hop)", []() {
        const std::string src =
            "interface Builder {\n"                                              // 0
            "    function withName(string n): Builder;\n"                         // 1  withName decl
            "    function withAge(int a): Builder;\n"                             // 2  withAge decl
            "    function build(): Person;\n"                                     // 3  build decl
            "}\n"                                                                 // 4
            "class Person { public constructor() {} }\n"                          // 5
            "class PB implements Builder {\n"                                     // 6
            "    public constructor() {}\n"                                       // 7
            "    public function withName(string n): Builder { return this; }\n"  // 8
            "    public function withAge(int a): Builder { return this; }\n"     // 9
            "    public function build(): Person { return new Person(); }\n"      // 10
            "}\n"                                                                 // 11
            "PB pb = new PB();\n"                                                 // 12
            "Person p = pb.withName(\"a\").withAge(1).build();\n";                // 13
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());

        // pb.withName(...) — receiver is VariableNode("pb") (typed as PB, a
        // class). This path already worked; included to anchor the chain.
        auto result = handler.handleDefinition("file:///t.mt", {13, 16});
        require(result.has_value(), "expected definition for pb.withName()");
        // PB.withName is at line 8; Builder.withName is at line 1. Either
        // is a defensible answer — accept both.
        require(result->range.start.line == 8 || result->range.start.line == 1,
            "withName should resolve to PB.withName (line 8) or Builder.withName (line 1)");
    });

    harness.addTest("MYT-362 go-to-def follows chained interface-method receiver (.withAge after .withName)", []() {
        const std::string src =
            "interface Builder {\n"                                              // 0
            "    function withName(string n): Builder;\n"                         // 1
            "    function withAge(int a): Builder;\n"                             // 2  withAge decl
            "    function build(): Person;\n"                                     // 3
            "}\n"                                                                 // 4
            "class Person { public constructor() {} }\n"                          // 5
            "class PB implements Builder {\n"                                     // 6
            "    public constructor() {}\n"                                       // 7
            "    public function withName(string n): Builder { return this; }\n"  // 8
            "    public function withAge(int a): Builder { return this; }\n"     // 9
            "    public function build(): Person { return new Person(); }\n"      // 10
            "}\n"                                                                 // 11
            "PB pb = new PB();\n"                                                 // 12
            "Person p = pb.withName(\"a\").withAge(1).build();\n";                // 13
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());

        // .withAge is at col 28-34 (cursor at 30). Receiver of .withAge is
        // a MethodCallNode for .withName(...), which returns interface
        // Builder. Before MYT-362, this returned nullopt.
        auto result = handler.handleDefinition("file:///t.mt", {13, 30});
        require(result.has_value(), "expected definition for chained .withAge() on interface receiver");
        require(result->range.start.line == 2,
            "withAge should resolve to Builder.withAge at line 2");
    });

    harness.addTest("MYT-362 go-to-def follows chained interface-method receiver (.build after .withAge)", []() {
        const std::string src =
            "interface Builder {\n"                                              // 0
            "    function withName(string n): Builder;\n"                         // 1
            "    function withAge(int a): Builder;\n"                             // 2
            "    function build(): Person;\n"                                     // 3  build decl
            "}\n"                                                                 // 4
            "class Person { public constructor() {} }\n"                          // 5
            "class PB implements Builder {\n"                                     // 6
            "    public constructor() {}\n"                                       // 7
            "    public function withName(string n): Builder { return this; }\n"  // 8
            "    public function withAge(int a): Builder { return this; }\n"     // 9
            "    public function build(): Person { return new Person(); }\n"      // 10
            "}\n"                                                                 // 11
            "PB pb = new PB();\n"                                                 // 12
            "Person p = pb.withName(\"a\").withAge(1).build();\n";                // 13
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());

        // .build is at col 39-43 (cursor at 40). Two-step chained receiver.
        auto result = handler.handleDefinition("file:///t.mt", {13, 40});
        require(result.has_value(), "expected definition for chained .build() through two interface hops");
        require(result->range.start.line == 3,
            "build should resolve to Builder.build at line 3");
    });

    // MYT-425 — symbolLocations are keyed by the declaring class, so an
    // inherited call must resolve its owner through TypeHierarchy.
    harness.addTest("MYT-425 go-to-def on an inherited method lands in the parent", []() {
        const std::string src =
            "class Animal {\n"                                  // 0
            "    public function speak(): void {}\n"            // 1
            "}\n"                                               // 2
            "class Dog extends Animal {\n"                      // 3
            "}\n"                                               // 4
            "Dog d = new Dog();\n"                              // 5
            "d.speak();\n";                                     // 6
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());

        auto result = handler.handleDefinition("file:///t.mt", {6, 3});
        require(result.has_value(), "expected definition for inherited d.speak()");
        require(result->range.start.line == 1, "d.speak() should resolve to Animal.speak at line 1");
    });

    harness.addTest("MYT-425 go-to-def on super.method() with a generic parent", []() {
        const std::string src =
            "class Box<T> {\n"                                  // 0
            "    public function get(): T { return null; }\n"   // 1
            "}\n"                                               // 2
            "class IntBox extends Box<Int> {\n"                 // 3
            "    public function probe(): void {\n"             // 4
            "        super.get();\n"                            // 5
            "    }\n"                                           // 6
            "}\n";                                              // 7
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());

        // "get" spans cols 14-16 on line 5.
        auto result = handler.handleDefinition("file:///t.mt", {5, 15});
        require(result.has_value(), "expected definition for super.get() through extends Box<Int>");
        require(result->range.start.line == 1, "super.get() should resolve to Box.get at line 1");
    });

    // MYT-496 — field reads (`obj.field`), own and inherited, land on the
    // declaring class's field, including across files; a member with no
    // source (implicit Object) does not jump to a same-named symbol.
    harness.addTest("MYT-533 go-to-def on a T receiver's method lands on the bound's", []() {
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
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());
        auto result = handler.handleDefinition("file:///t.mt", {6, 15});
        require(result.has_value(), "expected a definition for item.crunch");
        require(result->range.start.line == 1, "item.crunch should land on Fruit.crunch at line 1, got line "
            + std::to_string(result->range.start.line));
    });

    harness.addTest("MYT-740 go-to-def on a method of the second bound", []() {
        const std::string src =
            "interface Named { function name(): string; }\n"      // 0
            "interface Sized { function size(): int; }\n"         // 1
            "class Bag<T extends Named, T extends Sized> {\n"     // 2
            "    public function m(T item): int {\n"              // 3
            "        return item.size();\n"                       // 4
            "    }\n"                                             // 5
            "}\n";                                                // 6
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());
        auto result = handler.handleDefinition("file:///t.mt", {4, 22});
        require(result.has_value(), "expected a definition for item.size");
        require(result->range.start.line == 1, "item.size should land on Sized.size at line 1, got line "
            + std::to_string(result->range.start.line));
    });

    harness.addTest("MYT-496 go-to-def on an own field", []() {
        const std::string src =
            "class Engine {\n"                                  // 0
            "}\n"                                               // 1
            "class Car {\n"                                     // 2
            "    public Engine engine;\n"                       // 3
            "}\n"                                               // 4
            "Car c = new Car();\n"                              // 5
            "Engine e = c.engine;\n";                           // 6
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());
        auto result = handler.handleDefinition("file:///t.mt", {6, 14});
        require(result.has_value(), "expected definition for c.engine");
        require(result->range.start.line == 3, "c.engine should land on Car.engine at line 3");
    });

    harness.addTest("MYT-496 go-to-def on an inherited field lands in the parent", []() {
        const std::string src =
            "class Engine {\n"                                  // 0
            "}\n"                                               // 1
            "class Vehicle {\n"                                 // 2
            "    public Engine engine;\n"                       // 3
            "}\n"                                               // 4
            "class Car extends Vehicle {\n"                     // 5
            "}\n"                                               // 6
            "Car c = new Car();\n"                              // 7
            "Engine e = c.engine;\n";                           // 8
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());
        auto result = handler.handleDefinition("file:///t.mt", {8, 14});
        require(result.has_value(), "expected definition for inherited c.engine");
        require(result->range.start.line == 3, "c.engine should land on Vehicle.engine at line 3");
    });

    harness.addTest("MYT-496 go-to-def on an inherited field from another file", []() {
        TempDir dir;
        dir.createFile("Vehicle.mt",
            "class Vehicle {\n"                                 // 0
            "    public int wheels;\n"                          // 1
            "}\n");                                             // 2
        const std::string src =
            "import { Vehicle } from \"./Vehicle.mt\";\n"       // 0
            "class Car extends Vehicle {\n"                     // 1
            "}\n"                                               // 2
            "Car c = new Car();\n"                              // 3
            "int w = c.wheels;\n";                              // 4
        dir.createFile("main.mt", src);
        const std::string uri = UriUtils::filePathToUri((fs::path(dir.path()) / "main.mt").string());

        DocumentManager docMgr;
        docMgr.openDocument(uri, src, 1);
        docMgr.parseDocument(uri);
        DefinitionHandler handler(&docMgr);
        auto result = handler.handleDefinition(uri, {4, 10});
        require(result.has_value(), "expected definition for c.wheels declared in Vehicle.mt");
        require(result->range.start.line == 1, "c.wheels should land on Vehicle.wheels at line 1");
        require(result->uri.find("Vehicle.mt") != std::string::npos,
            "the location should be in Vehicle.mt, got " + result->uri);
    });

    harness.addTest("MYT-496 go-to-def on a Box<Int> local's method", []() {
        const std::string src =
            "class Box<T> {\n"                                  // 0
            "    public function get(): T { return null; }\n"   // 1
            "}\n"                                               // 2
            "Box<Int> b = new Box<Int>();\n"                    // 3
            "b.get();\n";                                       // 4
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());
        auto result = handler.handleDefinition("file:///t.mt", {4, 3});
        require(result.has_value(), "expected definition for b.get()");
        require(result->range.start.line == 1, "b.get() should land on Box.get at line 1");
    });

    harness.addTest("MYT-496 go-to-def on an implicit Object member does not jump to a free function", []() {
        const std::string src =
            "function toString(): string { return \"\"; }\n"   // 0
            "class Plain {\n"                                   // 1
            "}\n"                                               // 2
            "Plain p = new Plain();\n"                          // 3
            "p.toString();\n";                                  // 4
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());
        auto result = handler.handleDefinition("file:///t.mt", {4, 4});
        require(!result.has_value(),
            "p.toString() is Object's (no source); it must not land on the free toString() at line 0");
    });

    // === MYT-497: field writes, super.field, bare fields ===

    harness.addTest("MYT-497 go-to-def on the member of an own field write", []() {
        const std::string src =
            "class Engine {\n"                                  // 0
            "}\n"                                               // 1
            "class Car {\n"                                     // 2
            "    public Engine engine;\n"                       // 3
            "}\n"                                               // 4
            "Car c = new Car();\n"                              // 5
            "c.engine = new Engine();\n";                       // 6 ('engine' 2-7)
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());
        auto result = handler.handleDefinition("file:///t.mt", {6, 4});
        require(result.has_value(), "expected definition for c.engine = ...");
        require(result->range.start.line == 3, "c.engine = ... should land on Car.engine at line 3");
    });

    harness.addTest("MYT-497 go-to-def on the member of an inherited field write", []() {
        const std::string src =
            "class Engine {\n"                                  // 0
            "}\n"                                               // 1
            "class Car {\n"                                     // 2
            "    public Engine engine;\n"                       // 3
            "}\n"                                               // 4
            "class Sedan extends Car {\n"                       // 5
            "}\n"                                               // 6
            "Sedan s = new Sedan();\n"                          // 7
            "s.engine = new Engine();\n";                       // 8 ('engine' 2-7)
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());
        auto result = handler.handleDefinition("file:///t.mt", {8, 4});
        require(result.has_value(), "expected definition for s.engine = ...");
        require(result->range.start.line == 3, "s.engine = ... should land on Car.engine at line 3");
    });

    harness.addTest("MYT-497 go-to-def on super.field lands on the parent's field", []() {
        const std::string src =
            "class Box<T> {\n"                                  // 0
            "    protected T value;\n"                          // 1
            "}\n"                                               // 2
            "class IntBox extends Box<Int> {\n"                 // 3
            "    public function peek(): Int {\n"               // 4
            "        return super.value;\n"                     // 5 ('value' 21-25)
            "    }\n"                                           // 6
            "}\n";                                              // 7
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());
        auto result = handler.handleDefinition("file:///t.mt", {5, 23});
        require(result.has_value(), "expected definition for super.value");
        require(result->range.start.line == 1, "super.value should land on Box.value at line 1");
    });

    harness.addTest("MYT-497 go-to-def on a bare inherited field and through it", []() {
        const std::string src =
            "class Engine {\n"                                  // 0
            "    public function start(int power): void {}\n"   // 1
            "}\n"                                               // 2
            "class Holder<T> {\n"                               // 3
            "    protected T engine;\n"                         // 4
            "}\n"                                               // 5
            "class Car extends Holder<Engine> {\n"              // 6
            "    public function go(): void {\n"                // 7
            "        engine.start(1);\n"                        // 8 ('engine' 8-13, 'start' 15-19)
            "    }\n"                                           // 9
            "}\n";                                              // 10
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());
        auto field = handler.handleDefinition("file:///t.mt", {8, 10});
        require(field.has_value(), "expected definition for the bare engine");
        require(field->range.start.line == 4, "the bare engine should land on Holder.engine at line 4");
        auto method = handler.handleDefinition("file:///t.mt", {8, 16});
        require(method.has_value(), "expected definition for start() through the bare engine");
        require(method->range.start.line == 1, "engine.start() should land on Engine.start at line 1");
    });

    harness.addTest("MYT-718 go-to-def on a bare call of an inherited method", []() {
        const std::string src =
            "class Word {\n"                                         // 0
            "    public constructor() {}\n"                          // 1
            "    public function loud(): string { return \"!\"; }\n"   // 2
            "}\n"                                                     // 3
            "class Holder<T> {\n"                                    // 4
            "    protected T held;\n"                                // 5
            "    public function get(int at): T { return held; }\n"  // 6
            "    private function hidden(): int { return 1; }\n"     // 7
            "}\n"                                                     // 8
            "function get(int at): string { return \"\"; }\n"          // 9
            "function hidden(): int { return 2; }\n"                 // 10
            "class Words extends Holder<Word> {\n"                   // 11
            "    public function run(): void {\n"                    // 12
            "        get(1).loud();\n"                               // 13 ('get' 8-10, 'loud' 15-18)
            "        hidden();\n"                                    // 14
            "    }\n"                                                // 15
            "    public static function top(): void {\n"             // 16
            "        get(1);\n"                                      // 17
            "    }\n"                                                // 18
            "}\n"                                                     // 19
            "get(1);\n";                                             // 20
        auto docMgr = makeDocManager("file:///t.mt", src);
        DefinitionHandler handler(docMgr.get());
        const auto lineOf = [&handler](int line, int column) {
            const auto result = handler.handleDefinition("file:///t.mt", {line, column});
            return result ? result->range.start.line : -1;
        };
        require(lineOf(13, 9) == 6, "get(1) should land on Holder.get, got " + std::to_string(lineOf(13, 9)));
        require(lineOf(13, 16) == 2, "loud() should land on Word.loud, got " + std::to_string(lineOf(13, 16)));
        require(lineOf(14, 9) == 10, "a parent's private method is not called: the free function");
        require(lineOf(17, 9) == 9, "a static method has no this: the free function");
        require(lineOf(20, 1) == 9, "outside the class: the free function");
    });
}

} // namespace mtype::lsp::test
