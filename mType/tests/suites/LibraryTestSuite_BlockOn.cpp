#include "LibraryTestSuite.hpp"
#include <filesystem>
#include <stdexcept>
#include <string>
#include "../testFramework/TempProjects.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"

// MYT-699: blockOn() in a library's functions, and in a program that runs from
// its compiled form: it waits, gives the value and throws the rejection as in
// a script.
namespace tests::testSuite
{
    using namespace testFramework;
    using services::ScriptInterpreter;

    namespace
    {
        const std::string kLoaderSource =
            "import * from \"exceptions/RuntimeException.mt\";\nimport * from \"primitives/Int.mt\";\n"
            "class Loader {\n"
            "  public static int ready = blockOn(Loader::later(2));\n"
            "  public static function async later(int n): Promise<Int> { await delay(1); return new Int(n); }\n"
            "  public static function async fail(): Promise<Int> { await delay(1); throw new RuntimeException(\"no file\"); }\n"
            "  public static function load(int n): int { return blockOn(Loader::later(n)); }\n"
            "  public static function loadFailing(): int { return blockOn(Loader::fail()); }\n}\n";

        const std::string kProgramSource =
            "import * from \"exceptions/RuntimeException.mt\";\nimport * from \"primitives/Int.mt\";\n"
            "import lib \"LoaderLib\";\n"
            "class App {\n  public static string result = \"not run\";\n"
            "  public static function run(): string {\n"
            "    string s = Loader::ready + \" \" + Loader::load(3) + \" \" + blockOn(Loader::later(4));\n"
            "    try { return s + Loader::loadFailing(); }\n"
            "    catch (RuntimeException e) { return s + \" \" + e.getMessage(); }\n  }\n}\n";
        const std::string kExpected = "2 3 4 no file";

        void requireResult(const value::Value& result)
        {
            const std::string got = value::isAnyString(result) ? std::string(value::asStringView(result)) : "no string";
            if (got != kExpected) throw std::runtime_error("expected '" + kExpected + "', got '" + got + "'");
        }

        // As the launcher starts an exe: loaded, initialized, a method called.
        void checkExe(ScriptInterpreter& interp)
        {
            TempProjects projects("block_on");
            const auto library = projects.library("LoaderLib", kLoaderSource);
            loadWithLibraries(interp, projects.program(kProgramSource, "LoaderLib"), {library});
            requireResult(interp.callStaticMethod("App", "run", {}));
        }

        // As mType runs a .mtc: its top-level code, which calls App::run.
        void checkCompiled(ScriptInterpreter& interp)
        {
            TempProjects projects("block_on");
            const auto library = projects.library("LoaderLib", kLoaderSource);
            const std::string start = "loadLibrary(\"" + library.generic_string() + "\");\nApp::result = App::run();\n";
            interp.runFromProgram(projects.program(kProgramSource + start, "LoaderLib"));
            requireResult(interp.getStaticField("App", "result"));
        }
    }

    void LibraryTestSuite::setupBlockOnTests()
    {
        addInterpreterCallbackTest("MYT-699 blockOn in a library function (exe)", "", checkExe);
        addInterpreterCallbackTest("MYT-699 blockOn in a library function (.mtc)", "", checkCompiled);
    }
}
