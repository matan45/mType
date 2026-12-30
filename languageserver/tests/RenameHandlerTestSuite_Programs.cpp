#include "RenameHandlerTestSuite.hpp"
#include "MarkedPlaces.hpp"

#include <chrono>
#include <future>
#include <string>
#include <thread>
#include <vector>

namespace mtype::lsp::test {

namespace {

const std::string kDogFile =
    "class Dog {\n"
    "    public int age/*field*/ = 1;\n"
    "    public constructor() {}\n"
    "    public function bark/*method*/(): int { return this.age/*field*/; }\n"
    "}\n"
    "function makeDog(): Dog { return new Dog(); }\n";

void requireRenamed(const Files& files, const std::string& name) { requireByMeaning(files, name, true); }

// The error of a rename from the one place marked `/*at*/`.
std::string refusal(const Files& files, const std::string& name) {
    const Place place = markedPlaces(files, name).at("at").front();
    NavigationFixture f;
    for (const auto& [file, text] : files) f.write(file, text);
    const std::string uri = f.open(place.file);
    const auto result = RenameHandler(&f.docMgr, f.index).rename(uri, place.at, "renamed");
    require(!result.ok && result.edit.changes.empty(), "the rename of '" + name + "' must be refused");
    return result.error;
}

// A rename from the place marked `/*at*/` edits exactly the `expected` ones.
void requireRenamedAt(const Files& files, const std::string& name, const std::vector<std::string>& expected) {
    const Place place = markedPlaces(files, name).at("at").front();
    NavigationFixture f;
    for (const auto& [file, text] : files) f.write(file, text);
    requireSameSet(found(f, f.open(place.file), place.at, true), expected, name);
}

void requireRefused(const Files& files, const std::string& name, const std::vector<std::string>& reasons) {
    const std::string error = refusal(files, name);
    for (const auto& reason : reasons) {
        require(error.find(reason) != std::string::npos, "expected '" + reason + "', got: " + error);
    }
}

void registerProgramTests(LspTestHarness& harness) {
    // Two programs with an interface of the same name each.
    harness.addTest("MYT-756 a rename keeps to the programs with the declaration", []() {
        requireRenamed({
            {"a.mt", "interface Animal { function speak/*a*/(): int; }\n"
                     "class Dog implements Animal { @Override public function speak/*a*/(): int { return 1; } }\n"
                     "print(new Dog().speak/*a*/());\n"},
            {"b.mt", "interface Animal { function speak/*b*/(): int; }\n"
                     "class Cat implements Animal { @Override public function speak/*b*/(): int { return 2; } }\n"
                     "Animal pet = new Cat();\nprint(pet.speak/*b*/());\n"},
        }, "speak");
        requireRenamed({
            {"a.mt", "class Node/*a*/ { public int next = 1; }\nprint(new Node/*a*/().next);\n"},
            {"b.mt", "class Node/*b*/ { public int next = 2; }\nprint(new Node/*b*/().next);\n"},
            {"useB.mt", "import { Node/*b*/ } from \"./b.mt\";\nNode/*b*/ n = new Node/*b*/();\n"},
        }, "Node");
    });

    // Each kind of use that main.mt makes possible for use.mt, which imports nothing.
    harness.addTest("MYT-756 a rename reaches the files that a program brings together", []() {
        const Files files = {
            {"Dog.mt", kDogFile + "int limit/*variable*/ = 5;\n"},
            {"use.mt", "function use(): int {\n"
                       "    int sum = makeDog().bark/*method*/() + makeDog().age/*field*/;\n"
                       "    return sum + limit/*variable*/;\n"
                       "}\n"},
            {"main.mt", "import * from \"./Dog.mt\";\nimport * from \"./use.mt\";\nprint(use());\n"},
        };
        for (const std::string name : {"bark", "age", "limit"}) requireRenamed(files, name);
    });

    harness.addTest("MYT-756 a rename tells an inherited member of a class that a file does not import", []() {
        requireRenamed({
            {"Base.mt", "class Base {\n"
                        "    protected int count/*base*/ = 1;\n"
                        "    public function step(): int { return count/*base*/; }\n"
                        "}\n"},
            {"Child.mt", "class Child extends Base {\n"
                         "    public function twice(): int { return count/*base*/ * 2; }\n"
                         "}\n"
                         "function f(int count/*param*/): int { return count/*param*/; }\n"},
            {"main.mt", "import * from \"./Base.mt\";\nimport * from \"./Child.mt\";\nprint(new Child().twice());\n"},
        }, "count");
    });

    harness.addTest("MYT-756 a rename is refused where two declarations may be meant", []() {
        requireRefused({
            {"a.mt", "function show/*at*/(int n): int { return n; }\n"},
            {"b.mt", "function show(string s): int { return 1; }\n"},
            {"main.mt", "import * from \"./a.mt\";\nimport * from \"./b.mt\";\nprint(show(1) + show(\"x\"));\n"},
        }, "show", {"also declared in", "b.mt", "a.mt:1"});
        // set() writes the variable of config.mt only if a program imports that first.
        requireRefused({
            {"config.mt", "int limit/*at*/ = 5;\n"},
            {"set.mt", "function set(): void { limit = 7; }\n"},
            {"main.mt", "import * from \"./config.mt\";\nimport * from \"./set.mt\";\nset();\n"},
        }, "limit", {"it is not known whether it is meant", "set.mt:1"});
    });

    harness.addTest("MYT-756 a call never means a variable of that name", []() {
        requireRenamed({{"main.mt", "function size/*function*/(): int { return 4; }\n"
                                    "function f(): int { int size/*local*/ = size/*function*/(); return size/*local*/ + size/*function*/(); }\n"
                                    "class Dog {\n    public function size/*method*/(): int { return 1; }\n"
                                    "    public function f(int size/*param*/): int { return size/*method*/() + size/*param*/; }\n}\n"}},
                       "size");
    });

    // `missing` has no declaration, so its type is not known.
    // The compiler accepts two interfaces of one name that say the same.
    harness.addTest("MYT-756 a rename is refused for a type that a program declares twice", []() {
        const std::string twin = "interface Shape { function area(): int; }\n";
        const Files member = {
            {"a.mt", "interface Shape { function area/*at*/(): int; }\n"},
            {"b.mt", "import * from \"./a.mt\";\n" + twin + "class Sq implements Shape {\n"
                     "    @Override public function area(): int { return 1; }\n}\nprint(new Sq().area());\n"},
        };
        requireRefused(member, "area", {"'Shape' is declared twice in a program", "a.mt", "b.mt"});
        Files type = member;
        type["a.mt"] = "interface Shape/*at*/ { function area(): int; }\n";
        requireRefused(type, "Shape", {"'Shape' is declared twice in a program"});
    });

    harness.addTest("MYT-756 an object of unknown type has the member of the only class with one", []() {
        const std::string dog = "class Dog { public function bark/*at*/(): int { return 1; } }\n";
        requireRenamedAt({
            {"Dog.mt", dog},
            {"main.mt", "import * from \"./Dog.mt\";\nprint(missing().bark());\n"},
        }, "bark", {"Dog.mt:0:28", "main.mt:1:16"});
        requireRefused({
            {"Dog.mt", dog},
            {"Cat.mt", "class Cat { public function bark(): int { return 1; } }\n"},
            {"main.mt", "import * from \"./Dog.mt\";\nimport * from \"./Cat.mt\";\n\nprint(missing().bark());\n"},
        }, "bark", {"the type of the object is not known", "main.mt:4"});
        // It may be an array as well.
        requireRefused({
            {"Dog.mt", "class Dog { public int length/*at*/ = 1; }\n"},
            {"main.mt", "import * from \"./Dog.mt\";\nprint(missing().length);\n"},
        }, "length", {"main.mt:2"});
    });

    harness.addTest("MYT-756 a rename waits until the workspace is read", []() {
        NavigationFixture f;
        f.write("Shape.mt", "interface Shape { function area(): int; }\n");
        f.write("Square.mt", "import * from \"./Shape.mt\";\n"
                             "class Square implements Shape { public function area(): int { return 4; } }\n");
        const std::string shape = f.uriOf("Shape.mt");
        f.docMgr.openDocument(shape, f.files.at("Shape.mt"), 1);
        std::promise<void> read;
        f.index->setReadyFuture(read.get_future().share());
        std::thread scan([&]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            f.index->buildFromWorkspace(f.root.string());
            read.set_value();
        });
        const auto result = RenameHandler(&f.docMgr, f.index).rename(shape, {0, 27}, "size");
        scan.join();
        require(result.ok && result.edit.changes.size() == 2, "both files are edited: " + result.error);
    });
}

void registerMeaningTests(LspTestHarness& harness) {
    harness.addTest("MYT-756 a rename leaves what the language has by the same name", []() {
        requireRenamed({
            {"geo.mt", "function sqrt/*own*/(int n): int { return n; }\nprint(sqrt/*own*/(4));\n"},
            {"other.mt", "print(sqrt(4.0));\n"},
        }, "sqrt");
        requireRenamed({{"main.mt",
            "class Road {\n"
            "    public int length/*field*/ = 1;\n"
            "    public function size/*method*/(): int { return this.length/*field*/; }\n"
            "}\n"
            "int[] a = [1, 2];\nstring s = \"x\";\n"
            "print(a.length + s.length() + new Road().length/*field*/);\n"}}, "length");
        requireRenamed({{"main.mt",
            "class Road { public function length/*method*/(): int { return 1; } }\n"
            "string s = \"x\";\nint[] a = [1];\n"
            "print(s.length() + a.length + new Road().length/*method*/());\n"}}, "length");
    });

    harness.addTest("MYT-756 a rename leaves the values of annotations", []() {
        requireRenamed({
            {"Info.mt", "annotation Info {\n    int min = 0;\n}\n"},
            {"main.mt", "import * from \"./Info.mt\";\n"
                        "class V {\n    public int min/*field*/ = 4;\n    public static int MIN = 1;\n}\n"
                        "class W {\n    @Info(min = 3)\n    public int x = new V().min/*field*/;\n}\n"},
        }, "min");
        requireRefused({{"main.mt", "annotation Info/*at*/ { int min = 0; }\n"}}, "Info",
                       {"the names of annotations and their values can't be renamed"});
    });

    harness.addTest("MYT-756 a function, a method, a field and a type parameter of one name", []() {
        requireRenamed({{"main.mt",
            "class Box {\n"
            "    public int size/*field*/ = 1;\n"
            "    public function size/*method*/(): int { return size/*field*/; }\n"
            "    public function twice(): int { return size/*method*/() * 2; }\n"
            "}\n"
            "class Bag { public function size/*other*/(): int { return 3; } }\n"
            "function size/*function*/(int n): int { return n; }\n"
            "print(new Box().size/*field*/ + new Box().size/*method*/() + new Bag().size/*other*/() + size/*function*/(1));\n"
        }}, "size");
        requireRenamed({{"main.mt",
            "class T/*class*/ { }\n"
            "T/*class*/ t = new T/*class*/();\n"
            "class Box<T/*box*/> {\n"
            "    public T/*box*/? item = null;\n"
            "    public function <T/*own*/ extends Object> put(T/*own*/ other): void {}\n"
            "    public function get(): T/*box*/? { return this.item; }\n"
            "}\n"
            "Box<T/*class*/> box = new Box<T/*class*/>();\n"}}, "T");
    });

    harness.addTest("MYT-756 the alias of an import is a name of its file", []() {
        const Files files = {
            {"Foo.mt", "class Foo/*type*/ { public static int N = 1; }\n"
                       "function twice/*function*/(int n): int { return n * 2; }\n"},
            {"main.mt", "import { Foo/*type*/ as Bar/*alias*/, twice/*function*/ as dbl/*alias*/ } from \"./Foo.mt\";\n"
                        "Bar/*alias*/ b = new Bar/*alias*/();\n"
                        "print(dbl/*alias*/(Bar/*alias*/::N));\n"},
            {"other.mt", "class Bar/*other*/ { }\nfunction dbl/*other*/(): int { return 1; }\n"
                         "print(dbl/*other*/());\nBar/*other*/ b = new Bar/*other*/();\n"},
        };
        for (const std::string name : {"Foo", "twice", "Bar", "dbl"}) requireRenamed(files, name);
    });
}

void registerContractTests(LspTestHarness& harness) {
    harness.addTest("MYT-756 a method that every object has keeps its name", []() {
        for (const std::string name : {"toString", "hashCode", "equals"}) {
            requireRefused({{"main.mt", "class A { public function " + name + "/*at*/(): int { return 1; } }\n"}}, name,
                           {"every object has a method of that name"});
        }
    });

    // The one of the objects is overridden, whatever the other one is.
    harness.addTest("MYT-756 a static overload does not hide that a method is overridden", []() {
        requireRenamed({{"main.mt",
            "class A {\n"
            "    public static function run/*all*/(int n): int { return n; }\n"
            "    public function run/*all*/(): int { return 1; }\n"
            "}\n"
            "class B extends A { @Override public function run/*all*/(): int { return 2; } }\n"
            "print(A::run/*all*/(3) + new B().run/*all*/());\n"}}, "run");
        requireRenamed({{"main.mt",
            "class A { public static function make/*a*/(): int { return 1; } }\n"
            "class B extends A { public static function make/*b*/(): int { return 2; } }\n"
            "class C extends A { }\n"
            "print(A::make/*a*/() + B::make/*b*/() + C::make/*a*/());\n"}}, "make");
    });

    harness.addTest("MYT-756 a name of the standard library is kept, in its package too", []() {
        for (const std::string folder : {"mt_modules/@mTypeLib/core", "vendor/lib"}) {
            const Files files = {
                {folder + "/Exception.mt", "class Exception {\n    public string message = \"\";\n}\n"},
                {"main.mt", "import * from \"./" + folder + "/Exception.mt\";\nException/*at*/ e = new Exception();\n"
                            "class Own extends Exception { }\n"},
            };
            requireRefused(files, "Exception", {"it is declared in the standard library"});
        }
    });

    harness.addTest("MYT-756 a method that the engine calls keeps its name", []() {
        const std::string hooks = " { public function onStart(): void {} public function onUpdate(float dt): void {}\n"
                                  "public function onDestroy/*at*/(): void {} }\n";
        requireRefused({{"main.mt", "@Script\nclass Player" + hooks}}, "onDestroy", {"the engine calls 'Player.onDestroy'"});
        requireRefused({{"Base.mt", "class Base" + hooks},
                        {"Player.mt", "import * from \"./Base.mt\";\n@Script\nclass Player extends Base { }\n"}},
                       "onDestroy", {"the engine calls 'Base.onDestroy'"});
        requireRenamed({{"main.mt", "class Door { public function onDestroy/*own*/(): void {} }\n"}}, "onDestroy");
    });

    harness.addTest("MYT-756 a field is renamed with the methods that are generated from it", []() {
        const Files files = {
            {"Dog.mt", "class Dog {\n"
                       "    @Getter @Setter\n"
                       "    private int age/*field*/ = 1;\n"
                       "    public function older(): int { return this.age/*field*/ + getAge/*getter*/(); }\n"
                       "}\n"},
            {"main.mt", "import * from \"./Dog.mt\";\nDog d = new Dog();\n"
                        "d.setAge/*setter*/(3);\nprint(d.getAge/*getter*/());\n"
                        "class Cat { public function getAge(): int { return 1; } }\nprint(new Cat().getAge());\n"},
        };
        NavigationFixture f;
        for (const auto& [file, text] : files) f.write(file, text);
        const std::string dog = f.open("Dog.mt");
        const auto result = RenameHandler(&f.docMgr, f.index).rename(dog, {2, 17}, "years");
        require(result.ok, "the rename failed: " + result.error);
        std::vector<std::string> edits;
        for (const auto& [uri, inFile] : result.edit.changes) {
            for (const auto& edit : inFile) edits.push_back(spelled(uri, edit.range.start) + " " + edit.newText);
        }
        requireSameSet(edits, {"Dog.mt:2:16 years", "Dog.mt:3:47 years", "Dog.mt:3:62 getYears",
                               "main.mt:2:2 setYears", "main.mt:3:8 getYears"}, "age");
    });

    harness.addTest("MYT-756 a generated method is not renamed on its own", []() {
        const std::string dog = "class Dog {\n    @Getter\n    private int age/*field*/ = 1;\n}\n";
        requireRefused({{"main.mt", dog + "print(new Dog().getAge/*at*/());\n"}}, "getAge",
                       {"'Dog.getAge' is generated from a field; rename the field"});
        requireRefused({{"main.mt", "interface Aged { function getAge(): int; }\n"
                                    "class Dog implements Aged {\n    @Getter\n    private int age/*at*/ = 1;\n}\n"}}, "age",
                       {"'getAge'", "'Aged.getAge'"});
    });

    harness.addTest("MYT-756 a rename is refused where @Builder derives a name", []() {
        const std::string dog = "@Builder\nclass Dog/*at*/ {\n    public int age/*at*/ = 1;\n}\n";
        requireRefused({{"Dog.mt", dog},
                        {"main.mt", "import * from \"./Dog.mt\";\nDog d = Dog::builder().age(3).build();\n"}}, "age",
                       {"@Builder", "main.mt:2"});
        requireRefused({{"Dog.mt", dog},
                        {"main.mt", "import * from \"./Dog.mt\";\nDogBuilder b = Dog::builder();\n"}}, "Dog",
                       {"'DogBuilder', which @Builder generates from it", "main.mt"});
        requireRefused({{"main.mt", "@Builder\nclass Dog {\n    public int age = 1;\n}\nDog d = Dog::builder/*at*/().age(3).build();\n"}},
                       "builder", {"'Dog.builder' is generated by an annotation"});
    });

    harness.addTest("MYT-756 a constructor parameter that fills a field is renamed with it", []() {
        requireRenamedAt({{"main.mt",
            "class Dog {\n    public int age/*at*/;\n    public constructor(int age) {}\n}\n"}}, "age",
            {"main.mt:1:15", "main.mt:2:27"});
    });
}

} // namespace

void registerProgramRenameHandlerTests(LspTestHarness& harness) {
    registerProgramTests(harness);
    registerMeaningTests(harness);
    registerContractTests(harness);
}

} // namespace mtype::lsp::test
