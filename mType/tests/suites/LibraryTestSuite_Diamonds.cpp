#include "LibraryTestSuite.hpp"
#include <stdexcept>
#include <string>
#include <utility>
#include "../testFramework/TempProjects.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"

// MYT-752: `new Box<>(...)` of a library's class takes its type arguments from
// the arguments and the target too, in the program that uses it and in the
// library itself.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;

    namespace
    {
        const std::string kLibrary =
            "class Animal { public constructor() { } }\n"
            "class Dog extends Animal { public constructor() : super() { } }\n"
            "class Rock { public constructor() { } }\n"
            "interface Source<T> { function get(): T; }\n"
            "class Box<T> implements Source<T> {\n  public T item;\n"
            "  public constructor(T item) { this.item = item; }\n"
            "  public function get(): T { return this.item; }\n"
            "  public function copy(): Box<T> { return new Box<>(this.item); }\n}\n"
            "class Empty<T> { }\n"
            "class Choice<T> {\n  public string made;\n"
            "  public constructor(T a, int b) { this.made = \"T int\"; }\n"
            "  public constructor(Object a, float b) { this.made = \"Object float\"; }\n}\n"
            "class Pair<T> { public constructor(T a, T b) { } }\n"
            "function <T> boxOf(T item): Box<T> { return new Box<T>(item); }\n"
            "class Inside {\n  public static function make(): Source<Dog> { return new Box<>(new Dog()); }\n"
            "  public static function wide(): Source<Animal> { return new Box<>(new Dog()); }\n"
            "  public static function takeWide(Box<Animal> box): bool { return box isClassOf Box<Animal>; }\n"
            "  public static function take(Box<Dog> box): bool { return box isClassOf Box<Dog>; }\n}\n";

        const std::string kImport = "import lib \"BoxLib\";\n";

        const std::string kApp = kImport +
            "class App {\n"
            "  public static function declared(): bool { Source<Dog> box = new Box<>(new Dog()); "
            "return box isClassOf Box<Dog>; }\n"
            "  public static function empty(): bool { Empty<Dog> box = new Empty<>(); return box isClassOf Empty<Dog>; }\n"
            "  public static function argument(): bool { return Inside::take(new Box<>(new Dog())); }\n"
            "  public static function inside(): bool { return Inside::make() isClassOf Box<Dog>; }\n"
            "  public static function copied(): bool { return new Box<>(new Dog()).copy() isClassOf Box<Dog>; }\n"
            "  public static function chosen(): bool { Choice<Dog> made = new Choice<>(new Dog(), 2); "
            "return made.made == \"T int\"; }\n"
            "  public static function wide(): bool { Source<Animal> box = new Box<>(new Dog()); "
            "return box isClassOf Box<Animal>; }\n"
            "  public static function wideInside(): bool { return Inside::wide() isClassOf Box<Animal>; }\n"
            "  public static function wideArgument(): bool { return Inside::takeWide(new Box<>(new Dog())); }\n"
            "  public static function wideCall(): bool { Box<Animal> box = boxOf(new Dog()); "
            "return box isClassOf Box<Animal> && Inside::takeWide(boxOf(new Dog())); }\n"
            "  public static function several(): bool { Pair<Object> pair = new Pair<>(new Dog(), new Rock()); "
            "return pair isClassOf Pair<Object>; }\n}\n";

        void checkRuns(ScriptInterpreter& interp)
        {
            TempProjects projects("diamonds");
            const auto library = projects.library("BoxLib", kLibrary);
            loadWithLibraries(interp, projects.program(kApp, "BoxLib"), {library});
            for (const std::string method : {"declared", "empty", "argument", "inside", "copied", "chosen", "wide",
                                             "wideInside", "wideArgument", "wideCall", "several"})
            {
                const value::Value got = interp.callStaticMethod("App", method, {});
                if (!value::isBool(got) || !value::asBool(got))
                {
                    throw std::runtime_error(method + ": expected true");
                }
            }
        }

        void checkRefused(ScriptInterpreter&)
        {
            TempProjects projects("wrong_diamonds");
            projects.library("BoxLib", kLibrary);
            for (const auto& [code, expected] : {
                     std::pair<std::string, std::string>{"Box<Dog> box = new Box<>(new Rock());",
                         "Type parameter 'T' inferred as 'Rock' from arguments but expected type suggests 'Dog'"},
                     {"Inside::take(new Box<>(new Animal()));", "expects Box<Dog> but got Box<Animal>"},
                     {"Inside::takeWide(new Box<>(new Rock()));", "expects Box<Animal> but got Box<Rock>"},
                     {"Pair<Animal> pair = new Pair<>(new Dog(), new Rock());",
                         "Type parameter 'T' cannot be both 'Dog' and 'Rock'"},
                     {"Choice<Dog> made = new Choice<>(new Rock(), new Rock());",
                         "no matching overload for call to 'Choice'"}})
            {
                requireRefused(code, expected, [&] { projects.program(kImport + code + "\n", "BoxLib"); });
            }
        }
    }

    void LibraryTestSuite::setupDiamondTests()
    {
        addInterpreterCallbackTest("MYT-752 new K<>() of a library's class", "", checkRuns);
        addInterpreterCallbackTest("MYT-752 new K<>() of a library's class, refused", "", checkRefused);
    }
}
