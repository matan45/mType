#include "LibraryTestSuite.hpp"

#include <filesystem>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "../testFramework/CommandLineProject.hpp"

// MYT-757: which file of a compiled package a project gets, of several places
// and versions. The registry is that of the test's own home folder.
namespace tests::testSuite
{
    using namespace testFramework;
    namespace fs = std::filesystem;

    namespace
    {
        const std::string kBuilt = "Build succeeded";

        // The program prints the version of Tool that it was given.
        class ToolProject
        {
        public:
            explicit ToolProject(const std::string& name)
                : files(name, {{"app/src/Main.mt", "import lib \"Tool\";\nprint(\"Tool \" + tool() + \".\");\n"}})
            {
            }

            // Builds that version of Tool, and copies it to `places`.
            void provide(const std::string& version, const std::vector<std::string>& places) const
            {
                files.add("tool/Tool.mtproj", "<Project Name=\"Tool\" Version=\"" + version + "\">\n"
                          "  <Source><Include>src/*.mt</Include></Source>\n  <Output Directory=\"build\" />\n</Project>\n");
                files.add("tool/src/Tool.mt", "function tool(): string { return \"" + version + "\"; }\n");
                requireText(files.mType("--build --lib", "tool/Tool.mtproj"), kBuilt, "mType --build --lib");
                for (const auto& place : places)
                {
                    fs::create_directories(files.path(place).parent_path());
                    fs::copy_file(files.path("tool/build/Tool.mtcLib"), files.path(place),
                                  fs::copy_options::overwrite_existing);
                }
            }

            static std::string inRegistry(const std::string& version)
            {
                return CommandLineProject::REGISTRY + "/Tool/" + version + "/Tool.mtcLib";
            }

            void provideInRegistry(const std::vector<std::string>& versions) const
            {
                for (const auto& version : versions) provide(version, {inRegistry(version)});
            }

            // `range` as it stands in the project file.
            void ask(const std::string& range) const
            {
                files.add("app/App.mtproj", "<Project Name=\"App\" Version=\"1.0.0\">\n"
                          "  <Source><Include>src/*.mt</Include></Source>\n  <Output Directory=\"build\" />\n"
                          "  <Dependencies>\n    <Package Name=\"Tool\" Version=\"" + range + "\" />\n"
                          "  </Dependencies>\n</Project>\n");
            }

            void requireVersion(const std::string& range, const std::string& version) const
            {
                ask(range);
                requireText(files.mType("", "app/src/Main.mt"), "Tool " + version + ".", "mType, Version " + range);
            }

            CommandLineProject files;
        };

        void checkRanges()
        {
            const ToolProject app("versions_registry");
            app.provideInRegistry({"1.0.0", "1.9.0", "1.10.0", "2.0.0", "3.0.0-rc.9", "3.0.0-rc.10", "0.1.0-beta"});
            const std::vector<std::pair<std::string, std::string>> ranges = {
                {"1.9.0", "1.9.0"}, {"=1.9.0", "1.9.0"}, {"1", "1.10.0"}, {"1.9", "1.9.0"}, {"1.x", "1.10.0"},
                {"^1.0.0", "1.10.0"}, {"^1", "1.10.0"}, {"~1.9", "1.9.0"}, {"&gt;=1.0.0 &lt;2.0.0", "1.10.0"},
                {"&gt;=1.0.0, &lt;1.10.0", "1.9.0"}, {"&lt;=1.9.0", "1.9.0"}, {"&gt;1.10.0", "2.0.0"},
                {"^0.9.0 || ^1.0.0", "1.10.0"}, {"*", "2.0.0"}, {"latest", "2.0.0"},
                {"&gt;=2.0.0", "2.0.0"}, {"3.0.0-rc.9", "3.0.0-rc.9"},  // a suffix: only the same text
                {"0.1.0-beta", "0.1.0-beta"},
            };
            for (const auto& [range, version] : ranges) app.requireVersion(range, version);
            requireText(app.files.mType("--build", "app/App.mtproj"), kBuilt, "mType --build");
            requireText(app.files.mType("", "app/build/src/Main.mtc"), "Tool 0.1.0-beta.", "mType Main.mtc");
            for (const std::string version : {"1.0.0", "1.9.0", "1.10.0", "2.0.0"})
            {
                fs::remove_all(app.files.path(CommandLineProject::REGISTRY + "/Tool/" + version));
            }
            app.requireVersion("*", "3.0.0-rc.10");  // there is no other
        }

