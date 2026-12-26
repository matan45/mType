#include "RenameHandlerTestSuite.hpp"
#include "MarkedPlaces.hpp"

#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

// A rename from the one place marked `/*at*/`, to a name that the program may have already.
RenameHandler::RenameResult renamedTo(const Files& files, const std::string& name, const std::string& newName) {
    const Place place = markedPlaces(files, name).at("at").front();
    NavigationFixture f;
    for (const auto& [file, text] : files) f.write(file, text);
    const std::string uri = f.open(place.file);
    return RenameHandler(&f.docMgr, f.index).rename(uri, place.at, newName);
}

// Refused, with the new name and each of `reasons` in the message.
void requireTaken(const Files& files, const std::string& name, const std::string& newName,
                  std::vector<std::string> reasons) {
    const auto result = renamedTo(files, name, newName);
    const std::string what = "the rename of '" + name + "' to '" + newName + "'";
    require(!result.ok && result.edit.changes.empty(), what + " must be refused");
    reasons.push_back("'" + newName + "'");
    for (const auto& reason : reasons) {
        require(result.error.find(reason) != std::string::npos,
                what + ": expected '" + reason + "', got: " + result.error);
    }
}

void requireFree(const Files& files, const std::string& name, const std::string& newName) {
    const auto result = renamedTo(files, name, newName);
    require(result.ok && !result.edit.changes.empty(),
            "the rename of '" + name + "' to '" + newName + "' failed: " + result.error);
}

Files one(const std::string& text) { return {{"m.mt", text}}; }

const std::string kFold = "interface Fold { function run(int a): int; }\n";

void registerNameTests(LspTestHarness& harness) {
    harness.addTest("MYT-756 a new name of the language is refused", []() {
        const Files local = one("int x/*at*/ = 1;\n");
        for (const char* name : {"match", "string", "Object", "Promise", "Int", "a-b", "2x", ""}) {
            requireTaken(local, "x", name, {});
        }
        requireTaken(one("function show/*at*/(): int { return 1; }\n"), "show", "print", {"language"});
        requireTaken(one("class Dog/*at*/ {}\n"), "Dog", "Object", {"language"});
    });

    harness.addTest("MYT-756 a new name needs the first letter that its kind has", []() {
        requireTaken(one("class Dog/*at*/ {}\n"), "Dog", "dog", {"capital letter"});
        requireTaken(one("function show/*at*/(): int { return 1; }\n"), "show", "Show", {"lowercase letter"});
        requireTaken(one("class Dog { public function bark/*at*/(): int { return 1; } }\n"), "bark", "Bark",
                     {"lowercase letter"});
        requireTaken(one("class Box<T/*at*/> { public T? v = null; }\n"), "T", "t", {"capital letter"});
        // `Items[0] = 5;` would read as a declaration.
        requireTaken(one("int[] items/*at*/ = [1, 2];\nitems[0] = 5;\n"), "items", "Items", {"capital letter", "m.mt:2"});
        requireFree(one("int limit/*at*/ = 1;\nprint(limit);\n"), "limit", "LIMIT");
    });
}

