#include "ReflectionTestSuite.hpp"
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include "../testFramework/InProcessLibraryConsumer.hpp"
#include "../testFramework/ParityRun.hpp"
#include "../../project/ProjectBuilder.hpp"
#include "../../project/ProjectConfig.hpp"
#include "../../project/ProjectConfigParser.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../util/StandardLibraryLocations.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-718: getClass() without an import of lib/reflect: where the library is
// looked for, and the errors when there is none, two of them, or a class with
// one of its names. The programs are written to a temporary folder, so the
// repository's own library is only found where a test puts it.
namespace tests::testSuite
{
    using namespace testFramework;
    using util::ScopedStandardLibraryLocations;
    using util::StandardLibraryLocations;
    namespace fs = std::filesystem;

    namespace
    {
        const std::string kLibrary = "mType/tests/testFiles/lib";
        const std::string kImportHint = "getClass() returns a Class: import lib/reflect/Class.mt to use it ";

        std::string libraryPath()
        {
            return fs::weakly_canonical(kLibrary).generic_string();
        }

        class TempFolder
        {
        public:
            TempFolder()
                : path(fs::weakly_canonical(fs::temp_directory_path()) /
                       ("myt718_" + std::to_string(std::random_device{}())))
            {
                cleanup.paths.push_back(path);
                fs::create_directories(path);
            }

            std::string write(const std::string& name, const std::string& text) const
            {
                const fs::path file = path / name;
                fs::create_directories(file.parent_path());
                std::ofstream(file, std::ios::binary) << text;
                return file.string();
            }

            std::string at(const std::string& name) const { return (path / name).generic_string(); }

            // A library that shows it was chosen: a program with a class
            // Marker gets the error that names this library's file.
            void writeMarkerLibrary(const std::string& folder) const
            {
                write(folder + "/reflect/Class.mt",
                      "class Class { private int _nativeHandle; }\nclass Marker {}\n");
            }

            RemoveOnExit cleanup;

        private:
            fs::path path;
        };

        StandardLibraryLocations nowhere()
        {
            return {};
        }

        StandardLibraryLocations fromEnvironment(const std::string& folder)
        {
            StandardLibraryLocations locations;
            locations.environment = folder;
            return locations;
        }

        void requireOutput(const std::string& what, const std::string& expected, const std::string& actual)
        {
            if (actual != expected)
            {
                throw std::runtime_error(what + ": expected [" + expected + "] but got [" + actual + "]");
            }
        }

        void requireError(const std::string& what, const std::string& expected, const std::function<void()>& run)
        {
            try
            {
                run();
            }
            catch (const std::exception& e)
            {
                const std::string message = e.what();
                if (message.find(expected) != std::string::npos) return;
                throw std::runtime_error(what + ": expected an error with [" + expected + "] but got [" + message + "]");
            }
            throw std::runtime_error(what + ": expected an error with [" + expected + "] but it ran");
        }

        // A direct run, as `mType script.mt` does it: with the .mtproj above
        // the script, if there is one.
        std::string runDirect(const std::string& script, bool jit)
        {
            std::ostringstream output;
            services::ScriptInterpreter interpreter;
            interpreter.getVM()->setJitEnabled(jit);
            interpreter.tryLoadAmbientProject(script);
            std::streambuf* previous = std::cout.rdbuf(output.rdbuf());
            try
            {
                interpreter.runScript(script);
            }
            catch (...)
            {
                std::cout.rdbuf(previous);
                throw;
            }
            std::cout.rdbuf(previous);
            return output.str();
        }

        std::string project(const std::string& name, const std::string& inside)
        {
            return "<Project Name=\"" + name + "\" Version=\"1.0.0\">\n"
                "  <Source><Include>src/**/*.mt</Include></Source>\n"
                "  <Output Directory=\"build\" />\n" + inside + "</Project>\n";
        }

