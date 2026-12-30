#include "LibraryTestSuite.hpp"

#include <cstdint>
#include <exception>
#include <filesystem>
#include <stdexcept>
#include <string>

#include "../testFramework/CommandLineProject.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"

// MYT-757: a script and a compiled program of a project have the packages that
// the project lists, as its executable has.
namespace tests::testSuite
{
    using namespace testFramework;
    namespace fs = std::filesystem;

    namespace
    {
        std::string projectText(const std::string& name, const std::string& version, const std::string& packages = "",
                                const std::string& searchPath = "")
        {
            return "<Project Name=\"" + name + "\" Version=\"" + version + "\">\n"
                   "  <Source><Include>src/*.mt</Include></Source>\n  <Output Directory=\"build\" />\n"
                   "  <Imports>" + (searchPath.empty() ? "" : "<SearchPath>" + searchPath + "</SearchPath>") + "</Imports>\n"
                   "  <Dependencies>" + packages + "</Dependencies>\n</Project>\n";
        }

        std::string package(const std::string& name, const std::string& version)
        {
            return "<Package Name=\"" + name + "\" Version=\"" + version + "\" />";
        }

        const std::string kBase = "class Basis {\n    public int b;\n    public constructor(int b) { this.b = b; }\n"
                                  "    public function twice(): int { return this.b * 2; }\n}\n";
        const std::string kCells = "import lib \"Basis\";\nclass Cell extends Basis {\n    public static int made = 100;\n"
                                   "    public constructor(int v) : super(v) { Cell::made = Cell::made + 1; }\n"
                                   "    public function show(): string { return \"cell \" + this.twice(); }\n}\n"
                                   "function cellSum(int a, int b): int { return a + b; }\n";
        // The class of the program extends the package's; the loop is hot
        // enough for on-stack replacement.
        const std::string kProgram = "import lib \"Cells\";\n"
                                     "class Mine extends Cell { public constructor() : super(4) { } }\n"
                                     "@EntryPoint\nclass App {\n    public static function main(string[] args): void {\n"
                                     "        int t = 0;\n        for (int i = 0; i < 5000; i++) { t = t + cellSum(i, 1); }\n"
                                     "        print(\"sum \" + t);\n        print(new Mine().show());\n"
                                     "        print(\"made \" + Cell::made);\n    }\n}\n";
        const std::string kPrinted = "sum 12502500\ncell 8\nmade 101\n";

        // Basis <- Cells <- app, with both libraries in the libs of the app.
        class PackagedApp
        {
        public:
            explicit PackagedApp(const std::string& name, const std::string& version = "1.0.0")
                : projects(name, {{"basis/Basis.mtproj", projectText("Basis", "1.0.0")}, {"basis/src/Basis.mt", kBase},
                                  {"cells/Cells.mtproj", projectText("Cells", "1.0.0", package("Basis", "1.0.0"))},
                                  {"cells/src/Cells.mt", kCells},
                                  {"app/App.mtproj", projectText("App", "1.0.0", package("Cells", version))},
                                  {"app/src/Main.mt", kProgram + "App::main(new string[0]);\n"}})
            {
                install("basis/Basis.mtproj", "basis/build/Basis.mtcLib", {"cells/libs", "app/libs"});
                install("cells/Cells.mtproj", "cells/build/Cells.mtcLib", {"app/libs"});
            }

            void install(const std::string& project, const std::string& library, const std::vector<std::string>& folders)
            {
                requireText(projects.mType("--build --lib", project), "Build succeeded", "mType --build --lib");
                for (const auto& folder : folders)
                {
                    fs::create_directories(projects.path(folder));
                    fs::copy(projects.path(library), projects.path(folder), fs::copy_options::overwrite_existing);
                }
            }

            CommandLineProject projects;
        };

