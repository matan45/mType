#include "HoverHandlerTestSuite.hpp"
#include "../src/handlers/HoverHandler.hpp"
#include "../src/DocumentManager.hpp"
#include "TestFixtures.hpp"

namespace mtype::lsp::test {

void HoverHandlerTestSuite::registerTests(LspTestHarness& harness) {

    // HoverHandler precedence: typeInfo from environment > keyword > type > builtin > nullopt
    // Returns nullopt if doc is null or word is empty.

    harness.addTest("hover on keyword 'class' returns description", []() {
        auto docMgr = makeDocManager("file:///test.mt", "class Foo {}\n");
        HoverHandler handler(docMgr.get());
        // "class" is at position (0, 0-4), hover at (0, 2) extracts "class"
        auto result = handler.handleHover("file:///test.mt", {0, 2});
        // The word "class" may be extracted as the keyword, or
        // getWordAtPosition may return "class" which then hits the keyword map.
        // However, if the environment resolves typeInfo for "class" first,
        // that takes precedence. Either way, we should get a result.
        require(result.has_value(), "expected hover result for keyword 'class'");
        require(result->contents.find("class") != std::string::npos,
            "hover contents should mention 'class'");
    });

    harness.addTest("hover on type 'int' returns type description", []() {
        auto docMgr = makeDocManager("file:///test.mt", "let x: int = 5;\n");
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///test.mt", {0, 8});
        require(result.has_value(), "expected hover result for type 'int'");
        require(result->contents.find("int") != std::string::npos,
            "hover for 'int' should mention int");
    });

    harness.addTest("MYT-699 hover on int, delay and blockOn", []() {
        auto docMgr = makeDocManager("file:///test.mt", "int x = 5;\nblockOn(delay(1));\n");
        HoverHandler handler(docMgr.get());
        const auto requireHover = [&](Position at, const std::string& expected) {
            const auto result = handler.handleHover("file:///test.mt", at);
            require(result && result->contents.find(expected) != std::string::npos,
                    "expected '" + expected + "', got: " + (result ? result->contents : "nothing"));
        };
        requireHover({0, 1}, "64-bit signed integer");
        requireHover({1, 2}, "function <T> blockOn(Promise<T> promise): T");
        requireHover({1, 10}, "function delay(int ms): Promise<void>");
    });

    harness.addTest("hover on builtin 'print' returns signature", []() {
        auto docMgr = makeDocManager("file:///test.mt", "print(42);\n");
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///test.mt", {0, 2});
        require(result.has_value(), "expected hover result for builtin 'print'");
        require(result->contents.find("print") != std::string::npos,
            "hover for 'print' should mention print");
    });

    harness.addTest("hover on unknown URI returns nullopt", []() {
        auto docMgr = makeDocManager("file:///test.mt", "let x: int = 5;\n");
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///nonexistent.mt", {0, 0});
        require(!result.has_value(), "expected nullopt for unknown URI");
    });

    harness.addTest("hover returns nullopt when word is empty", []() {
        DocumentManager docMgr;
        docMgr.openDocument("file:///test.mt", "   \n", 1);
        HoverHandler handler(&docMgr);
        // All whitespace — getWordAtPosition returns empty
        auto result = handler.handleHover("file:///test.mt", {0, 1});
        require(!result.has_value(), "expected nullopt on whitespace");
    });

    harness.addTest("hover contents are non-empty for known symbols", []() {
        auto docMgr = makeDocManager("file:///test.mt", "return;\n");
        HoverHandler handler(docMgr.get());
        // "return" is in the keyword map
        auto result = handler.handleHover("file:///test.mt", {0, 3});
        require(result.has_value(), "expected hover for keyword 'return'");
        require(!result->contents.empty(), "hover contents should not be empty");
    });

    // MYT-357 — rich hover signatures for user-declared symbols.

    harness.addTest("hover on function call shows full signature with params and return type", []() {
        const std::string src =
            "function add(int a, int b): int { return a + b; }\n"
            "add(1, 2);\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        // "add" call site at line 1 col 0-2; hover at (1, 1).
        auto result = handler.handleHover("file:///t.mt", {1, 1});
        require(result.has_value(), "expected hover for function 'add'");
        require(result->contents.find("function add(int a, int b)") != std::string::npos,
            "hover should contain full parameter list 'function add(int a, int b)'");
        require(result->contents.find(": int") != std::string::npos,
            "hover should mention return type ': int'");
        require(result->contents.find("```mtype") != std::string::npos,
            "hover should be wrapped in mtype code fence");
    });

    harness.addTest("hover on instance method resolves obj.method to class signature", []() {
        const std::string src =
            "class Foo {\n"
            "    public constructor() {}\n"
            "    public function bar(string s): void {}\n"
            "}\n"
            "Foo f = new Foo();\n"
            "f.bar(\"hi\");\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        // "bar" inside `f.bar("hi");` at line 5 cols 2-4; hover at (5, 3).
        auto result = handler.handleHover("file:///t.mt", {5, 3});
        require(result.has_value(), "expected hover for method 'bar'");
        require(result->contents.find("Foo::bar(string s)") != std::string::npos,
            "hover should resolve receiver to 'Foo::bar(string s)'");
        require(result->contents.find("void") != std::string::npos,
            "hover should mention return type 'void'");
    });

    harness.addTest("MYT-723 hover on Object's method behind an interface", []() {
        const std::string src =
            "interface Shape {\n"
            "    function area(): float;\n"
            "}\n"
            "function f(Shape s): string {\n"
            "    return s.toString();\n"
            "}\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///t.mt", {4, 15});
        require(result.has_value() && result->contents.find("Object::toString()") != std::string::npos,
            "s.toString() should resolve to Object::toString()");
    });

