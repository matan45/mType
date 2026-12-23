#include "ExeTestSuite.hpp"

#include "../testFramework/LibraryConsumerExe.hpp"
#include "../../util/ExecutablePath.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

// Scripts and projects under paths no single Windows code page holds, given to
// a new mType process on its command line. On Windows such an argument came in
// with `?` for the characters outside the ANSI code page.

namespace tests::testSuite
{
    namespace
    {
        namespace fs = std::filesystem;

        const std::string kFolder = "caf\xC3\xA9 \xE6\x97\xA5\xE6\x9C\xAC";  // "cafe" with an acute accent, "Japan"
        const std::string kSize = "Gr\xC3\xB6\xC3\x9F" "e\xE5\x9E\x8B.mt";    // German "size", a CJK letter

        fs::path utf8Path(const std::string& text)
        {
            return fs::path(std::u8string(text.begin(), text.end()));
        }

        // A project in a non-ASCII folder: a script that imports a non-ASCII
        // file, one that imports a package, and an entry point class.
        struct UnicodeProject
        {
            fs::path root = fs::temp_directory_path() / "_mtype_unicode_paths";
            fs::path folder = root / utf8Path(kFolder);

            UnicodeProject()
            {
                fs::remove_all(root);
                add("app.mtproj", "<Project Name=\"app\" Version=\"1.0.0\">\n"
                                  "<Source><Include>src/*.mt</Include></Source>\n<Output Directory=\"build\" />\n</Project>\n");
                add(kSize, "class Size { public function width(): int { return 7; } }\n");
                add("import.mt", "import {Size} from \"./" + kSize + "\";\nprint(new Size().width());\n");
                add("mt_modules/@shapes/mtpkg.json",
                    "{\"name\": \"shapes\", \"version\": \"1.0.0\", \"sourceDir\": \"src\"}");
                add("mt_modules/@shapes/src/Shape.mt", "class Shape { public function sides(): int { return 4; } }\n");
                add("package.mt", "import {Shape} from \"@shapes/Shape.mt\";\nprint(new Shape().sides());\n");
                add("src/Main.mt", "@EntryPoint\nclass Main {\n    public static function main(string[] args): void { print(\"built\"); }\n}\n");
            }
            ~UnicodeProject()
            {
                std::error_code ignored;
                fs::remove_all(root, ignored);
            }

            void add(const std::string& name, const std::string& text) const
            {
                const fs::path file = folder / utf8Path(name);
                fs::create_directories(file.parent_path());
                std::ofstream(file, std::ios::binary) << text;
            }

            // A path in the folder as a quoted UTF-8 argument.
            std::string quoted(const std::string& name) const
            {
                const std::u8string text = (folder / utf8Path(name)).u8string();
                return "\"" + std::string(text.begin(), text.end()) + "\"";
            }
        };

        std::string mTypeCommand()
        {
            const auto self = util::executablePath();
            if (!self) throw std::runtime_error("SKIP: the path of mType is not known");
            return "\"" + self->string() + "\" ";
        }

        void requireOutput(const std::string& arguments, const std::string& expected)
        {
            const std::string output = testFramework::captureOutput(mTypeCommand() + arguments);
            if (output.find(expected) == std::string::npos)
            {
                throw std::runtime_error("expected \"" + expected + "\" from mType " + arguments + ", got: " + output);
            }
        }
    }

    void ExeTestSuite::addUnicodePathTests()
    {
        addCallbackTest("Exe - Script And Import Under A Non-ASCII Path (MYT-667)", "", [](auto&) {
            const UnicodeProject project;
            requireOutput(project.quoted("import.mt"), "\n7");
        });
        addCallbackTest("Exe - mt_modules Under A Non-ASCII Path (MYT-667)", "", [](auto&) {
            const UnicodeProject project;
            requireOutput(project.quoted("package.mt"), "\n4");
        });
        addCallbackTest("Exe - Compile Under A Non-ASCII Path (MYT-667)", "", [](auto&) {
            const UnicodeProject project;
            requireOutput("--compile " + project.quoted("import.mt"), "Successfully compiled");
            requireOutput("--run-cached " + project.quoted("import.mtc"), "7");
        });
        addCallbackTest("Exe - Build And Run Under A Non-ASCII Path (MYT-667)", "", [](auto&) {
            const UnicodeProject project;
            requireOutput("--build --exe " + project.quoted("app.mtproj"), "Build succeeded");
#ifdef _WIN32
            const std::string built = project.quoted("build/app.exe");
#else
            const std::string built = project.quoted("build/app");
#endif
            const std::string output = testFramework::captureOutput(built);
            if (output.find("built") == std::string::npos) throw std::runtime_error("the built program printed: " + output);
        });
    }
}