        void checkEveryWayToRun()
        {
            const PackagedApp app("packages_run");
            for (const std::string tier : {"", "--no-jit", "--jit-threshold=2 --osr-threshold=3"})
            {
                requireText(app.projects.mType(tier, "app/src/Main.mt"), kPrinted, "mType " + tier + " Main.mt");
            }
            requireText(app.projects.mType("--compile", "app/src/Main.mt"), "Successfully compiled", "mType --compile");
            requireText(app.projects.mType("--build", "app/App.mtproj"), "Build succeeded", "mType --build");
            for (const std::string file : {"app/src/Main.mtc", "app/build/src/Main.mtc"})
            {
                for (const std::string options : {"", "--no-jit", "--run-cached", "--jit-threshold=2 --osr-threshold=3"})
                {
                    requireText(app.projects.mType(options, file), kPrinted, "mType " + options + " " + file);
                }
            }
        }

        // The folder of the .mtc, with a libs beside it, is all a program needs.
        void checkMovedProgram()
        {
            const PackagedApp app("packages_moved");
            requireText(app.projects.mType("--build", "app/App.mtproj"), "Build succeeded", "mType --build");
            fs::create_directories(app.projects.path("moved"));
            fs::copy_file(app.projects.path("app/build/src/Main.mtc"), app.projects.path("moved/Main.mtc"));
            const std::string missing = app.projects.mType("", "moved/Main.mtc");
            requireText(missing, "Library 'Basis' 1.0.0, which the program was compiled with, was not found", "mType Main.mtc");
            requireText(missing, "Put Basis.mtcLib into a 'libs' folder beside the program", "mType Main.mtc");
            requireNoText(missing, "sum", "mType Main.mtc");

            fs::copy(app.projects.path("app/libs"), app.projects.path("moved/libs"));
            requireText(app.projects.mType("", "moved/Main.mtc"), kPrinted, "mType Main.mtc with libs");

            app.projects.add("cells/src/Cells.mt", kCells + "class Added { }\n");
            requireText(app.projects.mType("--build --lib", "cells/Cells.mtproj"), "Build succeeded", "mType --build --lib");
            const auto replaceCells = [&app] {
                fs::copy(app.projects.path("cells/build/Cells.mtcLib"), app.projects.path("moved/libs"),
                         fs::copy_options::overwrite_existing);
            };
            replaceCells();
            const std::string rebuilt = app.projects.mType("", "moved/Main.mtc");
            requireText(rebuilt, "has changed since the program was compiled with it", "mType Main.mtc, another build");
            requireText(rebuilt, kPrinted, "mType Main.mtc, another build");

            app.projects.add("cells/Cells.mtproj", projectText("Cells", "2.0.0", package("Basis", "1.0.0")));
            requireText(app.projects.mType("--build --lib", "cells/Cells.mtproj"), "Build succeeded", "mType --build --lib");
            replaceCells();
            const std::string other = app.projects.mType("", "moved/Main.mtc");
            requireText(other, "Library 'Cells' 1.0.0, which the program was compiled with, was not found", "mType, 2.0.0");
            requireText(other, "2.0.0", "mType Main.mtc, version 2.0.0");
        }

        // The executable has the library a package needs too.
        void checkExecutable()
        {
            const PackagedApp app("packages_exe");
            app.projects.add("app/src/Main.mt", kProgram);
            requireText(app.projects.mType("--build --exe", "app/App.mtproj"), "Build succeeded", "mType --build --exe");
            if (!app.projects.has("app/build/libs/Basis.mtcLib")) throw std::runtime_error("no Basis.mtcLib beside the exe");
            requireText(app.projects.runBuilt("app/build/App"), kPrinted, "the program");
            fs::remove(app.projects.path("app/build/libs/Basis.mtcLib"));
            requireText(app.projects.runBuilt("app/build/App"), "Library 'Basis' 1.0.0", "the program without a library");
        }