    harness.addTest("hover on static method Class::method shows static signature", []() {
        const std::string src =
            "class MyCls {\n"
            "    public static function ping(int n): int { return n; }\n"
            "}\n"
            "MyCls::ping(7);\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        // "ping" in line 3 at cols 7-10; hover at (3, 8).
        auto result = handler.handleHover("file:///t.mt", {3, 8});
        require(result.has_value(), "expected hover for static method 'ping'");
        require(result->contents.find("static") != std::string::npos,
            "hover should mark method as static");
        require(result->contents.find("MyCls::ping(int n)") != std::string::npos,
            "hover should resolve to 'MyCls::ping(int n)'");
    });

    harness.addTest("hover on constructor in new-expression shows constructor signature", []() {
        const std::string src =
            "class Bar {\n"
            "    public constructor(int x) {}\n"
            "}\n"
            "Bar b = new Bar(5);\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        // 'Bar' after 'new ' on line 3 at cols 12-14; hover at (3, 13).
        auto result = handler.handleHover("file:///t.mt", {3, 13});
        require(result.has_value(), "expected hover for constructor 'Bar'");
        require(result->contents.find("Bar(int x)") != std::string::npos,
            "hover should show constructor 'Bar(int x)'");
        require(result->contents.find("function") == std::string::npos,
            "constructor hover should not contain the word 'function'");
    });

    harness.addTest("hover on class name shows full class summary", []() {
        const std::string src =
            "class Box {\n"
            "    public int v;\n"
            "    public function get(): int { return v; }\n"
            "}\n"
            "Box b = new Box();\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        // First 'Box' on line 4 (not after `new`) cols 0-2; hover at (4, 1).
        auto result = handler.handleHover("file:///t.mt", {4, 1});
        require(result.has_value(), "expected hover for class 'Box'");
        require(result->contents.find("class Box") != std::string::npos,
            "hover should contain header 'class Box'");
        require(result->contents.find("v: int") != std::string::npos,
            "hover should list instance field 'v: int'");
        require(result->contents.find("Box::get()") != std::string::npos,
            "hover should list method 'Box::get()'");
    });

    harness.addTest("hover on interface name shows interface summary with method signatures", []() {
        const std::string src =
            "interface Comparable {\n"
            "    function compareTo(int other): int;\n"
            "}\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        // 'Comparable' on line 0 at cols 10-19; hover at (0, 15).
        auto result = handler.handleHover("file:///t.mt", {0, 15});
        require(result.has_value(), "expected hover for interface 'Comparable'");
        require(result->contents.find("interface Comparable") != std::string::npos,
            "hover should contain 'interface Comparable'");
        require(result->contents.find("compareTo") != std::string::npos,
            "hover should list abstract method 'compareTo'");
    });