        const std::string kPrintName = "class P { public constructor() {} }\nprint(new P().getClass().getName());\n";
        const std::string kMarkerProgram =
            "class Marker { public constructor() {} }\nprint(new Marker().getClass());\n";

        void requireChosen(const TempFolder& temp, const std::string& script, const std::string& folder, bool jit)
        {
            requireError("the library of " + folder,
                         "class 'Marker' has the name of a class of the reflection library ("
                             + temp.at(folder + "/reflect/Class.mt") + ") that getClass() at ",
                         [&] { runDirect(script, jit); });
        }

        // === where the library is looked for ===

        void checkRootOrder(services::ScriptInterpreter& interp)
        {
            const bool jit = interp.getVM()->isJitEnabled();
            const TempFolder temp;
            for (const char* folder : {"used", "searched", "aliased", "environment", "beside"})
            {
                temp.writeMarkerLibrary(folder);
            }
            temp.write("used/tools/Tool.mt", "class Tool {}\n");
            const std::string search = "<SearchPath>../searched</SearchPath>";
            const std::string alias = "<Alias Name=\"@std\" Path=\"../aliased\" />";
            temp.write("both/P.mtproj", project("P", "<Imports>" + search + alias + "</Imports>\n"));
            temp.write("alias/P.mtproj", project("P", "<Imports>" + alias + "</Imports>\n"));
            const std::string withProject = temp.write("both/src/Main.mt", kMarkerProgram);
            const std::string withAlias = temp.write("alias/src/Main.mt", kMarkerProgram);
            const std::string alone = temp.write("alone/Main.mt", kMarkerProgram);
            const std::string fromUsed = temp.write("Main.mt", "import * from \"used/tools/Tool.mt\";\n" + kMarkerProgram);

            StandardLibraryLocations locations;
            locations.environment = temp.at("environment");
            locations.besideExecutable = temp.at("beside");
            const ScopedStandardLibraryLocations scope(locations);
            requireChosen(temp, fromUsed, "used", jit);
            requireChosen(temp, withProject, "searched", jit);
            requireChosen(temp, withAlias, "aliased", jit);
            requireChosen(temp, alone, "environment", jit);
            locations.environment.reset();
            const ScopedStandardLibraryLocations onlyBeside(locations);
            requireChosen(temp, alone, "beside", jit);
        }

        // reflect/Class.mt and core/reflect/Class.mt; a file that is not
        // lib/reflect's Class.mt is passed over.
        void checkLayoutsAndDecoy(services::ScriptInterpreter& interp)
        {
            const bool jit = interp.getVM()->isJitEnabled();
            const TempFolder temp;
            const std::string script = temp.write("app/Main.mt", kPrintName);
            fs::create_directories(temp.at("mtypelib"));
            fs::copy(kLibrary, temp.at("mtypelib/core"), fs::copy_options::recursive);
            temp.write("decoy/reflect/Class.mt", "class Class { public int x; }\n");
            {
                const ScopedStandardLibraryLocations flat(fromEnvironment(libraryPath()));
                requireOutput("reflect/Class.mt", "P\n", runDirect(script, jit));
            }
            {
                const ScopedStandardLibraryLocations core(fromEnvironment(temp.at("mtypelib")));
                requireOutput("core/reflect/Class.mt", "P\n", runDirect(script, jit));
            }
            StandardLibraryLocations locations = fromEnvironment(temp.at("decoy"));
            locations.besideExecutable = libraryPath();
            const ScopedStandardLibraryLocations decoy(locations);
            requireOutput("after a decoy", "P\n", runDirect(script, jit));
        }