        // Of several versions, the one in the lock file, also beside the
        // executable; a scoped name has a folder there.
        void checkPinnedExecutable()
        {
            const std::string cart = "@shop/cart";
            const CommandLineProject projects("packages_pinned", {
                {"app/App.mtproj", projectText("App", "1.0.0", package(cart, "&gt;=1.0.0"))},
                {"app/mtproj.lock", "{\"version\": 1, \"packages\": {\"" + cart + "\": {\"version\": \"1.0.0\"}}}"},
                {"app/src/Main.mt", "import lib \"" + cart + "\";\n@EntryPoint\nclass App {\n"
                                    "    public static function main(string[] args): void { print(\"cart \" + cart()); }\n}\n"}});
            for (const std::string version : {"1.0.0", "2.0.0"})
            {
                projects.add("lib/Lib.mtproj", projectText(cart, version));
                projects.add("lib/src/Lib.mt", "function cart(): string { return \"" + version + "\"; }\n");
                requireText(projects.mType("--build --lib", "lib/Lib.mtproj"), "Build succeeded", "mType --build --lib");
                fs::create_directories(projects.path("app/libs/@shop"));
                fs::copy_file(projects.path("lib/build/@shop/cart.mtcLib"),
                              projects.path("app/libs/@shop/cart-" + version + ".mtcLib"));
            }
            fs::copy_file(projects.path("app/libs/@shop/cart-2.0.0.mtcLib"), projects.path("app/libs/@shop/cart.mtcLib"));
            requireText(projects.mType("--build --exe", "app/App.mtproj"), "Build succeeded", "mType --build --exe");
            fs::remove_all(projects.path("app/libs"));
            requireText(projects.runBuilt("app/build/App"), "cart 1.0.0\n", "the program");
        }

        // Cells was compiled with the Basis that was there before.
        void checkRebuiltPackage()
        {
            PackagedApp app("packages_rebuilt");
            app.projects.add("app/src/Second.mt", "import lib \"Cells\";\nprint(cellSum(1, 2));\n");
            app.projects.add("basis/src/Basis.mt", kBase + "class Added { }\n");
            app.install("basis/Basis.mtproj", "basis/build/Basis.mtcLib", {"cells/libs", "app/libs"});
            const std::string note = "has changed since library 'Cells' was compiled with it: build library 'Cells' again";

            const std::string built = app.projects.mType("--build", "app/App.mtproj");
            requireText(built, "Build succeeded", "mType --build");
            requireText(built, note, "mType --build");
            requireNoText(built.substr(built.find(note) + note.size()), note, "mType --build, a second time");
            const std::string run = app.projects.mType("", "app/src/Main.mt");
            requireText(run, note, "mType Main.mt");
            requireText(run, kPrinted, "mType Main.mt");
            const std::string cells = app.projects.path("app/libs/Cells.mtcLib").generic_string();
            app.projects.add("alone/Load.mt", "loadLibrary(\"" + cells + "\");\nprint(\"loaded\");\n");
            const std::string loaded = app.projects.mType("", "alone/Load.mt");
            requireText(loaded, note, "loadLibrary()");
            requireText(loaded, "loaded\n", "loadLibrary()");

            app.install("cells/Cells.mtproj", "cells/build/Cells.mtcLib", {"app/libs"});
            requireNoText(app.projects.mType("--build", "app/App.mtproj"), "has changed", "mType --build, Cells built again");
        }

        // Whoever fills the folder a program is started in must not choose its
        // code.
        void checkCurrentFolder()
        {
            PackagedApp app("packages_current");
            app.projects.add("app/src/Main.mt", kProgram);
            requireText(app.projects.mType("--build --exe", "app/App.mtproj"), "Build succeeded", "mType --build --exe");
            requireText(app.projects.mType("--compile", "app/src/Main.mt"), "Successfully compiled", "mType --compile");
            for (const std::string folder : {"moved", "started"}) fs::create_directories(app.projects.path(folder));
            fs::copy_file(app.projects.path("app/src/Main.mtc"), app.projects.path("moved/Main.mtc"));
            fs::copy(app.projects.path("app/libs"), app.projects.path("started/libs"));
            fs::remove_all(app.projects.path("app/build/libs"));
            fs::copy_file(app.projects.path("app/libs/Cells.mtcLib"), app.projects.path("moved/Cells.mtcLib"));
            app.projects.add("moved/Load.mt", "loadLibrary(\"" + app.projects.path("moved/Cells.mtcLib").generic_string() +
                                                  "\");\nprint(\"loaded\");\n");

            app.projects.startIn("started");
            requireText(app.projects.mType("", "moved/Main.mtc"), "Library 'Basis' 1.0.0", "mType Main.mtc");
            requireText(app.projects.runBuilt("app/build/App"), "Library 'Basis' 1.0.0", "the program");
            requireText(app.projects.mType("", "moved/Load.mt"), "Transitive dependency 'Basis' not found", "loadLibrary()");

            // Beside the program is the place, also for what it loads.
            fs::create_directories(app.projects.path("moved/libs"));
            fs::copy_file(app.projects.path("app/libs/Basis.mtcLib"), app.projects.path("moved/libs/Basis.mtcLib"));
            requireText(app.projects.mType("", "moved/Load.mt"), "loaded\n", "loadLibrary() with libs");
        }