    harness.addTest("hover on overloaded function lists all overloads", []() {
        const std::string src =
            "function ovr(int x): int { return x; }\n"
            "function ovr(string s): int { return 0; }\n"
            "ovr(42);\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        // 'ovr' call on line 2 at cols 0-2; hover at (2, 1).
        auto result = handler.handleHover("file:///t.mt", {2, 1});
        require(result.has_value(), "expected hover for overloaded function 'ovr'");
        require(result->contents.find("function ovr(int x)") != std::string::npos,
            "hover should list int overload");
        require(result->contents.find("function ovr(string s)") != std::string::npos,
            "hover should list string overload");
    });

    harness.addTest("hover on unknown identifier returns nullopt", []() {
        const std::string src =
            "function known(): int { return 0; }\n"
            "// nonExistentThing here\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        // 'nonExistentThing' is inside a comment; not in any registry, not a
        // keyword/type/builtin. extractWordAtPosition still returns it.
        auto result = handler.handleHover("file:///t.mt", {1, 10});
        require(!result.has_value(),
            "expected nullopt for identifier not in environment or fallback maps");
    });

    // MYT-357 — regression: SymbolRegistrationVisitor lost class names on
    // method parameters and return types, so hover rendered them as "void buf"
    // and ": object". Verify class names round-trip end-to-end.

    harness.addTest("hover renders class name for object-typed method parameter", []() {
        const std::string src =
            "class SoundBuffer {\n"
            "    public constructor() {}\n"
            "}\n"
            "class Sounds {\n"
            "    public static function create(SoundBuffer buf): void {}\n"
            "}\n"
            "Sounds::create(new SoundBuffer());\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        // 'create' on line 6 (`Sounds::create(...)`) cols 8-13; hover at (6, 10).
        auto result = handler.handleHover("file:///t.mt", {6, 10});
        require(result.has_value(), "expected hover for 'create'");
        require(result->contents.find("SoundBuffer buf") != std::string::npos,
            "param type should render as 'SoundBuffer buf', not 'void buf'");
        require(result->contents.find("void buf") == std::string::npos,
            "param type must not collapse to 'void'");
    });

    harness.addTest("hover renders class name for object-typed method return", []() {
        const std::string src =
            "class Sound {\n"
            "    public constructor() {}\n"
            "}\n"
            "class Factory {\n"
            "    public static function make(): Sound { return new Sound(); }\n"
            "}\n"
            "Factory::make();\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        // 'make' on line 6 (`Factory::make();`) cols 9-12; hover at (6, 10).
        auto result = handler.handleHover("file:///t.mt", {6, 10});
        require(result.has_value(), "expected hover for 'make'");
        require(result->contents.find(": Sound") != std::string::npos,
            "return type should render as ': Sound', not ': object'");
        require(result->contents.find(": object") == std::string::npos,
            "return type must not collapse to 'object'");
    });

    harness.addTest("hover renders class name for object-typed function return", []() {
        const std::string src =
            "class Widget {\n"
            "    public constructor() {}\n"
            "}\n"
            "function build(): Widget { return new Widget(); }\n"
            "build();\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        // 'build' call on line 4 (`build();`) cols 0-4; hover at (4, 2).
        auto result = handler.handleHover("file:///t.mt", {4, 2});
        require(result.has_value(), "expected hover for 'build'");
        require(result->contents.find(": Widget") != std::string::npos,
            "function return type should render as ': Widget'");
        require(result->contents.find(": object") == std::string::npos,
            "function return type must not collapse to 'object'");
    });

    harness.addTest("hover resolves Class::field.method() chain via static field type", []() {
        const std::string src =
            "class Helper {\n"
            "    public constructor() {}\n"
            "    public function ping(): void {}\n"
            "}\n"
            "class App {\n"
            "    public static Helper h = new Helper();\n"
            "}\n"
            "App::h.ping();\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        // 'ping' on line 7 (`App::h.ping();`) cols 7-10; hover at (7, 8).
        auto result = handler.handleHover("file:///t.mt", {7, 8});
        require(result.has_value(), "expected hover for 'ping' via Class::field.method()");
        require(result->contents.find("Helper::ping()") != std::string::npos,
            "method should resolve via static field's class to 'Helper::ping()'");
    });

