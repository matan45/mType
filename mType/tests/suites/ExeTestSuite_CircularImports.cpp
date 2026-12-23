#include "ExeTestSuite.hpp"

#include "../testFramework/LibraryConsumerExe.hpp"
#include "../testFramework/TestTempDir.hpp"
#include "../../util/ExecutablePath.hpp"

#include <filesystem>
#include <fstream>
#include <map>
#include <stdexcept>
#include <string>

// A circular import is the same error however a program is compiled. Only
// running a script checked for it; every other command recursed until the
// native stack overflowed. Each command is a process of its own, so such a
// crash fails one test and not the whole run.

namespace tests::testSuite
{
    namespace
    {
        namespace fs = std::filesystem;
        using Files = std::map<std::string, std::string>;

        std::string classIn(const std::string& name)
        {
            return "class " + name + " { public function n(): int { return 1; } }\n";
        }

        const std::string kPrintA = "print(new A().n());\n";

        // A project in a folder of its own, with main.mt as its script.
        class TempProject
        {
        public:
            TempProject(const std::string& name, const Files& files)
                : folder(testFramework::TestTempDir::path() / ("cycle_" + name))
            {
                fs::remove_all(folder);
                add("app.mtproj", "<Project Name=\"app\" Version=\"1.0.0\">\n"
                                  "<Source><Include>*.mt</Include></Source>\n<Output Directory=\"out\" />\n"
                                  "<Imports><SearchPath>library</SearchPath></Imports>\n</Project>\n");
                for (const auto& [file, text] : files) add(file, text);
            }

            std::string mType(const std::string& options, const std::string& file) const
            {
                const auto self = util::executablePath();
                if (!self) throw std::runtime_error("SKIP: the path of mType is not known");
                return testFramework::captureOutput("\"" + self->string() + "\" " + options + " \"" +
                                                    (folder / file).string() + "\"");
            }

            bool has(const std::string& file) const { return fs::exists(folder / file); }

        private:
            void add(const std::string& name, const std::string& text) const
            {
                fs::create_directories((folder / name).parent_path());
                std::ofstream(folder / name, std::ios::binary) << text;
            }

            fs::path folder;
        };

        void requireText(const std::string& output, const std::string& expected, const std::string& command)
        {
            if (output.find(expected) != std::string::npos) return;
            throw std::runtime_error("expected \"" + expected + "\" from " + command + ", got: " + output);
        }

        // `at` is the place of the import that closes the circle.
        void requireCircular(const std::string& name, const Files& files, const std::string& import,
                             const std::string& at)
        {
            const TempProject project(name, files);
            const auto check = [&](const std::string& options, const std::string& file) {
                const std::string output = project.mType(options, file);
                requireText(output, "Circular import detected: " + import, "mType " + options);
                requireText(output, at + ":", "mType " + options);
                return output;
            };
            for (const std::string options : {"", "--no-jit", "--compile"})
                requireText(check(options, "main.mt"), "error[MT-E7001]", "mType " + options);
            if (project.has("main.mtc")) throw std::runtime_error("--compile left a main.mtc");
            for (const std::string options : {"--build", "--build --lib", "--build --exe"})
                check(options, "app.mtproj");
            requireText(project.mType("--deps --cycles", "app.mtproj"), "Circular dependencies detected: 1",
                        "mType --deps --cycles");
        }

        // The same program gives the same output run from source and compiled.
        void requireRuns(const TempProject& project, const std::string& printed)
        {
            requireText(project.mType("", "main.mt"), "\n" + printed, "mType");
            requireText(project.mType("--compile", "main.mt"), "Successfully compiled", "mType --compile");
            requireText(project.mType("--run-cached", "main.mtc"), printed, "mType --run-cached");
            requireText(project.mType("--build", "app.mtproj"), "Build succeeded", "mType --build");
            requireText(project.mType("--deps --cycles", "app.mtproj"), "No circular dependencies",
                        "mType --deps --cycles");
        }
    }

    void ExeTestSuite::addCircularImportTests()
    {
        addCallbackTest("Exe - Circular Import: Two Files (MYT-667)", "", [](auto&) {
            requireCircular("two", {{"main.mt", "import {B} from \"./b.mt\";\n" + classIn("A") + kPrintA},
                                    {"b.mt", "import {A} from \"./main.mt\";\n" + classIn("B")}}, "./b.mt", "main.mt:1");
        });
        addCallbackTest("Exe - Circular Import: Three Files Below The Script (MYT-667)", "", [](auto&) {
            requireCircular("three", {{"main.mt", "import {A} from \"./a.mt\";\n" + kPrintA},
                                      {"a.mt", "import {B} from \"./b.mt\";\n" + classIn("A")},
                                      {"b.mt", "import {C} from \"./c.mt\";\n" + classIn("B")},
                                      {"c.mt", "import {A} from \"./a.mt\";\n" + classIn("C")}}, "./a.mt", "c.mt:1");
        });
        addCallbackTest("Exe - Circular Import: A Script That Imports Itself (MYT-667)", "", [](auto&) {
            requireCircular("self", {{"main.mt", "import {A} from \"./main.mt\";\n" + classIn("A") + kPrintA}},
                            "./main.mt", "main.mt:1");
        });
        addCallbackTest("Exe - Circular Import: Through A Library Folder (MYT-667)", "", [](auto&) {
            requireCircular("library", {{"main.mt", "import {A} from \"A.mt\";\n" + kPrintA},
                                        {"library/A.mt", "import {B} from \"B.mt\";\n" + classIn("A")},
                                        {"library/B.mt", "import {A} from \"A.mt\";\n" + classIn("B")}}, "A.mt", "B.mt:1");
        });
        addCallbackTest("Exe - Circular Import: Through mt_modules (MYT-667)", "", [](auto&) {
            requireCircular("modules", {{"main.mt", "import {A} from \"@one/A.mt\";\n" + kPrintA},
                                        {"mt_modules/@one/mtpkg.json",
                                         R"({"name": "one", "version": "1.0.0", "sourceDir": "src"})"},
                                        {"mt_modules/@two/mtpkg.json",
                                         R"({"name": "two", "version": "1.0.0", "sourceDir": "src"})"},
                                        {"mt_modules/@one/src/A.mt", "import {B} from \"@two/B.mt\";\n" + classIn("A")},
                                        {"mt_modules/@two/src/B.mt", "import {A} from \"@one/A.mt\";\n" + classIn("B")}},
                            "@one/A.mt", "B.mt:1");
        });
        addCallbackTest("Exe - A Diamond Is Not A Circular Import (MYT-667)", "", [](auto&) {
            requireRuns({"diamond", {{"main.mt", "import {L} from \"./l.mt\";\nimport {A} from \"./a.mt\";\n"
                                                 "import {R} from \"./r.mt\";\nprint(new L().n() + new R().n() + new A().n());\n"},
                                     {"l.mt", "import {A} from \"./a.mt\";\n" + classIn("L")},
                                     {"r.mt", "import {A} from \"./a.mt\";\nimport {L} from \"./l.mt\";\n" + classIn("R")},
                                     {"a.mt", classIn("A")}}}, "3");
        });
    }
}