        void checkImportNames()
        {
            const PackagedApp app("packages_names");
            app.projects.add("app/src/Main.mt", "\n  import lib \"Cell\";\nprint(1);\n");
            for (const std::string options : {"", "--compile"})
            {
                const std::string output = app.projects.mType(options, "app/src/Main.mt");
                requireText(output, "Cannot import library 'Cell'", "mType " + options);
                requireText(output, "Main.mt:2:", "mType " + options);
            }
            requireText(app.projects.mType("--build", "app/App.mtproj"), "Cannot import library 'Cell'", "mType --build");
        }

        void checkVersions()
        {
            const PackagedApp app("packages_versions", "2.0.0");
            requireText(app.projects.mType("--build", "app/App.mtproj"), "needed is 'Cells' 2.0.0", "mType --build");
            app.projects.add("app/App.mtproj", projectText("App", "1.0.0", package("Cells", ">=1.0.0 &lt;2.0.0")));
            requireText(app.projects.mType("--build", "app/App.mtproj"), "Build succeeded", "mType --build, a range");
        }

        void checkProjectNames()
        {
            const CommandLineProject project("project_names", {{"src/Main.mt", "print(1);\n"}});
            const auto refused = [&project](const std::string& name, const std::string& version, const std::string& reason) {
                project.add("app.mtproj", projectText(name, version));
                const std::string output = project.mType("--build --lib", "app.mtproj");
                requireText(output, reason, "mType --build --lib, " + name + " " + version);
                requireText(output, "app.mtproj:1:", "mType --build --lib, " + name + " " + version);
            };
            for (const std::string name : {"a:b", "a/b", "../up", "..", "CON", "nul.txt", "COM1", "lib.", "lib ", " lib",
                                           "a|b", "what?", "@/x", "@scope/", "@scope/a/b", "@scope/PRN"})
            {
                refused(name, "1.0.0", "Project name '" + name + "'");
            }
            for (const std::string version : {"1:0", "../../x", "1/0", "1.0."}) refused("lib", version, "Project version '" + version + "'");
            for (const std::string name : {"My App 2.0", "@scope/lib", "CONSOLE", "a.b", "L\xC3\xA4nge"})
            {
                project.add("app.mtproj", projectText(name, "1.0.0-beta+2"));
                requireText(project.mType("--build --lib", "app.mtproj"), "Build succeeded", "mType --build --lib, " + name);
            }
            requireText(project.mType("--init a:b", "src/*.mt"), "Project name 'a:b' has ':'", "mType --init a:b");
            requireText(project.mType("--init-workspace a:b", ""), "Workspace name 'a:b' has ':'", "mType --init-workspace a:b");
            project.add("app.mtproj", projectText("app", "1.0.0", package("../up/Up", "1.0.0")));
            requireText(project.mType("--build", "app.mtproj"), "Package name '../up/Up'", "mType --build, a package");
        }