void registerLocalTests(LspTestHarness& harness) {
    harness.addTest("MYT-756 a local does not get the name of one that is visible with it", []() {
        // Beside it, in a block inside, and in a block around.
        requireTaken(one("function f(): int {\n    int a/*at*/ = 1;\n    int b = 2;\n    return a;\n}\n"), "a", "b", {"m.mt:3"});
        requireTaken(one("function f(): int {\n    int a/*at*/ = 1;\n    if (true) {\n        int b = 2;\n        print(b);\n"
                         "    }\n    return a;\n}\n"), "a", "b", {"m.mt:4"});
        requireTaken(one("function f(): int {\n    int b = 2;\n    if (true) {\n        int a/*at*/ = 1;\n        print(a);\n"
                         "    }\n    return b;\n}\n"), "a", "b", {"m.mt:2"});
        // A parameter: the compiler accepts two of one name.
        requireTaken(one("function f(int a/*at*/, int b): int { return a - b; }\n"), "a", "b", {"m.mt:1"});
        requireTaken(one("function f(int b): int {\n    int a/*at*/ = 1;\n    return a - b;\n}\n"), "a", "b", {"m.mt:1"});
        // Without a type: visible in the whole function.
        requireTaken(one("function f(): int {\n    if (true) { a/*at*/ = 1; print(a); }\n    int b = 2;\n    return b;\n}\n"),
                     "a", "b", {"m.mt:3"});
    });

    harness.addTest("MYT-756 a name of a loop, a catch, a pattern or a lambda is one of a local", []() {
        const auto refused = [](const std::string& body, const std::string& name, const std::string& line) {
            requireTaken(one(kFold + "function f(int[] all): int {\n    int b = 0;\n" + body + "    return b;\n}\n"),
                         name, "b", {"m.mt:" + line});
        };
        refused("    for (int a/*at*/ : all) { print(a); }\n", "a", "3");
        refused("    for (int a/*at*/ = 0; a < 2; a++) { print(a); }\n", "a", "3");
        refused("    try { print(1); } catch (Exception a/*at*/) { print(a); }\n", "a", "3");
        refused("    Fold g = a/*at*/ -> a + 1;\n", "a", "3");
        refused("    match (all) { case Fold a/*at*/ -> print(a.run(1)); default -> print(0); }\n", "a", "3");
        // The other way round.
        requireTaken(one(kFold + "function f(): int {\n    int a/*at*/ = 0;\n    Fold g = b -> b + 1;\n    return a;\n}\n"),
                     "a", "b", {"m.mt:4"});
    });

    harness.addTest("MYT-756 a local gets the name of one that is not visible with it", []() {
        requireFree(one("function f(int a/*at*/): int { return a; }\nfunction g(int b): int { return b; }\n"), "a", "b");
        requireFree(one("function f(): void {\n    for (int a/*at*/ = 0; a < 2; a++) { print(a); }\n"
                        "    for (int b = 0; b < 2; b++) { print(b); }\n}\n"), "a", "b");
        requireFree(one(kFold + "Fold g = a/*at*/ -> a + 1;\nFold h = b -> b + 2;\n"), "a", "b");
        // A function has a name of its own, and so has what stands behind a dot.
        requireFree(one("class Box { public int size = 1; }\nfunction size(): int { return 1; }\n"
                        "function f(Box box): int { int a/*at*/ = size(); return a + box.size; }\n"), "a", "size");
    });

    harness.addTest("MYT-756 a local does not hide a field or a script variable", []() {
        requireTaken(one("class Dog {\n    public int age = 1;\n    public function f(int a/*at*/): int { return a + age; }\n}\n"),
                     "a", "age", {"m.mt:2"});
        const Files inherited = {
            {"Base.mt", "class Base {\n    protected int age = 1;\n}\n"},
            {"m.mt", "import * from \"./Base.mt\";\nclass Dog extends Base {\n"
                     "    public function f(int a/*at*/): int { return a; }\n}\n"},
        };
        requireTaken(inherited, "a", "age", {"'Base.age'", "Base.mt:2"});
        // The constructor would fill the field with it.
        requireTaken(one("class Dog {\n    public int age;\n    public constructor(int a/*at*/) { this.age = a + 1; }\n}\n"),
                     "a", "age", {"m.mt:2"});
        requireTaken(one("int b = 1;\nfunction f(): int { int a/*at*/ = 2; return a; }\n"), "a", "b", {"m.mt:1"});
        requireTaken({{"v.mt", "\nint b = 1;\n"},
                      {"m.mt", "import * from \"./v.mt\";\nfunction f(): int { int a/*at*/ = 2; return a; }\n"}},
                     "a", "b", {"v.mt:2"});
        // Without a type it would write the variable of a file that only the program brings along.
        requireTaken({{"v.mt", "int b = 1;\n"},
                      {"f.mt", "function f(): int { a/*at*/ = 2; return a; }\n"},
                      {"m.mt", "import * from \"./v.mt\";\nimport * from \"./f.mt\";\nprint(f() + b);\n"}},
                     "a", "b", {"v.mt:1"});
    });
}