        // A library folder outside the project that the .mtproj names in
        // `imports`, on every way to run it. `classFile` is how a script
        // imports from it.
        void checkOutsideProject(services::ScriptInterpreter& interp, const std::string& imports,
                                 const std::string& classFile)
        {
            const bool jit = interp.getVM()->isJitEnabled();
            const ScopedStandardLibraryLocations scope(nowhere());
            const TempFolder temp;
            const std::string file = temp.write(
                "app/P.mtproj", project("P", "<Imports>" + imports + "</Imports>\n"));
            const std::string free = temp.write("app/src/Free.mt", kPrintName);
            const std::string written =
                temp.write("app/src/Written.mt", "import * from \"" + classFile + "\";\n"
                                                 "class Q { public constructor() {} }\n"
                                                 "print(new Q().getClass().getName());\n");
            requireOutput("direct run, no import", "P\n", runDirect(free, jit));
            requireOutput("direct run, written import", "Q\n", runDirect(written, jit));

            for (const auto& [script, name] : {std::pair{free, "P\n"}, std::pair{written, "Q\n"}})
            {
                const std::string mtc = temp.at("app/out.mtc");
                {
                    services::ScriptInterpreter compiler;
                    compiler.tryLoadAmbientProject(script);
                    compiler.compileToFile(script, mtc);
                }
                std::ostringstream output;
                std::streambuf* previous = std::cout.rdbuf(output.rdbuf());
                services::ScriptInterpreter runner;
                runner.getVM()->setJitEnabled(jit);
                runner.runCompiledBytecode(mtc);
                std::cout.rdbuf(previous);
                requireOutput("--compile", name, stripMtcLoaderBanner(output.str()));
            }
            project::ProjectBuilder().compileToProgram(*project::ProjectConfigParser().parse(file));
        }

        void checkSearchPathOutsideProject(services::ScriptInterpreter& interp)
        {
            checkOutsideProject(interp, "<SearchPath>" + libraryPath() + "</SearchPath>", "reflect/Class.mt");
        }

        void checkAliasOutsideProject(services::ScriptInterpreter& interp)
        {
            checkOutsideProject(interp, "<Alias Name=\"@std\" Path=\"" + libraryPath() + "\" />",
                                "@std/reflect/Class.mt");
        }

        // An alias opens its own folder, not the ones beside it.
        void checkAliasStaysContained(services::ScriptInterpreter& interp)
        {
            const TempFolder temp;
            const std::string file = temp.write(
                "app/P.mtproj", project("P", "<Imports><Alias Name=\"@shared\" Path=\"../shared\" /></Imports>\n"));
            const std::string script = temp.write(
                "app/src/Main.mt", "import * from \"@shared/Tool.mt\";\nprint(Tool::name());\n");
            temp.write("shared/Tool.mt",
                       "class Tool { public static function name(): string { return \"tool\"; } }\n");
            requireOutput("a relative alias", "tool\n", runDirect(script, interp.getVM()->isJitEnabled()));
            const auto built = project::ProjectBuilder().build(*project::ProjectConfigParser().parse(file));
            if (!built.success) throw std::runtime_error("--build: a relative alias means the project's folder");

            temp.write("shared/Tool.mt", "import * from \"../beside/Other.mt\";\nclass Tool {}\n");
            temp.write("beside/Other.mt", "class Other {}\n");
            const std::string escapes = "Import path escapes project root: ../beside/Other.mt";
            requireError("direct run", escapes, [&] { runDirect(script, false); });
            requireError("--build", escapes, [&] {
                project::ProjectBuilder().compileToProgram(*project::ProjectConfigParser().parse(file));
            });
        }

        // === no library ===