        // A run of B or of Main needs nothing else; Main has what Shared has.
        void checkWrittenFiles()
        {
            const CommandLineProject project("written_files", {
                {"app.mtproj", projectText("app", "1.0.0")},
                {"src/Shared.mt", "class Shared { public static function n(): int { return 1; } }\n"},
                {"src/Main.mt", "import * from \"./Shared.mt\";\nimport * from \"./Runs.mt\";\nprint(Shared::n());\n"},
                {"src/Runs.mt", "import * from \"./Shared.mt\";\nprint(\"runs \" + Shared::n());\n"},
                {"src/Alone.mt", "class Alone { public constructor() {} }\n"}});
            project.add("build/src/Shared.mtc", "from an older build");
            const std::string built = project.mType("--build", "app.mtproj");
            requireText(built, "Compiled: 4 files\n  Written:  3 .mtc", "mType --build");
            requireText(built, "No .mtc for " + fs::canonical(project.path("src/Shared.mt")).string() +
                                   ": the files that import it have it\n", "mType --build");
            requireNoText(built, "Shared.mtc", "mType --build");
            requireText(built, "Written: " + fs::canonical(project.path("build/src/Main.mtc")).string() + " (", "mType --build");
            for (const std::string name : {"Main", "Runs", "Alone"})
            {
                if (!project.has("build/src/" + name + ".mtc")) throw std::runtime_error("no " + name + ".mtc");
            }
            if (project.has("build/src/Shared.mtc")) throw std::runtime_error("Shared.mtc was written, or is still there");
            requireText(project.mType("", "build/src/Main.mtc"), "runs 1\n1\n", "mType Main.mtc");

            project.add("all.mtworkspace", "<Workspace Name=\"all\" Version=\"1.0.0\">\n"
                                           "  <Members><Member Path=\".\" /></Members>\n</Workspace>\n");
            const std::string all = project.mType("--build", "all.mtworkspace");
            requireText(all, "Workspace build succeeded", "mType --build all.mtworkspace");
            requireText(all, "Shared.mt: the files that import it have it\n", "mType --build all.mtworkspace");
            requireNoText(all, "Shared.mtc", "mType --build all.mtworkspace");
        }

        // As a game that loads its scripts again: the packages stay loaded, and
        // the new program runs with them.
        void checkReload()
        {
            PackagedApp app("packages_reload");
            const auto program = [&app](const std::string& factor) {
                app.projects.add("app/src/Main.mt", "import lib \"Cells\";\n"
                    "class Mine extends Cell { public constructor() : super(4) { } }\n"
                    "function run(): int {\n    int t = 0;\n"
                    "    for (int i = 0; i < 3000; i++) { t = t + cellSum(new Mine().twice(), " + factor + "); }\n"
                    "    return t;\n}\n");
            };
            const auto requireRun = [](services::ScriptInterpreter& host, int64_t expected, const std::string& what) {
                for (int i = 0; i < 2; ++i)
                {
                    const value::Value result = host.callFunction("run");
                    if (!value::isInt(result) || value::asInt(result) != expected) throw std::runtime_error(what);
                }
            };
            const std::string script = app.projects.path("app/src/Main.mt").string();
            const std::string compiled = app.projects.path("app/src/Main.mtc").string();
            services::ScriptInterpreter host;
            services::ScriptInterpreter compiledHost;
            for (const int factor : {1, 2, 1})
            {
                program(std::to_string(factor));
                host.tryLoadAmbientProject(script);
                host.parseAndRegisterClasses(script);
                requireRun(host, 3000 * (8 + factor), "the script, factor " + std::to_string(factor));
                requireText(app.projects.mType("--compile", "app/src/Main.mt"), "Successfully compiled", "mType --compile");
                compiledHost.loadCompiledBytecode(compiled);
                requireRun(compiledHost, 3000 * (8 + factor), "the .mtc, factor " + std::to_string(factor));
            }

            app.projects.add("cells/Cells.mtproj", projectText("Cells", "2.0.0", package("Basis", "1.0.0")));
            app.install("cells/Cells.mtproj", "cells/build/Cells.mtcLib", {"app/libs"});
            app.projects.add("app/App.mtproj", projectText("App", "1.0.0", package("Cells", "2.0.0")));
            requireText(app.projects.mType("--compile", "app/src/Main.mt"), "Successfully compiled", "mType --compile");
            try
            {
                compiledHost.loadCompiledBytecode(compiled);
            }
            catch (const std::exception& e)
            {
                requireText(e.what(), "needs library 'Cells' 2.0.0, but 1.0.0 is loaded", "loadCompiledBytecode");
                return;
            }
            throw std::runtime_error("a program ran with another version of its library");
        }