void registerVariableTests(LspTestHarness& harness) {
    harness.addTest("MYT-756 a script variable does not get a name that its programs have", []() {
        const std::string variable = "int a/*at*/ = 1;\n";
        const auto refused = [&](const std::string& other, const std::string& place) {
            requireTaken({{"v.mt", variable}, {"o.mt", other},
                          {"m.mt", "import * from \"./v.mt\";\nimport * from \"./o.mt\";\nprint(a);\n"}}, "a", "b", {place});
        };
        refused("\nint b = 2;\n", "o.mt:2");
        refused("function f(): int { b = 2; return b; }\n", "o.mt:1");                      // would write it
        refused("function f(): int { return b; }\n", "o.mt:1");                             // would read it
        refused("function f(): int {\n    int b = 2;\n    return a + b;\n}\n", "o.mt:2");   // would hide it
        refused("class Dog {\n    public int b = 2;\n    public function f(): int { return a; }\n}\n", "o.mt:2");
        const auto allowed = [&](const std::string& other) {
            requireFree({{"v.mt", variable}, {"o.mt", other},
                         {"m.mt", "import * from \"./v.mt\";\nimport * from \"./o.mt\";\nprint(a);\n"}}, "a", "b");
        };
        allowed("function f(): int { int b = 2; return b; }\nfunction b(): int { return 1; }\n");
        allowed("class Dog { public int b = 2; public function f(): int { return b + this.b; } }\n");
        // Another program.
        requireFree({{"v.mt", variable}, {"o.mt", "int b = 2;\nprint(b);\n"}}, "a", "b");
    });
}

void registerFieldTests(LspTestHarness& harness) {
    harness.addTest("MYT-756 a field does not get the name of one above, below or beside it", []() {
        requireTaken(one("class Dog {\n    public int a/*at*/ = 1;\n    public int b = 2;\n}\n"), "a", "b", {"'Dog.b'", "m.mt:3"});
        const Files family = {
            {"Base.mt", "class Base {\n    public int a/*at*/ = 1;\n    public int up = 2;\n}\n"},
            {"m.mt", "import * from \"./Base.mt\";\nclass Dog extends Base {\n    public int down = 3;\n"
                     "    public int own/*at*/ = 4;\n}\nprint(new Dog().a);\n"},
        };
        requireTaken(family, "a", "down", {"'Dog.down'", "m.mt:3"});
        requireTaken(family, "own", "up", {"'Base.up'", "Base.mt:3"});
        requireFree(one("class Dog { public int a/*at*/ = 1; }\nclass Cat { public int b = 2; }\n"), "a", "b");
        requireFree(one("class Dog { public int a/*at*/ = 1; public function b(): int { return a; } }\n"), "a", "b");
    });

    harness.addTest("MYT-756 a field does not meet a variable of its new name in the class", []() {
        const auto refused = [](const std::string& first, const std::string& method, const std::string& line) {
            requireTaken(one(first + "\nclass Dog {\n    public int a/*at*/ = 1;\n" + method + "}\n"), "a", "b", {"m.mt:" + line});
        };
        refused("", "    public function f(int b): int { return a + b; }\n", "4");    // would hide the field
        refused("int b = 5;", "    public function f(): int { return b; }\n", "4");  // would read the field
        refused("int b = 5;", "    public function f(): int { return a; }\n", "1");  // the field would hide it
        // The constructor would fill the field with its parameter.
        requireTaken(one("class Dog {\n    public int a/*at*/;\n    public constructor(int b) { this.a = b + 1; }\n}\n"),
                     "a", "b", {"m.mt:3"});
        // The parameter that fills the field goes with it, and meets another one.
        requireTaken(one("class Dog {\n    public int a/*at*/;\n    public constructor(int a, int b) { print(b); }\n}\n"),
                     "a", "b", {"m.mt:3"});
        requireFree(one("class Dog { public int a/*at*/ = 1; public function f(int b): int { return this.a + b; } }\n"), "a", "b");
    });

    harness.addTest("MYT-756 the generated methods of a field do not get a name that is taken", []() {
        const std::string error = renamedTo(one("class Dog {\n    @Getter private int a/*at*/ = 1;\n"
                                                "    public function getB(): int { return 2; }\n}\n"), "a", "b").error;
        const std::string reason = "cannot rename 'getA', which is generated from the field, to 'getB': 'Dog.getB' is declared";
        require(error.find(reason) == 0 && error.find("m.mt:3") != std::string::npos, "got: " + error);
        requireFree(one("class Dog { @Getter private int a/*at*/ = 1; }\nprint(new Dog().getA());\n"), "a", "b");
    });
}

