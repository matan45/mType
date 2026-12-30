#include "LibraryTestSuite.hpp"

#include <filesystem>
#include <stdexcept>
#include <string>

#include "../testFramework/CommandLineProject.hpp"

// MYT-737: what a build has to notice before its warnings can be followed.
// A library is built again when anything in it changed, also a file it only
// imports; and --compile and --build print the compiler's warnings.
namespace tests::testSuite
{
    using namespace testFramework;

    namespace
    {
        std::string projectText(const std::string& name, const std::string& version, const std::string& rest = "")
        {
            return "<Project Name=\"" + name + "\" Version=\"" + version + "\">\n"
                   "<Source><Include>src/*.mt</Include></Source>\n<Output Directory=\"build\" />\n" + rest + "</Project>\n";
        }

        const std::string kSearchPath = "<Imports><SearchPath>../shared</SearchPath></Imports>\n";
        const std::string kPackage = "<Dependencies><Package Name=\"Base\" Version=\"1.0.0\" /></Dependencies>\n";

        std::string numberIn(const std::string& className, const std::string& number)
        {
            return "class " + className + " { public static function n(): int { return " + number + "; } }\n";
        }

        void checkLibraryRebuild()
        {
            const CommandLineProject projects("rebuild", {
                {"base/Base.mtproj", projectText("Base", "1.0.0")},
                {"base/src/Base.mt", numberIn("Base", "1")},
                {"shared/Shared.mt", numberIn("Shared", "1")},
                {"lib/Lib.mtproj", projectText("Lib", "1.0.0", kSearchPath + kPackage)},
                {"lib/src/Lib.mt", "import * from \"Shared.mt\";\nimport lib \"Base\";\n"
                                   "class Lib { public static function n(): int { return Shared::n() + Base::n(); } }\n"}});
            const auto build = [&projects](const std::string& project, const std::string& expected, const std::string& why) {
                requireText(projects.mType("--build --lib", project), expected, "mType --build --lib, " + why);
            };
            const auto installBase = [&projects] {
                std::filesystem::create_directories(projects.path("lib/libs"));
                std::filesystem::copy_file(projects.path("base/build/Base.mtcLib"), projects.path("lib/libs/Base.mtcLib"),
                                           std::filesystem::copy_options::overwrite_existing);
            };
            build("base/Base.mtproj", "Compiled: 1 files", "the package");
            installBase();
            build("lib/Lib.mtproj", "Compiled: 1 files", "the first time");
            build("lib/Lib.mtproj", "Compiled: 0 files", "nothing changed");

            projects.add("shared/Shared.mt", numberIn("Shared", "2"));
            build("lib/Lib.mtproj", "Compiled: 1 files", "an imported file changed");
            build("lib/Lib.mtproj", "Compiled: 0 files", "nothing changed after that");

            projects.add("base/src/Base.mt", numberIn("Base", "2"));
            build("base/Base.mtproj", "Compiled: 1 files", "the package changed");
            installBase();
            build("lib/Lib.mtproj", "Compiled: 1 files", "its package changed");

            projects.add("lib/Lib.mtproj", projectText("Lib", "1.1.0", kSearchPath + kPackage));
            build("lib/Lib.mtproj", "Compiled: 1 files", "its version changed");
            build("lib/Lib.mtproj", "Compiled: 0 files", "nothing changed at the end");
        }

        void requireOnce(const std::string& output, const std::string& text, const std::string& command)
        {
            requireText(output, text, command);
            if (output.find(text) == output.rfind(text)) return;
            throw std::runtime_error("expected \"" + text + "\" once from " + command + ", got: " + output);
        }

        // As a run of the script prints them; a file two others import once.
        void checkBuildWarnings()
        {
            const std::string override = "method 'n' overrides parent method without '@Override' annotation";
            const std::string unused = "unused variable 'spare'";
            const CommandLineProject projects("warnings", {
                {"app.mtproj", projectText("app", "1.0.0")},
                {"src/Shapes.mt", "class Parent { public constructor() {} public function n(): int { return 1; } }\n"
                                  "class Child extends Parent {\n    public constructor() : super() {}\n"
                                  "    public function n(): int { return 2; }\n}\n"},
                {"src/One.mt", "import * from \"./Shapes.mt\";\nif (true) { int spare = 1; }\n"
                               "print(new Child().n());\n"},
                {"src/Two.mt", "import * from \"./Shapes.mt\";\n"
                               "print(new Child().n() + 1);\n"}});
            for (const std::string options : {"", "--compile"})
            {
                const std::string output = projects.mType(options, "src/One.mt");
                requireOnce(output, override, "mType " + options);
                requireOnce(output, unused, "mType " + options);
            }
            for (const std::string options : {"--build", "--build --lib", "--build --exe"})
            {
                const std::string output = projects.mType(options, "app.mtproj");
                requireOnce(output, override, "mType " + options);
                requireOnce(output, unused, "mType " + options);
                requireText(output, "Build succeeded", "mType " + options);
            }
        }

        // The name is a path in the output folder. The temporary file of the
        // build had it too, and there it named a folder that does not exist.
        void checkScopedName()
        {
            const CommandLineProject project("scoped_name", {
                {"lib.mtproj", projectText("@scope/numbers", "1.0.0")},
                {"src/Main.mt", numberIn("One", "1") + "@EntryPoint\nclass Main {\n"
                                "    public static function main(string[] args): void { print(\"one: \" + One::n()); }\n}\n"}});
            requireText(project.mType("--build --lib", "lib.mtproj"), "Compiled: 1 files", "mType --build --lib");
            requireText(project.mType("--build --exe", "lib.mtproj"), "Build succeeded", "mType --build --exe");
            requireText(project.runBuilt("build/@scope/numbers"), "one: 1", "the program");
        }
    }

    void LibraryTestSuite::setupRebuildTests()
    {
        addCallbackTest("MYT-737 A library is built again when anything in it changed", "",
                        [](services::ScriptAPI&) { checkLibraryRebuild(); });
        addCallbackTest("MYT-737 --compile and --build print the compiler's warnings once", "",
                        [](services::ScriptAPI&) { checkBuildWarnings(); });
        addCallbackTest("MYT-743 A project with a scoped name is built", "",
                        [](services::ScriptAPI&) { checkScopedName(); });
    }
}
