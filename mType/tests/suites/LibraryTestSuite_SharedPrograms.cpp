#include "LibraryTestSuite.hpp"
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "../testFramework/InProcessLibraryConsumer.hpp"
#include "../../project/ProjectBuilder.hpp"
#include "../../project/ProjectConfig.hpp"
#include "../../project/ProjectConfigParser.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/bytecode/BytecodeProgram.hpp"
#include "../../vm/jit/JitCodeCache.hpp"
#include "../../vm/jit/LoopProfiler.hpp"
#include "../../vm/jit/OSRManager.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-719: one VM runs the main program and its libraries. Compiled code, OSR
// loops, loop profiles, inline caches and type feedback were keyed by a
// function name or an instruction offset alone, so a program could run code
// compiled for another one, against its own constant pool. Two sources that
// differ in a literal or a name compile to the same instructions at the same
// offsets with different constant pools, which makes every collision certain.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;
    namespace fs = std::filesystem;

    namespace
    {
        const std::string kProjects = "mType/tests/testFiles/library/projects/";

        // App's cases of twin-consumer, with what each prints.
        const std::vector<std::pair<std::string, std::string>> kTwinCases = {
            {"sameClass", "sameClass: 137250 137250 137250 137250\n"},
            {"libraryStatics", "libraryStatics: 87000 26997000 26997000\n"},
            {"libraryFunctions", "libraryFunctions: 90000\n"},
            {"libraryRecursion", "libraryRecursion: 6000 600\n"},
            {"sameHelper", "sameHelper: 6000 9000 6000 9000\n"},
            {"overrides", "overrides: 12000 21000 12000 21000\n"},
        };

        void require(bool condition, const std::string& message)
        {
            if (!condition) throw std::runtime_error(message);
        }

        // Source projects in a folder of their own, removed afterwards.
        class TempProjects
        {
        public:
            explicit TempProjects(const std::string& name)
                : root(fs::temp_directory_path() / ("mtype_shared_programs_" + name))
            {
                fs::remove_all(root);
                fs::create_directories(root);
                cleanup.paths.push_back(root);
            }

            // Builds <name>.mtcLib from "source"; "folder" keeps versions apart.
            fs::path library(const std::string& name, const std::string& source, const std::string& folder = "libs")
            {
                const auto config = project(name + "_" + folder, name, source, "");
                fs::create_directories(root / folder);
                const fs::path output = root / folder / (name + ".mtcLib");
                const auto result = project::ProjectBuilder().buildLibrary(*config, output.string());
                require(result.success, name + " should build: " + (result.errors.empty() ? "" : result.errors[0]));
                return output;
            }

            // Compiles a main program, against the library "package" of
            // libs/ when it names one.
            vm::bytecode::BytecodeProgram program(const std::string& source, const std::string& package = "")
            {
                const auto config = project("main", "Main", source, package);
                if (!package.empty())
                {
                    fs::create_directories(root / "main" / "libs");
                    fs::copy_file(root / "libs" / (package + ".mtcLib"), root / "main" / "libs" / (package + ".mtcLib"),
                                  fs::copy_options::overwrite_existing);
                }
                return project::ProjectBuilder().compileToProgram(*config);
            }

        private:
            std::unique_ptr<project::ProjectConfig> project(const std::string& folder, const std::string& name,
                                                            const std::string& source, const std::string& package)
            {
                const fs::path dir = root / folder;
                fs::remove_all(dir);
                fs::create_directories(dir / "src");
                std::ofstream(dir / "src" / "Source.mt") << source;
                std::string xml = "<Project Name=\"" + name + "\" Version=\"1.0.0\">\n"
                                  "<Source><Include>src/**/*.mt</Include></Source><Output Directory=\"build\" />\n"
                                  "<Imports><SearchPath>" + fs::absolute("mType/tests/testFiles/lib").generic_string() +
                                  "</SearchPath></Imports>\n";
                if (!package.empty())
                    xml += "<Dependencies><Package Name=\"" + package + "\" Version=\"1.0.0\" /></Dependencies>\n";
                const fs::path file = dir / (name + ".mtproj");
                std::ofstream(file) << xml << "</Project>\n";
                auto config = project::ProjectConfigParser().parse(file.string());
                require(config != nullptr, "cannot parse " + file.string());
                return config;
            }

            fs::path root;
            RemoveOnExit cleanup;
        };

        void load(ScriptInterpreter& interp, vm::bytecode::BytecodeProgram program, const std::vector<fs::path>& libraries)
        {
            interp.loadFromProgram(std::move(program), false);
            for (const auto& library : libraries) interp.loadLibraryWithDependencies(library.string());
            interp.runStaticInitializersForLoadedPrograms();
        }

        void requireCall(ScriptInterpreter& interp, const std::string& className, const std::string& method,
                         int64_t argument, int64_t expected, const std::string& when)
        {
            const value::Value result = interp.callStaticMethod(className, method, {value::Value(argument)});
            const std::string got = value::isInt(result) ? std::to_string(value::asInt(result)) : "no int";
            require(got == std::to_string(expected), className + "." + method + " " + when + ": expected " +
                                                         std::to_string(expected) + ", got " + got);
        }

        std::vector<size_t> loopOffsets(const vm::bytecode::BytecodeProgram& program)
        {
            std::vector<size_t> offsets;
            for (size_t ip = 0; ip < program.getInstructionCount(); ++ip)
                if (program.getInstruction(ip).opcode == vm::bytecode::OpCode::JUMP_BACK) offsets.push_back(ip);
            return offsets;
        }

        // The premise of a collision test: the loops are at the same offsets.
        void requireSameLoopOffsets(ScriptInterpreter& interp)
        {
            const auto& programs = interp.getVM()->getLoadedPrograms();
            require(programs.size() == 2, "the program and one library should be loaded");
            const auto offsets = loopOffsets(*programs[0]);
            require(!offsets.empty() && offsets == loopOffsets(*programs[1]),
                    "the two programs' loops should be at the same offsets");
        }

        size_t compiledLoops(ScriptInterpreter& interp)
        {
            size_t compiled = 0;
            for (const auto& [id, profile] : interp.getVM()->getOSRManager()->getLoopProfiler().getProfiles())
                compiled += profile.osrCompiled ? 1 : 0;
            return compiled;
        }

        std::string loopSource(const std::string& className, const std::string& literal)
        {
            return "class " + className + " {\n"
                   "  public static function run(int n): int {\n"
                   "    int t = 0;\n"
                   "    for (int i = 0; i < n; i++) { t = t + " + literal + "; }\n"
                   "    return t;\n  }\n}\n";
        }

        void checkOsrOffsets(ScriptInterpreter& interp)
        {
            TempProjects projects("osr");
            load(interp, projects.program(loopSource("AppLoop", "3")),
                 {projects.library("LoopLib", loopSource("LibLoop", "1003"))});
            requireSameLoopOffsets(interp);
            for (const char* when : {"first", "again"})
            {
                requireCall(interp, "AppLoop", "run", 2000, 6000, when);
                requireCall(interp, "LibLoop", "run", 2000, 2006000, when);
            }
            if (interp.getVM()->isJitEnabled())
                require(compiledLoops(interp) == 2, "both loops should compile by OSR");
        }

        // The loop leaves by an exception: the state goes back to the
        // interpreter, whose handler is this function's.
        std::string faultSource(const std::string& className, const std::string& length)
        {
            return "import * from \"exceptions/Exception.mt\";\n"
                   "class " + className + " {\n"
                   "  public static function run(int n): int {\n"
                   "    int[] a = new int[" + length + "];\n"
                   "    int t = 0;\n"
                   "    try {\n"
                   "      for (int i = 0; i < n; i++) { a[i] = 1; t = t + a[i]; }\n"
                   "    } catch (Exception e) { t = t + 100000; }\n"
                   "    return t;\n  }\n}\n";
        }

        void checkOsrFaultExit(ScriptInterpreter& interp)
        {
            TempProjects projects("fault");
            load(interp, projects.program(faultSource("AppFault", "1500")),
                 {projects.library("FaultLib", faultSource("LibFault", "1700"))});
            requireSameLoopOffsets(interp);
            for (const char* when : {"first", "again"})
            {
                requireCall(interp, "AppFault", "run", 2000, 101500, when);
                requireCall(interp, "LibFault", "run", 2000, 101700, when);
            }
        }

        // Both programs read a field of the same class at the same offset:
        // one program's cached field index answered the other's read.
        std::string fieldSource(const std::string& className, const std::string& field)
        {
            return "class Pair {\n  public int a;\n  public int b;\n"
                   "  public constructor(int a, int b) { this.a = a; this.b = b; }\n}\n"
                   "class " + className + " {\n"
                   "  public static function run(int n): int {\n"
                   "    Pair p = new Pair(1, 1000);\n"
                   "    int t = 0;\n"
                   "    for (int i = 0; i < n; i++) { t = t + p." + field + "; }\n"
                   "    return t;\n  }\n}\n";
        }

        void checkFieldCaches(ScriptInterpreter& interp)
        {
            TempProjects projects("fields");
            load(interp, projects.program(fieldSource("AppField", "a")),
                 {projects.library("FieldLib", fieldSource("LibField", "b"))});
            requireSameLoopOffsets(interp);
            for (const int64_t count : {10, 10, 2000, 2000})
            {
                const std::string when = "for " + std::to_string(count) + " reads";
                requireCall(interp, "AppField", "run", count, count, when);
                requireCall(interp, "LibField", "run", count, count * 1000, when);
            }
        }

        // A class both programs define, each with its own body: a program's
        // own calls reach its own function.
        std::string methodSource(const std::string& className, const std::string& literal)
        {
            return "class Step {\n"
                   "  public static function by(int x): int {\n"
                   "    int r = x;\n"
                   "    if (x > 0) { r = r + " + literal + "; }\n"
                   "    return r;\n  }\n"
                   "  public constructor() { }\n"
                   "  public function plus(int x): int { return Step::by(x) + " + literal + "; }\n}\n"
                   "class " + className + " {\n"
                   "  public static function run(int n): int {\n"
                   "    int t = 0;\n"
                   "    Step s = new Step();\n"
                   "    for (int i = 0; i < n; i++) { t = t + Step::by(1) + s.plus(0); }\n"
                   "    return t;\n  }\n}\n";
        }

        void checkFunctionNames(ScriptInterpreter& interp)
        {
            TempProjects projects("names");
            load(interp, projects.program(methodSource("AppStep", "2")),
                 {projects.library("StepLib", methodSource("LibStep", "1002"))});
            for (const char* when : {"first", "again"})
            {
                requireCall(interp, "AppStep", "run", 2000, 10000, when);
                requireCall(interp, "LibStep", "run", 2000, 4010000, when);
            }
        }

        // Main code hot on a library, which is then replaced: neither the
        // library's code nor the main program's links to it may survive.
        std::string callerSource()
        {
            return "import lib \"CalcLib\";\n"
                   "class App {\n"
                   "  public static function run(int n): int {\n"
                   "    int t = 0;\n"
                   "    for (int i = 0; i < n; i++) { t = t + CalcStep::by(1); }\n"
                   "    CalcStep s = new CalcStep();\n"
                   "    for (int i = 0; i < n; i++) { t = t + s.add(1); }\n"
                   "    return t;\n  }\n}\n";
        }

        std::string calcSource(const std::string& literal)
        {
            return "class CalcStep {\n"
                   "  public static int start = " + literal + ";\n"
                   "  public int base;\n"
                   "  public constructor() { this.base = CalcStep::start; }\n"
                   "  public function add(int x): int { return this.base + x; }\n"
                   "  public static function by(int x): int {\n"
                   "    int r = x;\n"
                   "    if (x > 0) { r = r + " + literal + "; }\n"
                   "    return r;\n  }\n"
                   "  public static function run(int n): int {\n"
                   "    int t = 0;\n"
                   "    for (int i = 0; i < n; i++) { t = t + CalcStep::by(1); }\n"
                   "    return t;\n  }\n}\n";
        }

        void requireNothingCompiled(ScriptInterpreter& interp)
        {
            if (!interp.getVM()->isJitEnabled()) return;
            require(interp.getVM()->getJitCodeCache()->size() == 0, "no compiled function should be left");
            require(interp.getVM()->getOSRManager()->getLoopProfiler().getProfiles().empty(),
                    "no loop profile should be left");
        }

        void checkReplacedLibrary(ScriptInterpreter& interp)
        {
            TempProjects projects("replace");
            const fs::path first = projects.library("CalcLib", calcSource("2"));
            const fs::path second = projects.library("CalcLib", calcSource("1002"), "v2");
            load(interp, projects.program(callerSource(), "CalcLib"), {first});
            for (int round = 0; round < 2; ++round)
            {
                for (const char* when : {"with version 1", "with version 1 again"})
                {
                    requireCall(interp, "App", "run", 2000, 12000, when);
                    requireCall(interp, "CalcStep", "run", 2000, 6000, when);
                }
                interp.unloadLibrary("CalcLib");
                requireNothingCompiled(interp);
                interp.loadLibraryWithDependencies(second.string());
                interp.runStaticInitializersForLoadedPrograms();
                for (const char* when : {"with version 2", "with version 2 again"})
                {
                    requireCall(interp, "App", "run", 2000, 4012000, when);
                    requireCall(interp, "CalcStep", "run", 2000, 2006000, when);
                }
                interp.unloadLibrary("CalcLib");
                interp.loadLibraryWithDependencies(first.string());
                interp.runStaticInitializersForLoadedPrograms();
            }
        }

        // A library unloaded before another one: the later one's index moves.
        void checkMovedProgramIndex(ScriptInterpreter& interp)
        {
            TempProjects projects("index");
            const fs::path calc = projects.library("CalcLib", calcSource("2"));
            const fs::path other = projects.library("LoopLib", loopSource("LibLoop", "5"));
            load(interp, projects.program(callerSource(), "CalcLib"), {other, calc});
            requireCall(interp, "App", "run", 2000, 12000, "before");
            requireCall(interp, "LibLoop", "run", 2000, 10000, "before");
            interp.unloadLibrary("LoopLib");
            requireCall(interp, "App", "run", 2000, 12000, "after the unload");
            interp.loadLibraryWithDependencies(other.string());
            requireCall(interp, "App", "run", 2000, 12000, "after the reload");
            requireCall(interp, "LibLoop", "run", 2000, 10000, "after the reload");
        }

        // The unload runs inside a compiled loop of the main program, whose
        // code must stay until it returns.
        void checkUnloadInsideLoop(ScriptInterpreter& interp)
        {
            TempProjects projects("inside");
            const fs::path calc = projects.library("CalcLib", calcSource("2"));
            const std::string path = calc.generic_string();
            const std::string source =
                "import lib \"CalcLib\";\n"
                "class App {\n"
                "  public static function swap(int i): int {\n"
                "    if (i % 700 == 699) { unloadLibrary(\"CalcLib\"); loadLibrary(\"" + path + "\"); }\n"
                "    return CalcStep::by(1);\n  }\n"
                "  public static function run(int n): int {\n"
                "    int t = 0;\n"
                "    for (int i = 0; i < n; i++) { t = t + App::swap(i); }\n"
                "    return t;\n  }\n}\n";
            load(interp, projects.program(source, "CalcLib"), {calc});
            for (const char* when : {"first", "again"}) requireCall(interp, "App", "run", 5000, 15000, when);
        }

        // A library function calls back into the main program, which unloads
        // the library: refused, the call has to return into it.
        void checkUnloadOfRunningLibrary(ScriptInterpreter& interp)
        {
            TempProjects projects("running");
            const fs::path library = projects.library("BackLib",
                "interface BackFn {\n  function apply(int v): int;\n}\n"
                "class BackRunner {\n"
                "  public static function run(BackFn f): int { return f.apply(1) + 1; }\n}\n");
            const std::string source =
                "import lib \"BackLib\";\n"
                "class App {\n"
                "  public static function drop(int v): int { unloadLibrary(\"BackLib\"); return v; }\n"
                "  public static function keep(int v): int { return v; }\n"
                "  public static function bad(int n): int { return BackRunner::run(v -> App::drop(v)); }\n"
                "  public static function good(int n): int { return BackRunner::run(v -> App::keep(v)); }\n}\n";
            load(interp, projects.program(source, "BackLib"), {library});
            std::string error = "no error";
            try
            {
                interp.callStaticMethod("App", "bad", {value::Value(int64_t{0})});
            }
            catch (const std::exception& e)
            {
                error = e.what();
            }
            require(error.find("Cannot unload library 'BackLib': its code is running") != std::string::npos,
                    "the unload should be refused, got: " + error);
            requireCall(interp, "App", "good", 0, 2, "after the refused unload");
        }

        // resetForRebuild, then a program whose loop has the same offset.
        void checkRebuild(ScriptInterpreter& interp)
        {
            TempProjects projects("rebuild");
            const fs::path library = projects.library("LoopLib", loopSource("LibLoop", "1003"));
            for (const int64_t literal : {3, 7, 11})
            {
                load(interp, projects.program(loopSource("AppLoop", std::to_string(literal))), {library});
                const std::string when = "with literal " + std::to_string(literal);
                requireCall(interp, "AppLoop", "run", 2000, 2000 * literal, when);
                requireCall(interp, "LibLoop", "run", 2000, 2006000, when);
                interp.resetForRebuild();
                requireNothingCompiled(interp);
            }
        }

        // The main program replaced without a rebuild (program slot 0).
        void checkReplacedMainProgram(ScriptInterpreter& interp)
        {
            TempProjects projects("slot");
            const fs::path library = projects.library("LoopLib", loopSource("LibLoop", "1003"));
            load(interp, projects.program(loopSource("AppFirst", "3")), {library});
            requireCall(interp, "AppFirst", "run", 2000, 6000, "first program");
            requireCall(interp, "LibLoop", "run", 2000, 2006000, "first program");
            load(interp, projects.program(loopSource("AppOther", "7")), {});
            requireCall(interp, "AppOther", "run", 2000, 14000, "second program");
            requireCall(interp, "LibLoop", "run", 2000, 2006000, "second program");
        }

        void requireTwinPrints(ScriptInterpreter& interp, const std::string& method, const std::string& expected)
        {
            RemoveOnExit cleanup;
            const fs::path library =
                installLibrary(kProjects + "twin-lib/TwinLib.mtproj", kProjects + "twin-consumer", cleanup);
            std::string output = runConsumerInProcess(
                interp, kProjects + "twin-consumer/TwinConsumer.mtproj", library, "App", method, {});
            std::erase(output, '\r');
            require(output == expected, "App." + method + " should print:\n" + expected + "printed:\n" + output);
        }
    }

    void LibraryTestSuite::setupSharedProgramTests()
    {
        for (const auto& testCase : kTwinCases)
        {
            addInterpreterCallbackTest("MYT-719 Class compiled by program and library: " + testCase.first, "",
                [testCase](ScriptInterpreter& interp)
                {
                    requireTwinPrints(interp, testCase.first, testCase.second);
                });
        }
        const std::vector<std::pair<std::string, void (*)(ScriptInterpreter&)>> checks = {
            {"OSR loops at the same offset", checkOsrOffsets},
            {"OSR fault exits at the same offset", checkOsrFaultExit},
            {"Field caches at the same offset", checkFieldCaches},
            {"Functions of the same name", checkFunctionNames},
            {"Replaced library", checkReplacedLibrary},
            {"Library index moved by an unload", checkMovedProgramIndex},
            {"Unload inside a compiled loop", checkUnloadInsideLoop},
            {"Unload of a running library", checkUnloadOfRunningLibrary},
            {"Rebuild with a loop at the same offset", checkRebuild},
            {"Replaced main program", checkReplacedMainProgram},
        };
        for (const auto& [name, check] : checks)
            addInterpreterCallbackTest("MYT-719 Programs share a VM: " + name, "", check);
    }
}
