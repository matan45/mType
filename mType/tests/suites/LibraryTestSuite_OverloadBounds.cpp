#include "LibraryTestSuite.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include "../testFramework/ParityRun.hpp"
#include "../testFramework/TempProjects.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"

// MYT-750: overloads whose bounds decide which of them a call runs, declared by
// a library. The programs of the overloading suite, cut into the library and
// the program that calls it.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;

    namespace
    {
        const std::string kFixtures = "mType/tests/testFiles/overloading/pass/";

        std::string textOf(const std::string& path)
        {
            std::ifstream in(path);
            if (!in.good()) throw std::runtime_error("cannot open " + path);
            std::string text{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
            std::erase(text, '\r');
            return text;
        }

        size_t placeOf(const std::string& marker, const std::string& text)
        {
            const size_t place = text.find(marker);
            if (place == std::string::npos) throw std::runtime_error("no '" + marker + "' in the fixture");
            return place;
        }

        std::string output(ScriptInterpreter& interp)
        {
            std::ostringstream printed;
            std::streambuf* previous = std::cout.rdbuf(printed.rdbuf());
            try
            {
                interp.callStaticMethod("App", "main", {value::Value{}});
            }
            catch (...)
            {
                std::cout.rdbuf(previous);
                throw;
            }
            std::cout.rdbuf(previous);
            return printed.str();
        }

        // The library has what stands before `program` in the fixture, the main
        // method of the program what stands from `statements` on.
        void requireSameWithLibrary(ScriptInterpreter& interp, const std::string& fixture, const std::string& program,
                                    const std::string& statements)
        {
            std::string source = textOf(kFixtures + fixture + ".mt");
            std::string imports;
            const std::string testLibrary = "../../lib/";
            for (size_t at = source.find(testLibrary); at != std::string::npos; at = source.find(testLibrary))
            {
                source.erase(at, testLibrary.size());
                imports += "import * from \"" + source.substr(at, source.find('"', at) - at) + "\";\n";
            }
            const size_t second = placeOf(program, source);
            const size_t third = placeOf(statements, source);
            TempProjects temp("overload_bounds");
            const auto library = temp.library("BoundsLib", source.substr(0, second));
            loadWithLibraries(interp, temp.program("import lib \"BoundsLib\";\n" + imports +
                                                   source.substr(second, third - second) +
                                                   "class App { public static function main(string[] args): void {\n" +
                                                   source.substr(third) + "} }\n", "BoundsLib"), {library});
            requireIdentical(fixture, textOf(kFixtures + fixture + ".expected"), output(interp));
        }

        void checkMethods(ScriptInterpreter& interp)
        {
            requireSameWithLibrary(interp, "boundsChooseOverload", "// A type parameter of the caller",
                                   "Animal animal = new Animal();");
        }

        void checkConstructors(ScriptInterpreter& interp)
        {
            requireSameWithLibrary(interp, "boundsChooseConstructor", "class RockPair", "Dog dog = new Dog();");
        }

        // An overload of the program's own is tried first, unless the call breaks its bound.
        void checkOwnBesideLibrary(ScriptInterpreter& interp)
        {
            TempProjects temp("overload_bounds");
            const auto library = temp.library("AnyLib",
                "class Animal { public constructor() { } }\nclass Rock { public constructor() { } }\n"
                "function <T> f(T a, float b): string { return \"library\"; }\n");
            loadWithLibraries(interp, temp.program(
                "import lib \"AnyLib\";\nfunction <T extends Animal> f(T a, int b): string { return \"own\"; }\n"
                "class App { public static function main(string[] args): void {\n"
                "    print(f(new Animal(), 2) + \" \" + f(new Rock(), 2) + \" \" + f<Rock>(new Rock(), 2));\n} }\n",
                "AnyLib"), {library});
            requireIdentical("own beside library", "own library library\n", output(interp));
        }

        void checkRefused(ScriptInterpreter&)
        {
            const std::string overloads =
                "class Animal { public constructor() { } }\nclass Rock { public constructor() { } }\n"
                "interface Named { function label(): string; }\n"
                "function <T extends Animal> f(T a, int b): int { return 1; }\n"
                "function <T extends Named> f(T a, float b): int { return 2; }\n"
                "function g(int a): int { return 1; }\nfunction <T extends Animal> g(T a, int b): int { return 2; }\n"
                "class K {\n  public static function <T extends Named> s(T a, float b): int { return 1; }\n"
                "  public static function <T extends Animal> s(T a, int b): int { return 2; }\n"
                "  public static function <T extends Animal> only(T? a): int { return 1; }\n}\n"
                "class Pair<T extends Animal> {\n  public constructor(T a, int b) { }\n"
                "  public constructor(T a, float b) { }\n}\n";
            const std::string animalBound = "does not satisfy 'T extends Animal'";
            const std::string namedBound = "does not satisfy 'T extends Named'";
            for (const auto& [call, expected] : {
                     std::pair<std::string, std::string>{"f(new Rock(), 2);",
                         "call to 'f' with arguments (Rock, int): Type argument 'Rock' of 'f(T,int)' " + animalBound +
                         "; Type argument 'Rock' of 'f(T,float)' " + namedBound},
                     {"K::s<Rock>(new Rock(), 2);", "call to 'K::s' with arguments (Rock, int): "
                         "Type argument 'Rock' of 's(T,float)' " + namedBound +
                         "; Type argument 'Rock' of 's(T,int)' " + animalBound},
                     {"Pair<Animal> pair = new Pair<>(new Rock(), 2);", "call to 'Pair' with arguments (Rock, int): "
                         "Type argument 'Rock' of 'Pair(T,int)' " + animalBound},
                     {"g(new Rock(), 2);", "Type argument 'Rock' of function 'g' " + animalBound},
                     {"g<Rock>(new Rock(), 2);", "Type argument 'Rock' of function 'g' " + animalBound},
                     {"K::only<Rock>(null);", "Type argument 'Rock' of function 'K::only' " + animalBound}})
            {
                TempProjects temp("overload_bounds");
                temp.library("RefusingLib", overloads);
                requireRefused(call + " in one file", expected, [&] { temp.program(overloads + call + "\n"); });
                requireRefused(call + " of a library", expected, [&] {
                    temp.program("import lib \"RefusingLib\";\n" + call + "\n", "RefusingLib");
                });
            }
        }
    }

    void LibraryTestSuite::setupOverloadBoundTests()
    {
        addInterpreterCallbackTest("MYT-750 Bounds choose the overload of a library", "", checkMethods);
        addInterpreterCallbackTest("MYT-750 Bounds choose the constructor of a library class", "", checkConstructors);
        addInterpreterCallbackTest("MYT-750 Bounds of an own overload beside a library's", "", checkOwnBesideLibrary);
        addInterpreterCallbackTest("MYT-750 Bounds that leave no overload of a library", "", checkRefused);
    }
}
