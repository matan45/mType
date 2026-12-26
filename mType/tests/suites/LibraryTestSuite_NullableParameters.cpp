#include "LibraryTestSuite.hpp"
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include "../testFramework/InProcessLibraryConsumer.hpp"
#include "../testFramework/LibraryConsumerExe.hpp"
#include "../testFramework/ParityRun.hpp"
#include "../testFramework/TempProjects.hpp"
#include "../testFramework/TempTestFiles.hpp"
#include "../../project/ProjectBuilder.hpp"
#include "../../project/ProjectConfig.hpp"
#include "../../project/ProjectConfigParser.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"

// MYT-750: methods, functions and constructors whose parameters take null. The
// name of a call has no `?` of a parameter, the declaration in a library has
// it. Each case once with the library's source in the same file and once
// against the built library.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;

    namespace
    {
        const std::string kExpected =
            "part 1.5, part 1.5, name 1.5, part 1.5\ntrue true false 4 true\nall 3.5, unpack 1.5, name 1.5\n"
            "either 1.5, both\npart 1.5, name 1.5, parts 2, crate 2.5\npart 1.5, parts 2, crate 2.5\n"
            "stall price 1.5, name 1.5, pack 1.5\nown 1.5, own 1.5, lib 1.5\n"
            "half 1.5, half 1.5, name 1.5, open 1.5\n-1 -1 4\nopen, full, open\n"
            "own open, full, full, 11\n"
            "factor 1.5 other, factor 1.5 other, factor 1.5, other\nall 3.5, true\n3000\n";

        // Built and run in the temporary folder.
        std::string projects() { return TempTestFiles::copyOf("library/projects"); }

        std::string consumer() { return projects() + "nullable-consumer/NullableCalls.mtproj"; }

        std::filesystem::path install(const std::string& version, RemoveOnExit& cleanup)
        {
            return installLibrary(projects() + version + "/NullableLib.mtproj", projects() + "nullable-consumer/",
                                  cleanup);
        }

        std::string textOf(const std::string& path)
        {
            std::ifstream in(path);
            if (!in.good()) throw std::runtime_error("cannot open " + path);
            return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
        }

        // The library and the program that uses it as one script.
        void checkInOneFile(ScriptInterpreter&)
        {
            const std::string import = "import lib \"NullableLib\";\n";
            std::string program = textOf(projects() + "nullable-consumer/src/NullableCalls.mt");
            program.erase(program.find(import), import.size());
            const std::filesystem::path script = projects() + "nullable-one/src/One.mt";
            const RemoveOnExit cleanup{{script.parent_path().parent_path()}};
            std::filesystem::create_directories(script.parent_path());
            std::ofstream(script) << textOf(projects() + "nullable-lib/src/Lib.mt") << program
                                  << "App::main(new string[0]);\n";
            for (const bool jit : {true, false})
            {
                requireIdentical("the script", kExpected, runScriptCaptured(script.string(), jit));
                requireIdentical("its .mtc", kExpected, runMtcCaptured(script.string(), jit));
            }
        }

        void checkWithLibrary(ScriptInterpreter& interp)
        {
            RemoveOnExit cleanup;
            const auto library = install("nullable-lib", cleanup);
            requireIdentical("the program", kExpected,
                             runConsumerInProcess(interp, consumer(), library, "App", "main", {value::Value{}}));
        }

        void checkExe(ScriptAPI&)
        {
            RemoveOnExit cleanup;
            install("nullable-lib", cleanup);
            const std::string output = runConsumerExe(consumer(), cleanup);
            if (output.find(kExpected) == std::string::npos) requireIdentical("the exe", kExpected, output);
        }

        // Compiled with the library, and run with a version of it that has a
        // `?` less in some type arguments and element types.
        void checkChangedLibrary(ScriptInterpreter& interp)
        {
            RemoveOnExit cleanup;
            const auto library = install("nullable-lib", cleanup);
            const auto config = project::ProjectConfigParser().parse(consumer());
            auto program = project::ProjectBuilder().compileToProgram(*config);
            install("nullable-lib-v2", cleanup);
            loadWithLibraries(interp, std::move(program), {library});
            std::ostringstream printed;
            std::streambuf* previous = std::cout.rdbuf(printed.rdbuf());
            std::string error;
            try
            {
                interp.callStaticMethod("App", "main", {value::Value{}});
            }
            catch (const std::exception& e)
            {
                error = e.what();
            }
            std::cout.rdbuf(previous);
            requireIdentical("with the changed library", kExpected, printed.str() + error);
        }

        const std::string kShop =
            "class Part { public constructor() { } }\nclass Crate<T> { public constructor() { } }\n"
            "class Shop {\n  public constructor() { }\n  public constructor(Part?[] parts, Part last) { }\n"
            "  public static function isNone(Part? part): bool { return part == null; }\n"
            "  public static function second(Part? first, Part second): int { return 2; }\n"
            "  public static function all(Part?[] parts): int { return 1; }\n"
            "  public static function <T> same(T? first, T second): int { return 1; }\n"
            "  public function price(Part? part, int count): int { return count; }\n}\n"
            "function half(Part? part, float factor): float { return factor / 2; }\n";

        void requireRefused(const std::string& call, const std::string& expected, const auto& compile)
        {
            std::string got = "no error";
            try
            {
                compile();
            }
            catch (const std::exception& e)
            {
                got = e.what();
            }
            if (got.find(expected) == std::string::npos)
            {
                throw std::runtime_error(call + ": expected '" + expected + "', got '" + got + "'");
            }
        }

        void checkRefused(ScriptInterpreter&)
        {
            TempProjects temp("nullable_parameters");
            temp.library("ShopLib", kShop);
            for (const auto& [call, expected] : {
                     std::pair<std::string, std::string>{"Shop::isNone(new Crate<Part>());",
                         "Method 'Shop::isNone' parameter 1 expects Part but got Crate<Part>"},
                     {"Shop::isNone(3);", "Method 'Shop::isNone' parameter 1 expects Part but got int"},
                     {"Part? none = null; Shop::second(none, none);",
                         "Cannot pass nullable value to non-nullable parameter 2 of 'Shop::second'"},
                     {"Shop::second(null, null);",
                         "Cannot pass nullable value to non-nullable parameter 2 of 'Shop::second'"},
                     {"Shop::all([1, 2]);", "expected 'Part' but got 'int' at index 0"},
                     {"Shop::all(null);", "Cannot pass nullable value to non-nullable parameter 1 of 'Shop::all'"},
                     {"Shop::same<Part>(new Crate<Part>(), new Part());",
                         "Method 'Shop::same' parameter 1 expects Part but got Crate<Part>"},
                     {"Shop::same<Part>(null, null);",
                         "Cannot pass nullable value to non-nullable parameter 2 of 'Shop::same'"},
                     {"new Shop(new Part?[1], null);",
                         "Cannot pass nullable value to non-nullable constructor parameter 2"},
                     {"new Shop().price(new Crate<Part>(), 1);",
                         "Method 'price' parameter 1 expects Part but got Crate<Part>"},
                     {"half(null, \"a\");", "Function 'half' parameter 2 expects float but got string"}})
            {
                requireRefused(call + " in one file", expected, [&] { temp.program(kShop + call + "\n"); });
                requireRefused(call + " of a library", expected, [&] {
                    temp.program("import lib \"ShopLib\";\n" + call + "\n", "ShopLib");
                });
            }
        }
    }

    void LibraryTestSuite::setupNullableParameterTests()
    {
        addInterpreterCallbackTest("MYT-750 Parameters that take null, in one file", "", checkInOneFile);
        addInterpreterCallbackTest("MYT-750 Parameters that take null, of a library", "", checkWithLibrary);
        addCallbackTest("MYT-750 Parameters that take null, of a library (exe)", "", checkExe);
        addInterpreterCallbackTest("MYT-750 A library that changed the `?` of a type argument", "",
                                   checkChangedLibrary);
        addInterpreterCallbackTest("MYT-750 Parameters that take null, refused calls", "", checkRefused);
    }
}
