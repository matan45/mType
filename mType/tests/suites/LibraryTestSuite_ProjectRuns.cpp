#include "LibraryTestSuite.hpp"

#include <algorithm>
#include <exception>
#include <filesystem>
#include <stdexcept>
#include <string>

#include "../testFramework/CommandLineProject.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../util/LibraryImportMessage.hpp"
#include "../../vm/bytecode/BytecodeProgram.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-757: what a script, a build and a host find in a project with a compiled
// package, and what a host keeps of a program.
namespace tests::testSuite
{
    using namespace testFramework;
    namespace fs = std::filesystem;

    namespace
    {
        const std::string kShapes = "interface Shape { function area(): int; }\n"
                                    "class Square implements Shape {\n    private int side;\n"
                                    "    public constructor(int side) { this.side = side; }\n"
                                    "    public function area(): int { return this.side * this.side; }\n}\n";
        const std::string kUse = "import lib \"Shapes\";\nprint(\"area \" + new Square(3).area());\n";

        // The library Shapes in the libs of the app, whose program is `main`.
        class ShapesApp
        {
        public:
            ShapesApp(const std::string& name, const std::string& main)
                : files(name, {{"shapes/Shapes.mtproj", projectText("Shapes", "")}, {"shapes/src/Shapes.mt", kShapes},
                               {"app/App.mtproj", projectText("App", "<Package Name=\"Shapes\" Version=\"1.0.0\" />")},
                               {"app/src/Main.mt", main}})
            {
                installLibrary();
            }

            void installLibrary() const
            {
                build("--build --lib", "shapes/Shapes.mtproj");
                fs::create_directories(files.path("app/libs"));
                fs::copy_file(files.path("shapes/build/Shapes.mtcLib"), files.path("app/libs/Shapes.mtcLib"),
                              fs::copy_options::overwrite_existing);
            }

            void build(const std::string& options, const std::string& project) const
            {
                requireText(files.mType(options, project), "Build succeeded", "mType " + options);
            }

            static std::string projectText(const std::string& name, const std::string& packages)
            {
                const std::string library = fs::absolute("mType/tests/testFiles/lib").generic_string();
                return "<Project Name=\"" + name + "\" Version=\"1.0.0\">\n"
                       "  <Source><Include>src/*.mt</Include></Source>\n  <Output Directory=\"build\" />\n"
                       "  <Imports><SearchPath>" + library + "</SearchPath></Imports>\n"
                       "  <Dependencies>" + packages + "</Dependencies>\n</Project>\n";
            }

            CommandLineProject files;
        };

        // A script needs only the packages that it imports; a build, and a .mtc
        // of the project, all of them.
        void checkMissingPackage()
        {
            const ShapesApp app("project_missing", kUse);
            app.files.add("app/App.mtproj", ShapesApp::projectText("App", "<Package Name=\"Gone\" Version=\"1.0.0\" />"
                                                                          "<Package Name=\"Shapes\" Version=\"1.0.0\" />"));
            const std::string run = app.files.mType("", "app/src/Main.mt");
            requireText(run, "area 9\n", "mType Main.mt");
            requireText(run, "going on without package 'Gone' of project 'App': Library 'Gone' not found", "mType Main.mt");
            requireText(app.files.mType("--compile", "app/src/Main.mt"), "Successfully compiled", "mType --compile");
            requireText(app.files.mType("", "app/src/Main.mtc"), "area 9\n", "mType Main.mtc");

            const std::string built = app.files.mType("--build", "app/App.mtproj");
            requireText(built, "Library 'Gone' not found", "mType --build");
            requireNoText(built, "'Shapes'", "mType --build");

            app.files.add("app/src/Main.mt", "import lib \"Shapes\";\nimport lib \"Gone\";\n");
            const std::string imported = app.files.mType("", "app/src/Main.mt");
            requireText(imported, "Cannot import library 'Gone': Library 'Gone' not found", "mType Main.mt");
            requireText(imported, "Main.mt:2:", "mType Main.mt");
        }

        void checkInterfaceFiles()
        {
            const ShapesApp app("project_files", "import lib \"Shapes\";\nimport * from \"reflect/Class.mt\";\n"
                "import * from \"primitives/String.mt\";\n"
                "interface Local { function f(): int; }\n"
                "function show(string name, string file): void {\n"
                "    print(name + \" \" + Class::forName(name).getSourceFile().endsWith(file));\n}\n"
                "show(\"Local\", \"/app/src/Main.mt\");\nshow(\"Shape\", \"/shapes/src/Shapes.mt\");\n"
                "show(\"Square\", \"/shapes/src/Shapes.mt\");\n");
            const std::string known = "Local true\nShape true\nSquare true\n";
            app.build("--build", "app/App.mtproj");
            for (const std::string file : {"app/src/Main.mt", "app/build/src/Main.mtc"})
            {
                requireText(app.files.mType("", file), known, "mType " + file);
                requireText(app.files.mType("--no-jit", file), known, "mType --no-jit " + file);
            }
        }