void registerMethodTests(LspTestHarness& harness) {
    harness.addTest("MYT-756 a method does not start to override or to repeat another", []() {
        const std::string call = "class Dog {\n    public function a/*at*/(int n): int { return n; }\n";
        requireTaken(one(call + "    public function b(int n): int { return 2; }\n}\n"), "a", "b", {"'Dog.b'", "m.mt:3"});
        // Which of the two a call means depends on types.
        requireTaken(one(call + "    public function b(string s): int { return 2; }\n}\n"), "a", "b", {"'Dog.b'", "m.mt:3"});
        requireFree(one(call + "    public function b(int n, int m): int { return a(n) + b(n, m); }\n}\n"), "a", "b");
        // The compiler takes the object for a first parameter of the method behind.
        const std::string same = "class Dog {\n    public function a/*at*/(Dog other): int { return 1; }\n";
        requireTaken(one(same + "    public function b(): int { return 2; }\n}\n"), "a", "b", {"'Dog.b'", "m.mt:3"});
        requireTaken(one("class Dog {\n    public function b(Dog other, int n): int { return 1; }\n"
                         "    public function a/*at*/(int n): int { return n; }\n}\n"), "a", "b", {"'Dog.b'", "m.mt:2"});
        requireFree(one("class Dog {\n    public function b(): int { return 1; }\n"
                        "    public function a/*at*/(Dog other): int { return 2; }\n}\n"), "a", "b");
        const Files family = {
            {"Base.mt", "class Base {\n    public function up(): int { return 1; }\n    public function a/*at*/(): int { return 1; }\n}\n"},
            {"m.mt", "import * from \"./Base.mt\";\nclass Dog extends Base {\n    public function down(): int { return 1; }\n"
                     "    public function own/*at*/(): int { return 1; }\n}\n"},
        };
        requireTaken(family, "a", "down", {"'Dog.down'", "m.mt:3"});
        requireTaken(family, "own", "up", {"'Base.up'", "Base.mt:2"});
        // Two that only a common subtype brings together.
        requireTaken(one("interface Walks {\n    function a/*at*/(): int;\n}\ninterface Runs {\n    function b(): int;\n}\n"
                         "class Dog implements Walks, Runs {\n    public function a(): int { return 1; }\n"
                         "    public function b(): int { return 2; }\n}\n"), "a", "b", {"m.mt:"});
    });

    harness.addTest("MYT-756 a method does not get a name that the engine or the library calls", []() {
        const std::string dog = "class Dog { public function a/*at*/(): string { return \"\"; } }\n";
        requireTaken(one(dog), "a", "toString", {"every object"});
        requireTaken(one("@Script " + dog), "a", "onStart", {"@Script", "m.mt:1"});
        requireTaken({{"lib/Shape.mt", "interface Shape {\n    function area(): int;\n}\n"},
                      {"m.mt", "import * from \"./lib/Shape.mt\";\nabstract class Sq implements Shape {\n"
                               "    public function a/*at*/(): int { return 1; }\n}\n"}},
                     "a", "area", {"'Shape.area'", "Shape.mt:2"});
    });

    harness.addTest("MYT-756 a method does not take the bare calls of a function in its class", []() {
        requireTaken(one("function b(): int { return 1; }\nclass Dog {\n    public function a/*at*/(): int { return 1; }\n"
                         "    public function f(): int { return b(); }\n}\n"), "a", "b", {"m.mt:4"});
        requireTaken({{"Base.mt", "class Base { public function a/*at*/(int n): int { return n; } }\n"},
                      {"m.mt", "import * from \"./Base.mt\";\nclass Dog extends Base {\n"
                               "    public function f(): void { print(1); }\n}\n"}}, "a", "print", {"m.mt:3"});
        requireFree(one("function b(): int { return 1; }\nclass Dog { public function a/*at*/(): int { return 1; } }\nprint(b());\n"),
                    "a", "b");
    });
}

