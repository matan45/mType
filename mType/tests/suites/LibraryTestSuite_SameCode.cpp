#include "LibraryTestSuite.hpp"

#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

#include "../testFramework/CommandLineProject.hpp"
#include "../testFramework/TempProjects.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"

// MYT-757: declarations are the same in the file of the program, in a .mtc of
// it and in a library: what static fields hold at first.
namespace tests::testSuite
{
    using namespace testFramework;
    namespace fs = std::filesystem;

    namespace
    {
        std::string projectText(const std::string& name, const std::string& packages)
        {
            const std::string library = fs::absolute("mType/tests/testFiles/lib").generic_string();
            return "<Project Name=\"" + name + "\" Version=\"1.0.0\">\n"
                   "  <Source><Include>src/*.mt</Include></Source>\n  <Output Directory=\"build\" />\n"
                   "  <Imports><SearchPath>" + library + "</SearchPath></Imports>\n"
                   "  <Dependencies>" + packages + "</Dependencies>\n</Project>\n";
        }

        // Runs `program` with the declarations in its own file, and in a package.
        void requireSameOutput(const std::string& folder, const std::string& declarations, const std::string& program,
                               const std::string& expected)
        {
            const std::string imports = "import * from \"reflect/Class.mt\";\n";
            const CommandLineProject files(folder, {
                {"one/One.mtproj", projectText("One", "")},
                {"one/src/Main.mt", imports + declarations + program},
                {"decls/Decls.mtproj", projectText("Decls", "")},
                {"decls/src/Decls.mt", imports + declarations},
                {"two/Two.mtproj", projectText("Two", "<Package Name=\"Decls\" Version=\"1.0.0\" />")},
                {"two/src/Main.mt", imports + "import lib \"Decls\";\n" + program}});
            requireText(files.mType("--build --lib", "decls/Decls.mtproj"), "Build succeeded", "mType --build --lib");
            fs::create_directories(files.path("two/libs"));
            fs::copy(files.path("decls/build/Decls.mtcLib"), files.path("two/libs"));

            for (const std::string project : {"one/One", "two/Two"})
            {
                const std::string root = project.substr(0, 3);
                requireText(files.mType("--compile", root + "/src/Main.mt"), "Successfully compiled", "mType --compile");
                requireText(files.mType("--build", project + ".mtproj"), "Build succeeded", "mType --build");
                for (const std::string file : {"/src/Main.mt", "/src/Main.mtc", "/build/src/Main.mtc"})
                {
                    for (const std::string tier : {"", "--no-jit", "--jit-threshold=2 --osr-threshold=3"})
                    {
                        requireText(files.mType(tier, root + file), expected, "mType " + tier + " " + root + file);
                    }
                }
            }
        }

        const std::string kFields =
            "class Base {\n"
            "    public static int i; public static float f; public static bool b; public static string s;\n"
            "    public static Class? c; public static int[]? a; private static int hidden;\n"
            "    public static int early = i + 1; public static int set = 5;\n"
            "    public int own; public string text;\n"
            "    public constructor() { i++; }\n"
            "    public static function step(): int { hidden += 2; f += 0.5; s = s + \"x\"; b = !b; return hidden; }\n"
            "    public static function show(): string {\n"
            "        return i + \" \" + f + \" \" + b + \" [\" + s + \"] \" + (c == null) + \" \" + (a == null) + \" \" + early + \" \" + set;\n"
            "    }\n}\n"
            "class Box<T> { public T? item; public static int made; public constructor() { Box::made++; } }\n";
        const std::string kUseFields =
            "class Sub extends Base { public static int mine; public constructor() : super() { Sub::mine++; } }\n"
            "print(\"first \" + Base::show());\n"
            "print(\"named \" + Base::i + \" \" + Base::f + \" \" + Base::b + \" [\" + Base::s + \"]\");\n"
            "for (int k = 0; k < 501; k++) { Base::i++; Base::step(); }\n"
            "print(\"after \" + Base::i + \" \" + Base::f + \" \" + Base::b + \" \" + Base::step());\n"
            "Sub sub = new Sub(); Box<Sub> _box = new Box<Sub>();\n"
            "print(\"objects \" + sub.own + \" [\" + sub.text + \"] \" + Base::i + \" \" + Sub::mine + \" \" + Box::made);\n";

        void checkFirstValues()
        {
            requireSameOutput("same_fields", kFields, kUseFields,
                              "first 0 0 false [] true true 1 5\nnamed 0 0 false []\n"
                              "after 501 250.5 true 1004\nobjects 0 [] 502 1 1\n");
        }

        // The same for a library that is loaded into a running interpreter.
        void checkLoadedLibrary(services::ScriptInterpreter& interp)
        {
            TempProjects projects("same_loaded");
            const fs::path library = projects.library(
                "Counts", "class Count { public static int n; public static float f; public static string s; }\n");
            loadWithLibraries(interp, projects.program(
                "import lib \"Counts\";\nclass App {\n    public static function run(int times): int {\n"
                "        for (int i = 0; i < times; i++) { Count::n++; Count::f += 1.0; }\n"
                "        return Count::s == \"\" && Count::f == (float) Count::n ? Count::n : -1;\n    }\n}\n",
                "Counts"), {library});
            for (const auto& [times, expected] : std::vector<std::pair<int64_t, int64_t>>{{3, 3}, {2000, 2003}})
            {
                const auto result = interp.callStaticMethod("App", "run", {value::Value(times)});
                if (!value::isInt(result) || value::asInt(result) != expected)
                {
                    throw std::runtime_error("Count::n should be " + std::to_string(expected));
                }
            }
        }

    }

    void LibraryTestSuite::setupSameCodeTests()
    {
        addCallbackTest("MYT-757 A static field without a value starts the same in a library", "",
                        [](services::ScriptAPI&) { checkFirstValues(); });
        addInterpreterCallbackTest("MYT-757 A static field without a value of a loaded library", "", checkLoadedLibrary);
    }
}