        void checkMissingLibrary(services::ScriptInterpreter& interp)
        {
            const bool jit = interp.getVM()->isJitEnabled();
            const ScopedStandardLibraryLocations scope(nowhere());
            const std::string spelled = kImportHint + "(import * from \"../../lib/reflect/Class.mt\";)";
            requireError("bare", spelled,
                         [&] { runDirect("mType/tests/testFiles/class/error/getClassWithoutReflectLib.mt", jit); });

            const TempFolder temp;
            const std::string looked = kImportHint
                + "(no standard library found; looked in the files the program imports, the project's search paths "
                  "and aliases, MTYPE_LIB (not set)). Set MTYPE_LIB to the folder that holds reflect/Class.mt or "
                  "core/reflect/Class.mt";
            const std::string head = "class P { public constructor() {} }\n";
            const std::string bare = temp.write("bare.mt", head + "print(new P().getClass());\n");
            const std::string chained = temp.write("chained.mt", kPrintName);
            const std::string typed = temp.write("typed.mt", head + "Class c = new P().getClass();\n");
            temp.write("Module.mt", "class M { public static function of(Object o): string "
                                    "{ return o.getClass().getName(); } }\n");
            const std::string module = temp.write("caller.mt", "import * from \"Module.mt\";\nprint(1);\n");
            requireError("bare, nothing nearby", looked, [&] { runDirect(bare, jit); });
            requireError("chained", looked, [&] { runDirect(chained, jit); });
            requireError("typed", looked, [&] { runDirect(typed, jit); });
            requireError("in a module", looked, [&] { runDirect(module, jit); });
        }

        void checkMissingInProject(services::ScriptInterpreter& interp)
        {
            const bool jit = interp.getVM()->isJitEnabled();
            const ScopedStandardLibraryLocations scope(nowhere());
            const TempFolder temp;
            temp.writeMarkerLibrary("lib");
            temp.write("app/P.mtproj", project("P", ""));
            const std::string script = temp.write("app/src/Main.mt", kPrintName);
            requireError("a library outside the project",
                         kImportHint + "(add <SearchPath>../lib</SearchPath> to the project's <Imports>)",
                         [&] { runDirect(script, jit); });
        }

        // === clashes ===

        void checkNameClash(services::ScriptInterpreter& interp)
        {
            const bool jit = interp.getVM()->isJitEnabled();
            const TempFolder temp;
            const std::string call = "print(5.getClass().getName());\n";
            const auto clash = [&](const std::string& kind, const std::string& name, const std::string& file,
                                   const std::string& body) {
                const std::string script = temp.write(name + ".mt", kind + " " + name + " " + body + "\n" + call);
                requireError(name,
                             kind + " '" + name + "' has the name of a class of the reflection library ("
                                 + libraryPath() + "/" + file + ") that getClass() at "
                                 + fs::path(script).generic_string() + ":2 brings in: rename it",
                             [&] { runDirect(script, jit); });
            };
            clash("class", "Field", "reflect/Class.mt", "{}");
            clash("class", "Class", "reflect/Class.mt", "{}");
            clash("class", "RuntimeException", "exceptions/RuntimeException.mt", "{}");
            clash("interface", "Method", "reflect/Class.mt", "{ function a(): int; }");
        }

        void checkTwoLibraries(services::ScriptInterpreter& interp)
        {
            const bool jit = interp.getVM()->isJitEnabled();
            const TempFolder temp;
            fs::copy(kLibrary, temp.at("lib"), fs::copy_options::recursive);
            temp.write("other/exceptions/Exception.mt", "class Exception { public constructor() {} }\n");
            const std::string expected = "two standard libraries in one program: 'Exception' is declared in "
                + temp.at("other/exceptions/Exception.mt") + " and in ";
            const std::string script = temp.write("free.mt", "import * from \"other/exceptions/Exception.mt\";\n" + kPrintName);
            requireError("no import of reflect", expected + libraryPath() + "/exceptions/Exception.mt",
                         [&] { runDirect(script, jit); });
            const std::string written = temp.write("written.mt", "import * from \"other/exceptions/Exception.mt\";\n"
                                                                 "import * from \"lib/reflect/Class.mt\";\n" + kPrintName);
            requireError("with an import of reflect", expected + temp.at("lib/exceptions/Exception.mt"),
                         [&] { runDirect(written, jit); });
        }