    // MYT-359 — hover must render the right Owner::method signature for each
    // chained-receiver shape. All five tests below converge on the same
    // `Foo::play()` / `Inner::play()` rendering so a failure isolates which
    // resolver dispatch arm broke.

    harness.addTest("MYT-359 hover renders Inner::play() for obj.field.method() chain", []() {
        const std::string src =
            "class Inner {\n"
            "    public function play(): void {}\n"
            "}\n"
            "class Outer {\n"
            "    public Inner inner;\n"
            "    public constructor() {}\n"
            "}\n"
            "Outer o = new Outer();\n"
            "o.inner.play();\n";                                 // line 8: play at 8-11
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());

        auto result = handler.handleHover("file:///t.mt", {8, 9});
        require(result.has_value(), "expected hover for obj.field.method() chain");
        require(result->contents.find("Inner::play()") != std::string::npos,
            "hover should render 'Inner::play()' for o.inner.play()");
    });

    harness.addTest("MYT-359 hover renders Foo::play() for getFoo().method() chain", []() {
        const std::string src =
            "class Foo {\n"
            "    public function play(): void {}\n"
            "}\n"
            "function getFoo(): Foo { return new Foo(); }\n"
            "getFoo().play();\n";                                // line 4: play at 10-13
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());

        auto result = handler.handleHover("file:///t.mt", {4, 11});
        require(result.has_value(), "expected hover for getFoo().play()");
        require(result->contents.find("Foo::play()") != std::string::npos,
            "hover should render 'Foo::play()' for getFoo().play()");
    });

    harness.addTest("MYT-359 hover renders Foo::play() for arr[0].method() subscript chain", []() {
        const std::string src =
            "class Foo {\n"
            "    public function play(): void {}\n"
            "}\n"
            "Foo[] arr = new Foo[3];\n"
            "arr[0].play();\n";                                  // line 4: play at 7-10
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());

        auto result = handler.handleHover("file:///t.mt", {4, 8});
        require(result.has_value(), "expected hover for arr[0].play()");
        require(result->contents.find("Foo::play()") != std::string::npos,
            "hover should render 'Foo::play()' for arr[0].play()");
    });

    harness.addTest("MYT-359 hover renders Inner::play() for Class::field.field.method() static chain", []() {
        const std::string src =
            "class Inner {\n"
            "    public function play(): void {}\n"
            "}\n"
            "class Outer {\n"
            "    public Inner inner;\n"
            "    public constructor() {}\n"
            "}\n"
            "class App {\n"
            "    public static Outer outer = new Outer();\n"
            "}\n"
            "App::outer.inner.play();\n";                        // line 10: play at 17-20
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());

        auto result = handler.handleHover("file:///t.mt", {10, 18});
        require(result.has_value(), "expected hover for Class::field.field.method() chain");
        require(result->contents.find("Inner::play()") != std::string::npos,
            "hover should render 'Inner::play()' for App::outer.inner.play()");
    });

    harness.addTest("MYT-359 hover renders Foo::play() for (cond ? a : b).method() ternary receiver", []() {
        const std::string src =
            "class Foo {\n"
            "    public function play(): void {}\n"
            "}\n"
            "Foo a = new Foo();\n"
            "Foo b = new Foo();\n"
            "(true ? a : b).play();\n";                          // line 5: play at 15-18
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());

        auto result = handler.handleHover("file:///t.mt", {5, 16});
        require(result.has_value(), "expected hover for (cond ? a : b).play()");
        require(result->contents.find("Foo::play()") != std::string::npos,
            "hover should render 'Foo::play()' for ternary receiver");
    });

    // MYT-362 — hover on chained interface-method calls. Hover on the first
    // hop (.withName) already worked via getTypeInfo's interface fallback;
    // hover on subsequent hops (.withAge, .build) failed because
    // ReceiverTypeResolver bailed when an interface return type recursed in.
    harness.addTest("MYT-362 hover on chained interface-method call (.withAge after .withName)", []() {
        const std::string src =
            "interface Builder {\n"                                              // 0
            "    function withName(string n): Builder;\n"                         // 1
            "    function withAge(int a): Builder;\n"                             // 2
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
        HoverHandler handler(docMgr.get());

        // .withAge cursor at col 30 (middle of "withAge"). Receiver of
        // .withAge is .withName(...) which returns interface Builder.
        auto result = handler.handleHover("file:///t.mt", {13, 30});
        require(result.has_value(), "expected hover for chained .withAge() through interface receiver");
        require(result->contents.find("withAge") != std::string::npos,
            "hover should mention withAge");
    });

    harness.addTest("MYT-362 hover on chained interface-method call (.build after .withAge)", []() {
        const std::string src =
            "interface Builder {\n"                                              // 0
            "    function withName(string n): Builder;\n"                         // 1
            "    function withAge(int a): Builder;\n"                             // 2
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
        HoverHandler handler(docMgr.get());

        // .build cursor at col 40. Two interface hops from the receiver.
        auto result = handler.handleHover("file:///t.mt", {13, 40});
        require(result.has_value(), "expected hover for chained .build() through two interface hops");
        require(result->contents.find("build") != std::string::npos,
            "hover should mention build");
    });

    // =================================================================
    // MYT-425 — hover resolves members through TypeHierarchy: inherited,
    // extended-interface and implicit-Object methods, and receivers typed
    // through an inherited field or an inherited generic return.
    // =================================================================

    harness.addTest("MYT-425 hover on an inherited method shows the parent signature", []() {
        const std::string src =
            "class Animal {\n"                                  // 0
            "    public function speak(): void {}\n"            // 1
            "}\n"                                               // 2
            "class Dog extends Animal {\n"                      // 3
            "}\n"                                               // 4
            "Dog d = new Dog();\n"                              // 5
            "d.speak();\n";                                     // 6
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///t.mt", {6, 3});
        require(result.has_value(), "expected hover for inherited speak()");
        require(result->contents.find("Animal::speak()") != std::string::npos,
            "hover should render the declaring class Animal");
    });

    harness.addTest("MYT-425 hover on an extended-interface method", []() {
        const std::string src =
            "interface Named {\n"                                       // 0
            "    function name(): string;\n"                            // 1
            "}\n"                                                       // 2
            "interface Shape extends Named {\n"                         // 3
            "    function area(): int;\n"                               // 4
            "}\n"                                                       // 5
            "class Sq implements Shape {\n"                             // 6
            "    public function name(): string { return \"s\"; }\n"    // 7
            "    public function area(): int { return 1; }\n"           // 8
            "}\n"                                                       // 9
            "Shape s = new Sq();\n"                                     // 10
            "s.name();\n";                                              // 11
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///t.mt", {11, 3});
        require(result.has_value(), "expected hover for name() via Shape");
        require(result->contents.find("Named::name()") != std::string::npos,
            "hover should walk Shape's extends graph to Named");
    });

    harness.addTest("MYT-425 hover through an inherited field receiver", []() {
        const std::string src =
            "class Engine {\n"                                  // 0
            "    public function start(): void {}\n"            // 1
            "}\n"                                               // 2
            "class Vehicle {\n"                                 // 3
            "    public Engine engine;\n"                       // 4
            "}\n"                                               // 5
            "class Car extends Vehicle {\n"                     // 6
            "}\n"                                               // 7
            "Car c = new Car();\n"                              // 8
            "c.engine.start();\n";                              // 9
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        // "start" spans cols 9-13 on line 9.
        auto result = handler.handleHover("file:///t.mt", {9, 10});
        require(result.has_value(), "expected hover for start() via inherited field");
        require(result->contents.find("Engine::start()") != std::string::npos,
            "c.engine should resolve through Vehicle.engine to Engine");
    });

    harness.addTest("MYT-425 hover through an inherited generic return", []() {
        const std::string src =
            "class Apple {\n"                                   // 0
            "    public function crunch(): void {}\n"           // 1
            "}\n"                                               // 2
            "class Box<T> {\n"                                  // 3
            "    public function get(): T { return null; }\n"   // 4
            "}\n"                                               // 5
            "class AppleBox extends Box<Apple> {\n"             // 6
            "}\n"                                               // 7
            "AppleBox ab = new AppleBox();\n"                   // 8
            "ab.get().crunch();\n";                             // 9
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        // "crunch" spans cols 9-14 on line 9.
        auto result = handler.handleHover("file:///t.mt", {9, 11});
        require(result.has_value(), "expected hover for crunch()");
        require(result->contents.find("Apple::crunch()") != std::string::npos,
            "ab.get() should resolve T to Apple through extends Box<Apple>");
    });

    harness.addTest("MYT-425 hover on an implicit Object method", []() {
        const std::string src =
            "class Plain {\n"                                   // 0
            "}\n"                                               // 1
            "Plain p = new Plain();\n"                          // 2
            "p.toString();\n";                                  // 3
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///t.mt", {3, 4});
        require(result.has_value(), "expected hover for toString()");
        require(result->contents.find("Object::toString() : string") != std::string::npos,
            "hover should render Object::toString() : string");
    });

    // =================================================================
    // MYT-496 — hover renders the SUBSTITUTED member (receiver generics
    // and `extends` bindings), and covers field reads and `super.m()`.
    // =================================================================

    harness.addTest("MYT-533 hover on a T receiver's method shows the bound's", []() {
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
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///t.mt", {6, 15});
        require(result.has_value(), "expected hover for item.crunch");
        require(result->contents.find("Fruit::crunch(") != std::string::npos,
            "hover should show Fruit's crunch, got: " + result->contents);
    });

    harness.addTest("MYT-496 hover on an inherited generic method shows substituted types", []() {
        const std::string src =
            "class Box<T> {\n"                                  // 0
            "    public function put(T v): T { return v; }\n"   // 1
            "}\n"                                               // 2
            "class IntBox extends Box<Int> {\n"                 // 3
            "}\n"                                               // 4
            "IntBox ib = new IntBox();\n"                       // 5
            "ib.put(1);\n";                                     // 6
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///t.mt", {6, 4});
        require(result.has_value(), "expected hover for inherited put()");
        require(result->contents.find("Box::put(Int v) : Int") != std::string::npos,
            "hover should match the completion detail (T -> Int), got: " + result->contents);
        require(result->contents.find("T v") == std::string::npos, "no raw T in the hover");
    });

    harness.addTest("MYT-496 hover on a Box<Int> local's method substitutes T", []() {
        const std::string src =
            "class Box<T> {\n"                                  // 0
            "    public function put(T v): T { return v; }\n"   // 1
            "}\n"                                               // 2
            "Box<Int> b = new Box<Int>();\n"                    // 3
            "b.put(1);\n";                                      // 4
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///t.mt", {4, 3});
        require(result.has_value(), "expected hover for put()");
        require(result->contents.find("public Box::put(Int v) : Int") != std::string::npos,
            "the receiver's own Box<Int> should bind T, got: " + result->contents);
    });

    harness.addTest("MYT-496 hover on an own field", []() {
        const std::string src =
            "class Engine {\n"                                  // 0
            "}\n"                                               // 1
            "class Car {\n"                                     // 2
            "    public Engine engine;\n"                       // 3
            "}\n"                                               // 4
            "Car c = new Car();\n"                              // 5
            "Engine e = c.engine;\n";                           // 6
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///t.mt", {6, 14});
        require(result.has_value(), "expected hover for c.engine");
        require(result->contents.find("public Car::engine : Engine") != std::string::npos,
            "got: " + result->contents);
    });

    harness.addTest("MYT-496 hover on an inherited field names the declaring class", []() {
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
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///t.mt", {8, 14});
        require(result.has_value(), "expected hover for inherited c.engine");
        require(result->contents.find("public Vehicle::engine : Engine") != std::string::npos,
            "got: " + result->contents);
    });

    harness.addTest("MYT-496 hover on an inherited generic field substitutes T", []() {
        const std::string src =
            "class Box<T> {\n"                                  // 0
            "    public T value;\n"                             // 1
            "}\n"                                               // 2
            "class IntBox extends Box<Int> {\n"                 // 3
            "}\n"                                               // 4
            "IntBox ib = new IntBox();\n"                       // 5
            "Int v = ib.value;\n";                              // 6
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///t.mt", {6, 12});
        require(result.has_value(), "expected hover for ib.value");
        require(result->contents.find("Box::value : Int") != std::string::npos,
            "got: " + result->contents);
    });

    harness.addTest("MYT-496 hover on super.method() with a generic parent", []() {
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
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///t.mt", {5, 15});
        require(result.has_value(), "expected hover for super.get()");
        require(result->contents.find("Box::get() : Int") != std::string::npos,
            "super keeps Box<Int>, so T is Int, got: " + result->contents);
    });

    harness.addTest("MYT-496 hover on an unresolved super call shows no free function", []() {
        const std::string src =
            "function helper(): void {}\n"                      // 0
            "class Plain {\n"                                   // 1
            "    public function probe(): void {\n"             // 2
            "        super.helper();\n"                         // 3
            "    }\n"                                           // 4
            "}\n";                                              // 5
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///t.mt", {3, 16});
        require(!result || result->contents.find("function helper") == std::string::npos,
            "super.helper() must not show the unrelated free function helper()");
    });

    harness.addTest("MYT-496 hover on an array's length", []() {
        const std::string src =
            "class Foo {\n"                                     // 0
            "}\n"                                               // 1
            "Foo[] fs = new Foo[2];\n"                          // 2
            "int n = fs.length;\n";                             // 3
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///t.mt", {3, 12});
        require(result.has_value(), "expected hover for fs.length");
        require(result->contents.find("Array::length : int") != std::string::npos,
            "got: " + result->contents);
    });

    harness.addTest("MYT-496 hover on a Class::staticField", []() {
        const std::string src =
            "class App {\n"                                     // 0
            "    public static int count;\n"                    // 1
            "}\n"                                               // 2
            "int n = App::count;\n";                            // 3
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///t.mt", {3, 14});
        require(result.has_value(), "expected hover for App::count");
        require(result->contents.find("public static App::count : int") != std::string::npos,
            "got: " + result->contents);
    });

    // === MYT-497: field writes, super.field, bare fields ===

    harness.addTest("MYT-497 hover on the member of an own field write", []() {
        const std::string src =
            "class Engine {\n"                                  // 0
            "}\n"                                               // 1
            "class Car {\n"                                     // 2
            "    public Engine engine;\n"                       // 3
            "}\n"                                               // 4
            "Car c = new Car();\n"                              // 5
            "c.engine = new Engine();\n";                       // 6 ('engine' 2-7)
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///t.mt", {6, 4});
        require(result.has_value(), "expected hover for c.engine = ...");
        require(result->contents.find("public Car::engine : Engine") != std::string::npos,
            "got: " + result->contents);
    });

    harness.addTest("MYT-497 hover on the member of an inherited field write", []() {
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
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///t.mt", {8, 4});
        require(result.has_value(), "expected hover for s.engine = ...");
        require(result->contents.find("public Car::engine : Engine") != std::string::npos,
            "got: " + result->contents);
    });

    harness.addTest("MYT-497 hover on a generic field write substitutes T", []() {
        const std::string src =
            "class Box<T> {\n"                                  // 0
            "    public T value;\n"                             // 1
            "}\n"                                               // 2
            "class IntBox extends Box<Int> {\n"                 // 3
            "}\n"                                               // 4
            "IntBox ib = new IntBox();\n"                       // 5
            "ib.value = null;\n";                               // 6 ('value' 3-7)
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///t.mt", {6, 5});
        require(result.has_value(), "expected hover for ib.value = null");
        require(result->contents.find("Box::value : Int") != std::string::npos,
            "got: " + result->contents);
    });

    harness.addTest("MYT-497 hover on super.field with a generic parent", []() {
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
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///t.mt", {5, 23});
        require(result.has_value(), "expected hover for super.value");
        require(result->contents.find("protected Box::value : Int") != std::string::npos,
            "super keeps Box<Int>, so T is Int, got: " + result->contents);
    });

    harness.addTest("MYT-497 hover on a bare inherited field and through it", []() {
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
        HoverHandler handler(docMgr.get());
        auto field = handler.handleHover("file:///t.mt", {8, 10});
        require(field.has_value(), "expected hover for the bare engine");
        require(field->contents.find("protected Holder::engine : Engine") != std::string::npos,
            "the bare engine is Holder<Engine>'s field, got: " + field->contents);
        auto method = handler.handleHover("file:///t.mt", {8, 16});
        require(method.has_value(), "expected hover for start() through the bare engine");
        require(method->contents.find("Engine::start(int power)") != std::string::npos,
            "got: " + method->contents);
    });

    harness.addTest("MYT-497 a local of the same name keeps the field hover away", []() {
        const std::string src =
            "class Engine {\n"                                  // 0
            "    public function start(int power): void {}\n"   // 1
            "}\n"                                               // 2
            "class Car {\n"                                     // 3
            "    protected Engine engine;\n"                    // 4
            "    public function go(): void {\n"                // 5
            "        Engine engine = new Engine();\n"           // 6
            "        engine.start(1);\n"                        // 7 ('engine' 8-13)
            "    }\n"                                           // 8
            "}\n";                                              // 9
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///t.mt", {7, 10});
        require(!result.has_value() || result->contents.find("Car::engine") == std::string::npos,
            "the local engine shadows the field, got: " + (result ? result->contents : std::string()));
    });

    // MYT-429 — the signature lines are pinned byte for byte: signature help
    // labels reuse these formatters (analysis/SignatureLabel), so a change to
    // either must be a deliberate one.

    harness.addTest("MYT-429 function overload hover text is exact", []() {
        const std::string src =
            "function ovr(int x): int { return x; }\n"
            "function ovr(int x, string s): int { return x; }\n"
            "ovr(1);\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///t.mt", {2, 1});
        require(result.has_value(), "expected hover for ovr");
        require(result->contents ==
                    "```mtype\nfunction ovr(int x) : int\nfunction ovr(int x, string s) : int\n```",
            "got: " + result->contents);
    });

    harness.addTest("MYT-429 constructor hover text is exact", []() {
        const std::string src =
            "class Bar {\n"
            "    public constructor(int x, string label) {}\n"
            "}\n"
            "Bar b = new Bar(5, \"a\");\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///t.mt", {3, 13});
        require(result.has_value(), "expected hover for new Bar");
        require(result->contents == "```mtype\npublic Bar(int x, string label)\n```",
            "got: " + result->contents);
    });

    harness.addTest("MYT-429 instance and static method hover text is exact", []() {
        const std::string src =
            "class Foo {\n"
            "    public constructor() {}\n"
            "    public function bar(string s, int n): void {}\n"
            "    public static function ping(int n): int { return n; }\n"
            "}\n"
            "Foo f = new Foo();\n"
            "f.bar(\"hi\", 1);\n"
            "Foo::ping(7);\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        auto method = handler.handleHover("file:///t.mt", {6, 3});
        require(method.has_value(), "expected hover for bar");
        require(method->contents == "```mtype\npublic Foo::bar(string s, int n) : void\n```",
            "got: " + method->contents);
        auto ping = handler.handleHover("file:///t.mt", {7, 7});
        require(ping.has_value(), "expected hover for ping");
        require(ping->contents == "```mtype\npublic static Foo::ping(int n) : int\n```",
            "got: " + ping->contents);
    });

    harness.addTest("MYT-718 hover on a bare call of an inherited method", []() {
        const std::string src =
            "class Base {\n"
            "    public function step(int by): int { return by; }\n"
            "}\n"
            "class Child extends Base {\n"
            "    public function run(): int { return step(2); }\n"
            "}\n";
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        auto result = handler.handleHover("file:///t.mt", {4, 42});
        require(result.has_value(), "expected hover for step");
        require(result->contents == "```mtype\npublic Base::step(int by) : int\n```", "got: " + result->contents);
    });

    harness.addTest("MYT-749 hover through an array whose elements may be null", []() {
        const std::string src =
            "class Foo {\n"
            "    public static function pick(Foo?[] all, Foo[]?[] rows): Foo?[] { return all; }\n"
            "    public function play(): void {}\n"
            "}\n"
            "Foo?[] arr = new Foo?[3];\n"
            "arr[0]?.play();\n"             // play at 8
            "Foo::pick(arr, [arr])[1]?.play();\n";  // pick at 5, play at 27
        auto docMgr = makeDocManager("file:///t.mt", src);
        HoverHandler handler(docMgr.get());
        const auto requireHover = [&](Position at, const std::string& expected) {
            auto result = handler.handleHover("file:///t.mt", at);
            require(result.has_value(), "expected hover: " + expected);
            require(result->contents == "```mtype\n" + expected + "\n```", "got: " + result->contents);
        };
        requireHover({5, 9}, "public Foo::play() : void");
        requireHover({6, 6}, "public static Foo::pick(Foo?[] all, Foo[]?[] rows) : Foo?[]");
        requireHover({6, 28}, "public Foo::play() : void");
    });
}

} // namespace mtype::lsp::test