        void checkScriptClasses()
        {
            const ShapesApp app("project_script_classes", "import lib \"Shapes\";\n@Script\nclass Enemy extends Square {\n"
                "    public constructor() : super(4) { }\n"
                "    public function onStart(): void { print(\"started \" + this.area()); }\n"
                "    public function onUpdate(float deltaTime): void { }\n    public function onDestroy(): void { }\n}\n");
            const std::string found = app.files.mType("--find-script-classes", "app/src/Main.mt");
            requireText(found, "Class: Enemy", "mType --find-script-classes");
            requireText(found, "Total @Script annotated classes: 1", "mType --find-script-classes");
            const std::string used = app.files.mType("--test-script-objects", "app/src/Main.mt");
            requireText(used, "started 16", "mType --test-script-objects");
            requireText(used, "onStart() returned OK", "mType --test-script-objects");
        }

        // Compiling allows it, so counting the files a run starts with does too.
        void checkOutsideImport()
        {
            const ShapesApp app("project_outside", "import * from \"../../common/Shared.mt\";\n"
                                                   "import * from \"./Part.mt\";\nprint(Shared::n() + Part::n());\n");
            app.files.add("common/Shared.mt", "class Shared { public static function n(): int { return 40; } }\n");
            app.files.add("app/src/Part.mt", "class Part { public static function n(): int { return 2; } }\n");
            const std::string built = app.files.mType("--build", "app/App.mtproj");
            requireText(built, "Build succeeded", "mType --build");
            requireText(built, "Compiled: 2 files\n  Written:  1 .mtc", "mType --build");
            requireText(app.files.mType("", "app/build/src/Main.mtc"), "42\n", "mType Main.mtc");
        }

        std::string errorOf(services::ScriptInterpreter& host, void (services::ScriptInterpreter::*run)(const std::string&),
                            const fs::path& file)
        {
            try
            {
                (host.*run)(file.string());
            }
            catch (const std::exception& e)
            {
                return e.what();
            }
            return "no error";
        }

        void checkNextScript()
        {
            const ShapesApp app("project_next", kUse);
            app.files.add("alone/Alone.mt", kUse);
            services::ScriptInterpreter host;
            const auto run = [&](const std::string& file) {
                host.tryLoadAmbientProject(app.files.path(file).string());
                return errorOf(host, &services::ScriptInterpreter::runScript, app.files.path(file));
            };
            requireText(run("app/src/Main.mt"), "no error", "a script of the project");
            requireText(run("alone/Alone.mt"), util::NO_PROJECT_HAS_PACKAGE, "a script without a project after it");
        }

        // The VM keeps pointing to a program that did not get to run.
        void requireProgram(const services::ScriptInterpreter& host, const std::string& className)
        {
            const auto* program = host.getVM()->getProgram();
            if (!program) throw std::runtime_error("the VM has no program");
            const auto& classes = program->getClasses();
            const bool found = std::any_of(classes.begin(), classes.end(),
                                           [&](const auto& metadata) { return metadata.name == className; });
            if (!found) throw std::runtime_error("the program is gone");
        }

        void checkFailedStart()
        {
            const ShapesApp app("project_failed", kUse + "class Own { public constructor() { } }\n");
            app.build("--build", "app/App.mtproj");
            const fs::path compiled = app.files.path("app/build/src/Main.mtc");

            // Another build of the library, which the program cannot load.
            app.files.add("shapes/src/Shapes.mt", kShapes + "class Own { public int x; public constructor() { this.x = 1; } }\n");
            app.installLibrary();
            fs::create_directories(compiled.parent_path() / "libs");
            fs::copy_file(app.files.path("app/libs/Shapes.mtcLib"), compiled.parent_path() / "libs/Shapes.mtcLib");
            services::ScriptInterpreter host;
            requireText(errorOf(host, &services::ScriptInterpreter::runCompiledBytecode, compiled),
                        "class 'Own' is declared by the program", "a library that clashes");
            requireProgram(host, "Own");
        }
    }

    void LibraryTestSuite::setupProjectRunTests()
    {
        const auto add = [this](const std::string& name, void (*check)()) {
            addCallbackTest("MYT-757 " + name, "", [check](services::ScriptAPI&) { check(); });
        };
        add("The source file of an interface is known", checkInterfaceFiles);
        add("The script class commands have the packages of the project", checkScriptClasses);
        add("--build of a project that imports a file outside it", checkOutsideImport);
        add("A script runs with the packages that are there", checkMissingPackage);
        add("A script without a project after one with a project", checkNextScript);
        add("The program of a run that fails before it starts stays readable", checkFailedStart);
    }
}