        // A library for another reflection ABI: refused before the program
        // prints anything.
        void checkAbiMismatch(services::ScriptInterpreter& interp)
        {
            const TempFolder temp;
            fs::copy(kLibrary, temp.at("lib"), fs::copy_options::recursive);
            std::ifstream in(temp.at("lib/reflect/Class.mt"), std::ios::binary);
            std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            in.close();
            const std::string stamp = "REFLECT_ABI = ";
            const size_t at = text.find(stamp);
            if (at == std::string::npos) throw std::runtime_error("lib/reflect has no REFLECT_ABI stamp");
            text.insert(at + stamp.size(), "9");
            temp.write("lib/reflect/Class.mt", text);
            const std::string script = temp.write("Main.mt", "print(\"started\");\n" + kPrintName);

            const ScopedStandardLibraryLocations scope(fromEnvironment(temp.at("lib")));
            std::ostringstream output;
            std::streambuf* previous = std::cout.rdbuf(output.rdbuf());
            services::ScriptInterpreter interpreter;
            interpreter.getVM()->setJitEnabled(interp.getVM()->isJitEnabled());
            std::string error;
            try
            {
                interpreter.runScript(script);
            }
            catch (const std::exception& e)
            {
                error = e.what();
            }
            std::cout.rdbuf(previous);
            if (error.find("lib/reflect expects reflection ABI 9") == std::string::npos)
                throw std::runtime_error("expected the ABI error, got [" + error + "]");
            requireOutput("before the ABI error", "", output.str());
        }

        // === .mtcLib ===

        // A library built without an import of lib/reflect bundles it; a
        // consumer that finds no library of its own uses that one.
        void checkImportFreeLibrary(services::ScriptInterpreter& interp)
        {
            const TempFolder temp;
            const std::string file = temp.write("names/Namer718.mtproj", project("Namer718", ""));
            temp.write("names/src/Namer.mt", "public class Namer { public constructor() {} "
                                             "public function of(Object o): string { return o.getClass().getName(); } }\n");
            RemoveOnExit cleanup;
            const fs::path library = installLibrary(file, temp.at("app"), cleanup);
            const std::string app = temp.write(
                "app/App.mtproj", project("App718", "<Imports><SearchPath>libs</SearchPath></Imports>\n"
                                                    "<Dependencies><Package Name=\"Namer718\" Version=\"^1.0.0\" /></Dependencies>\n"));
            temp.write("app/src/Main.mt", "import lib \"Namer718\";\n"
                                          "class Q { public constructor() {} }\n"
                                          "class App { public static function main(): void { "
                                          "print(new Q().getClass().getName()); print(new Namer().of(new Q())); } }\n");
            const ScopedStandardLibraryLocations scope(nowhere());
            requireOutput("the consumer", "Q\nQ\n", runConsumerInProcess(interp, app, library, "App", "main", {}));
        }

        void checkLinkedClash(services::ScriptInterpreter&)
        {
            const TempFolder temp;
            const std::string file = temp.write("fields/Fields718.mtproj", project("Fields718", ""));
            temp.write("fields/src/Field.mt", "public class Field { public int width; public constructor() {} }\n");
            RemoveOnExit cleanup;
            installLibrary(file, temp.at("app"), cleanup);
            const std::string app = temp.write(
                "app/App.mtproj", project("App718", "<Imports><SearchPath>libs</SearchPath><Alias Name=\"@std\" Path=\""
                                                    + libraryPath() + "\" /></Imports>\n"
                                                    "<Dependencies><Package Name=\"Fields718\" Version=\"^1.0.0\" /></Dependencies>\n"));
            const auto build = [&] {
                project::ProjectBuilder().compileToProgram(*project::ProjectConfigParser().parse(app));
            };
            const std::string clash =
                "class 'Field' of library 'Fields718' has the name of a class of the reflection library that ";
            temp.write("app/src/Main.mt", "import lib \"Fields718\";\n" + kPrintName);
            requireError("a getClass() call", clash + "getClass() needs: rename it there", build);

            // Without a call the written import is what needs the library.
            temp.write("app/src/Main.mt", "import lib \"Fields718\";\nimport { Class } from \"@std/reflect/Class.mt\";\n"
                                          "class Q {}\nprint(Class::forName(\"Q\").getName());\n");
            requireError("Class::forName", clash + "this import needs: rename it there", build);
        }