void registerTopLevelTests(LspTestHarness& harness) {
    harness.addTest("MYT-756 a function does not get a name that its programs have", []() {
        const auto files = [](const std::string& other) -> Files {
            return {{"f.mt", "function a/*at*/(int n): int { return n; }\n"}, {"o.mt", other},
                    {"m.mt", "import * from \"./f.mt\";\nimport * from \"./o.mt\";\nprint(a(1));\n"}};
        };
        requireTaken(files("\nfunction b(int n): int { return 2; }\n"), "a", "b", {"o.mt:2"});
        requireTaken(files("\nfunction b(string s): int { return 2; }\n"), "a", "b", {"o.mt:2"});
        requireFree(files("function b(int n, int m): int { return b(n, m); }\nint b = 1;\n"), "a", "b");
        // A method that its bare calls would mean.
        requireTaken(files("class Dog {\n    public function b(int n): int { return a(n); }\n}\n"), "a", "b", {"'Dog.b'", "o.mt:2"});
        // No file declares what is called: the host does.
        requireTaken(files("function f(): int { return b(1); }\n"), "a", "b", {"o.mt:1"});
        requireTaken({{"f.mt", "function a/*at*/(int n): int { return n; }\nfunction c(): int { return 1; }\n"},
                      {"m.mt", "import { a, c as b } from \"./f.mt\";\nprint(a(1) + b());\n"}}, "a", "b", {"m.mt:1"});
    });

    harness.addTest("MYT-756 a type does not get a name that its programs have", []() {
        const auto files = [](const std::string& other) -> Files {
            return {{"Dog.mt", "class Dog/*at*/ { public int age = 1; }\n"}, {"o.mt", other},
                    {"m.mt", "import * from \"./Dog.mt\";\nimport * from \"./o.mt\";\nprint(new Dog().age);\n"}};
        };
        requireTaken(files("\nclass Cat {}\n"), "Dog", "Cat", {"o.mt:2"});
        requireTaken(files("\ninterface Cat {}\n"), "Dog", "Cat", {"o.mt:2"});
        requireTaken(files("\nannotation Cat { int min = 0; }\n"), "Dog", "Cat", {"o.mt:2"});
        requireTaken(files("class Box<Cat> {\n    public Dog? dog = null;\n    public Cat? v = null;\n}\n"), "Dog", "Cat", {"o.mt:1"});
        requireTaken(files("import { Dog as Cat } from \"./Dog.mt\";\nCat c = new Cat();\n"), "Dog", "Cat", {"o.mt:1"});
        requireTaken(files("@Builder class Cat { public int n = 1; }\n"), "Dog", "CatBuilder", {"'Cat'", "@Builder"});
        requireFree(files("class Cat {}\n"), "Dog", "Bird");
        requireFree({{"Dog.mt", "class Dog/*at*/ {}\n"}, {"o.mt", "class Cat {}\n"}}, "Dog", "Cat");
        // One of the library, once a file of the program imports it.
        Files library = files("import * from \"./lib/Stack.mt\";\n");
        library["lib/Stack.mt"] = "class Stack {}\n";
        requireTaken(library, "Dog", "Stack", {"Stack.mt:1"});
        library.erase("o.mt");
        library["m.mt"] = "import * from \"./Dog.mt\";\nprint(new Dog().age);\n";
        requireFree(library, "Dog", "Stack");
    });

    harness.addTest("MYT-756 an alias and a type parameter do not get a name that is visible", []() {
        const Files alias = {
            {"Dog.mt", "class Dog {}\nclass Cat {}\n"},
            {"m.mt", "import { Dog as Pet/*at*/ } from \"./Dog.mt\";\nPet p = new Pet();\nclass Fox {}\n"},
        };
        requireTaken(alias, "Pet", "Fox", {"m.mt:3"});
        requireTaken(alias, "Pet", "Cat", {"Dog.mt:2"});
        requireTaken(alias, "Pet", "pet", {"capital letter"});
        requireFree(alias, "Pet", "Bird");

        const std::string box = "class Box<T/*at*/, K> {\n    public T? v = null;\n    public function <R> f(R r): R { return r; }\n}\n";
        requireTaken(one(box), "T", "K", {"m.mt:1"});
        requireTaken(one(box), "T", "R", {"m.mt:3"});
        requireTaken(one(box + "class Dog {}\n"), "T", "Dog", {"m.mt:5"});
        requireFree(one(box + "class Bag<E> { public E? v = null; }\n"), "T", "E");
    });
}

} // namespace

void registerConflictRenameHandlerTests(LspTestHarness& harness) {
    registerNameTests(harness);
    registerLocalTests(harness);
    registerVariableTests(harness);
    registerFieldTests(harness);
    registerMethodTests(harness);
    registerTopLevelTests(harness);
}

} // namespace mtype::lsp::test