        // The registry has no such version: the next place may have it.
        void checkPlaces()
        {
            const ToolProject app("versions_places");
            app.provideInRegistry({"2.0.0"});
            app.provide("1.1.0", {"app/libs/Tool.mtcLib"});
            app.requireVersion("^1.0.0", "1.1.0");
            app.provide("1.0.0", {"app/libs/Tool-1.0.0.mtcLib"});
            app.provide("1.2.0", {"app/libs/Tool-1.2.0.mtcLib"});
            app.provide("3.0.0", {"app/libs/Tool-3.0.0.mtcLib", "app/libs/Tool-Extra-1.9.0.mtcLib"});
            app.requireVersion("^1.0.0", "1.2.0");
            app.requireVersion("1.0.0", "1.0.0");
            app.requireVersion("1.1.0", "1.1.0");
            app.requireVersion("^3.0.0", "3.0.0");
            app.requireVersion("*", "2.0.0");

            app.ask("^4.0.0");
            const std::string missing = app.files.mType("--build", "app/App.mtproj");
            requireText(missing, "has 'Tool' 1.1.0; needed is 'Tool' ^4.0.0", "mType --build, ^4.0.0");
            fs::remove_all(app.files.path("app/libs"));
            const std::string none = app.files.mType("--build", "app/App.mtproj");
            requireText(none, "Library 'Tool' not found in a version that '^4.0.0' asks for", "mType --build, ^4.0.0");
            requireText(none, "/Tool/<version>'", "mType --build, ^4.0.0");
        }

        void checkRefusedRanges()
        {
            const ToolProject app("versions_refused");
            for (const std::string range : {"", "^", "^1.a", "~1..2", "&gt;=1.0.0 ||", "&lt;&gt;1.0.0", "=1.2.3.4", "1.*.3"})
            {
                app.ask(range);
                const std::string output = app.files.mType("--build", "app/App.mtproj");
                requireText(output, "Package version '", "mType --build, Version " + range);
                requireText(output, "App.mtproj:5:35\n", "mType --build, Version " + range);
                requireText(output, "accepted are 1.2.3, =1.2.3, 1.2, 1.x, ^1.2.3", "mType --build, Version " + range);
            }
        }

        // A .mtc takes a library from the next place when the first is damaged.
        void checkDamagedFile()
        {
            const ToolProject app("versions_damaged");
            const std::string usersLibrary = CommandLineProject::HOME + "/.mtype/libs/Tool.mtcLib";
            app.provide("1.0.0", {"app/libs/Tool.mtcLib", usersLibrary});
            app.ask("1.0.0");
            requireText(app.files.mType("--build", "app/App.mtproj"), kBuilt, "mType --build");
            app.files.add("app/libs/Tool.mtcLib", "not a library");
            requireText(app.files.mType("", "app/build/src/Main.mtc"), "Tool 1.0.0.", "mType Main.mtc, a damaged library");

            fs::remove(app.files.path(usersLibrary));
            const std::string output = app.files.mType("", "app/build/src/Main.mtc");
            requireText(output, "Library 'Tool' 1.0.0, which the program was compiled with, was not found", "mType Main.mtc");
            requireText(output, "Found instead:\n    Could not load library file ", "mType Main.mtc");
        }