        // Every top-level statement of a long file runs; the parser used to
        // stop after 1000 without a word.
        void checkLongProgram(services::ScriptInterpreter& interp)
        {
            const TempFolder temp;
            std::string text = "int total = 0;\n";
            for (int i = 0; i < 2500; ++i) text += "total = total + 1;\n";
            const std::string script = temp.write("long.mt", text + "print(total);\n");
            requireOutput("2502 statements", "2500\n", runDirect(script, interp.getVM()->isJitEnabled()));
        }
    }

    void ReflectionTestSuite::setupMyt718Tests()
    {
        // === MYT-718: the call without an import ===
        addOutputVerificationTest("MYT-718 Import Free", passPath + "myt718ImportFree.mt");
        addMtcRoundTripTest("MYT-718 Import Free (.mtc)", passPath + "myt718ImportFree.mt");
        addOutputVerificationTest("MYT-718 Import Free Hot", passPath + "myt718ImportFreeHot.mt");
        addOutputVerificationTest("MYT-718 Only A Module Calls", passPath + "myt718ModuleOnly.mt");
        addOutputVerificationTest("MYT-718 Bare getClass()", passPath + "myt718BareGetClass.mt");
        addMtcRoundTripTest("MYT-718 Bare getClass() (.mtc)", passPath + "myt718BareGetClass.mt");

        // === MYT-718: programs that need nothing are unchanged ===
        addOutputVerificationTest("MYT-718 Explicit Import, Two Spellings", passPath + "myt718ExplicitImport.mt");
        addOutputVerificationTest("MYT-718 No Call Keeps Names Free", passPath + "myt718NoCallKeepsNames.mt");
        addOutputVerificationTest("MYT-718 Annotation Name Is Free", passPath + "myt718AnnotationNameIsFree.mt");
        addOutputVerificationTest("MYT-718 Static getClass() Needs No Import",
                                  passPath + "myt718StaticGetClassNeedsNoImport.mt");

        // === MYT-718: where the library is looked for ===
        addInterpreterCallbackTest("MYT-718 Library Search Order", "", checkRootOrder);
        addInterpreterCallbackTest("MYT-718 Library Layouts And Decoy", "", checkLayoutsAndDecoy);
        addInterpreterCallbackTest("MYT-718 SearchPath Outside The Project", "", checkSearchPathOutsideProject);
        addInterpreterCallbackTest("MYT-718 Alias Outside The Project", "", checkAliasOutsideProject);
        addInterpreterCallbackTest("MYT-718 Alias Opens Only Its Folder", "", checkAliasStaysContained);

        // === MYT-718: errors ===
        addTestFromFile("MYT-718 Bare getClass() In A Static Method", errorPath + "myt718BareGetClassInStatic.mt",
                        TestType::ERROR_EXPECTED, "Function 'getClass' not found");
        addInterpreterCallbackTest("MYT-718 No Library Found", "", checkMissingLibrary);
        addInterpreterCallbackTest("MYT-718 Library Outside The Project", "", checkMissingInProject);
        addInterpreterCallbackTest("MYT-718 Class With A Library Name", "", checkNameClash);
        addInterpreterCallbackTest("MYT-718 Two Standard Libraries", "", checkTwoLibraries);
        addInterpreterCallbackTest("MYT-718 Reflection ABI Mismatch", "", checkAbiMismatch);

        // === MYT-718: .mtcLib ===
        addInterpreterCallbackTest("MYT-718 Library Built Without The Import", "", checkImportFreeLibrary);
        addInterpreterCallbackTest("MYT-718 Linked Library With A Library Name", "", checkLinkedClash);

        // === MYT-718: no silent end after 1000 statements ===
        addInterpreterCallbackTest("MYT-718 Long Program Runs Whole", "", checkLongProgram);
    }
}