        const std::string kKept = "class Kept {\n    public Class c; public Field f; public Method m; public Constructor k;\n"
                                  "    public Library lib;\n    public constructor() { }\n}\n"
                                  "function fill(Kept kept, string path): void {\n    Library::load(path);\n"
                                  "    kept.c = Class::forName(\"Basis\");\n    kept.f = kept.c.getField(\"b\");\n"
                                  "    kept.m = kept.c.getMethod(\"twice\", 0);\n    kept.k = kept.c.getConstructor(1);\n"
                                  "    kept.lib = Library::getLoaded()[1];\n    Library::unload(\"Basis\");\n}\n";

        std::string caught(const std::string& name, const std::string& use)
        {
            return "function " + name + "(Kept kept): string {\n    try { " + use + "; return \"no error\"; }\n"
                   "    catch (IllegalStateException e) { return e.getMessage(); }\n}\n"
                   "for (int i = 0; i < 200; i++) { " + name + "(kept); }\nprint(\"" + name + ": \" + " + name + "(kept));\n";
        }

        void checkKeptHandles()
        {
            const std::string imports = "import * from \"reflect/Class.mt\";\nimport * from \"reflect/Library.mt\";\n"
                                        "import * from \"exceptions/IllegalStateException.mt\";\n";
            const CommandLineProject projects("kept_handles", {
                {"basis/Basis.mtproj", projectText("Basis", "1.0.0")}, {"basis/src/Basis.mt", kBase},
                {"app/App.mtproj", projectText("App", "1.0.0", "", fs::absolute("mType/tests/testFiles/lib").generic_string())},
            });
            requireText(projects.mType("--build --lib", "basis/Basis.mtproj"), "Build succeeded", "mType --build --lib");
            projects.add("app/src/Main.mt", imports + kKept + "Kept kept = new Kept();\nfill(kept, \"" +
                             projects.path("basis/build/Basis.mtcLib").generic_string() + "\");\n" +
                             caught("className", "kept.c.getName()") + caught("fields", "kept.c.getFields()") +
                             caught("fieldType", "kept.f.getType()") + caught("method", "kept.m.getParameters()") +
                             caught("create", "kept.k.newInstance(new Object[1])") + "print(\"end\");\n");
            requireText(projects.mType("--compile", "app/src/Main.mt"), "Successfully compiled", "mType --compile");
            const std::string stale = ": Stale reflection handle: its class was unloaded\n";
            for (const std::string file : {"app/src/Main.mt", "app/src/Main.mtc"})
            {
                for (const std::string tier : {"--no-jit", "--jit-threshold=2 --osr-threshold=3"})
                {
                    requireText(projects.mType(tier, file),
                                "className" + stale + "fields" + stale + "fieldType" + stale + "method" + stale +
                                    "create" + stale + "end\n",
                                "mType " + tier + " " + file);
                }
            }
        }
    }

    void LibraryTestSuite::setupPackageTests()
    {
        const auto add = [this](const std::string& name, void (*check)()) {
            addCallbackTest("MYT-757 " + name, "", [check](services::ScriptAPI&) { check(); });
        };
        add("A script and its .mtc run with the packages of the project", checkEveryWayToRun);
        add("A .mtc names the libraries it needs", checkMovedProgram);
        add("An executable has the libraries its packages need", checkExecutable);
        add("An executable has the pinned version of a scoped package", checkPinnedExecutable);
        add("A library compiled with another build of its package is reported", checkRebuiltPackage);
        add("No library is taken from the current folder", checkCurrentFolder);
        add("A host loads a program with packages again", checkReload);
        add("import lib names a package of the project", checkImportNames);
        add("A package has the version the project asks for", checkVersions);
        add("The name of a project is a file name", checkProjectNames);
        add("--build writes the files a run starts with", checkWrittenFiles);
        add("A reflection object of an unloaded library raises IllegalStateException", checkKeptHandles);
    }
}