        // The same for a script and a build, among the versions of one place.
        void checkDamagedVersion()
        {
            const ToolProject app("versions_damaged_newer");
            app.provide("1.2.0", {"app/libs/Tool.mtcLib"});
            app.files.add("app/libs/Tool-1.5.0.mtcLib", "not a library");
            app.requireVersion("^1.0.0", "1.2.0");
            requireText(app.files.mType("--build", "app/App.mtproj"), kBuilt, "mType --build");
            requireText(app.files.mType("", "app/build/src/Main.mtc"), "Tool 1.2.0.", "mType Main.mtc");

            app.ask("^1.3.0");
            const std::string output = app.files.mType("--build", "app/App.mtproj");
            requireText(output, "Could not load library file ", "mType --build, ^1.3.0");
            requireText(output, "Tool-1.5.0.mtcLib: Invalid .mtcLib file: bad magic number", "mType --build, ^1.3.0");
            requireText(output, "has 'Tool' 1.2.0; needed is 'Tool' ^1.3.0", "mType --build, ^1.3.0");
        }

        // And for a library that another one, loaded by the program, needs.
        void checkDamagedDependency()
        {
            const ToolProject app("versions_damaged_needed");
            app.provide("1.2.0", {"user/libs/Tool.mtcLib", "app/libs/Tool.mtcLib"});
            app.files.add("user/User.mtproj", "<Project Name=\"User\" Version=\"1.0.0\">\n"
                          "  <Source><Include>src/*.mt</Include></Source>\n  <Output Directory=\"build\" />\n"
                          "  <Dependencies><Package Name=\"Tool\" Version=\"^1.0.0\" /></Dependencies>\n</Project>\n");
            app.files.add("user/src/User.mt", "import lib \"Tool\";\nfunction useTool(): string { return \"used \" + tool(); }\n");
            requireText(app.files.mType("--build --lib", "user/User.mtproj"), kBuilt, "mType --build --lib");
            fs::copy_file(app.files.path("user/build/User.mtcLib"), app.files.path("app/User.mtcLib"));
            app.files.add("app/App.mtproj", "<Project Name=\"App\" Version=\"1.0.0\">\n"
                          "  <Source><Include>src/*.mt</Include></Source>\n  <Imports><SearchPath>" +
                          fs::absolute("mType/tests/testFiles/lib").generic_string() + "</SearchPath></Imports>\n</Project>\n");
            app.files.add("app/Load.mt", "import * from \"reflect/Library.mt\";\nLibrary::load(\"" + app.files.path("app/User.mtcLib").generic_string() + "\");\n"
                          "print(\"loaded \" + Library::getLoaded()[1].getName());\n");

            app.files.add("app/libs/Tool-1.5.0.mtcLib", "not a library");
            requireText(app.files.mType("", "app/Load.mt"), "loaded Tool", "mType Load.mt");
            fs::remove(app.files.path("app/libs/Tool.mtcLib"));
            const std::string output = app.files.mType("", "app/Load.mt");
            requireText(output, "Transitive dependency 'Tool' not found", "mType Load.mt");
            requireText(output, "Tool-1.5.0.mtcLib: Invalid .mtcLib file: bad magic number", "mType Load.mt");
        }
    }

    void LibraryTestSuite::setupPackageVersionTests()
    {
        const auto add = [this](const std::string& name, void (*check)()) {
            addCallbackTest("MYT-757 " + name, "", [check](services::ScriptAPI&) { check(); });
        };
        add("A range gets the highest version of the registry that is in it", checkRanges);
        add("A version that the registry does not have comes from the next place", checkPlaces);
        add("A range of no known form is an error in the project file", checkRefusedRanges);
        add("A damaged library is passed over for a whole one", checkDamagedFile);
        add("A damaged version is passed over for a whole one", checkDamagedVersion);
        add("A damaged library that another one needs is passed over", checkDamagedDependency);
    }
}
