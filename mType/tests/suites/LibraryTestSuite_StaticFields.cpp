#include "LibraryTestSuite.hpp"
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "../testFramework/TempProjects.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/FieldDefinition.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/bytecode/BytecodeProgram.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-738: a program looks each static field up once for its name. These are
// the ways in which the class behind a name changes or differs, and the checks
// that are made at every access whatever the first one found.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;
    namespace fs = std::filesystem;

    namespace
    {
        // Few calls stay in the interpreter, many are compiled.
        const std::vector<int64_t> kCounts = {3, 2000};

        void require(bool condition, const std::string& message)
        {
            if (!condition) throw std::runtime_error(message);
        }

        // What Class::method(argument) returns or, when it throws, its error.
        std::string outcome(ScriptInterpreter& interp, const std::string& method, int64_t argument)
        {
            const size_t separator = method.find("::");
            try
            {
                const value::Value result = interp.callStaticMethod(
                    method.substr(0, separator), method.substr(separator + 2), {value::Value(argument)});
                return value::isInt(result) ? std::to_string(value::asInt(result)) : "no int";
            }
            catch (const std::exception& e)
            {
                return e.what();
            }
        }

        // `expected` is the result, or a part of the error.
        void requireOutcome(ScriptInterpreter& interp, const std::string& method, int64_t argument,
                            const std::string& expected, const std::string& when)
        {
            const std::string got = outcome(interp, method, argument);
            const bool isNumber = expected.find_first_not_of("0123456789") == std::string::npos;
            require(isNumber ? got == expected : got.find(expected) != std::string::npos,
                    method + "(" + std::to_string(argument) + ") " + when + ": expected '" + expected + "', got '" + got + "'");
        }

        // Adds `step` to className::count, n times.
        std::string counterClass(const std::string& className, const std::string& fields, const std::string& step)
        {
            const std::string count = className + "::count";
            return "class " + className + " {\n" + fields +
                   "  public static function run(int n): int {\n"
                   "    for (int i = 0; i < n; i++) { " + count + " = " + count + " + " + step + "; }\n"
                   "    return " + count + ";\n  }\n}\n";
        }

        const std::string kTallyUser =
            "import lib \"TallyLib\";\n"
            "class App {\n"
            "  public static function run(int n): int {\n"
            "    for (int i = 0; i < n; i++) { Tally::count = Tally::count + 2; }\n"
            "    return Tally::count;\n  }\n}\n";

        std::string number(int64_t value) { return std::to_string(value); }

        void load(ScriptInterpreter& interp, const fs::path& library)
        {
            interp.loadLibraryWithDependencies(library.string());
            interp.runStaticInitializersForLoadedPrograms();
        }

        // The two versions have their field at other places, with other values.
        void checkReplacedLibrary(ScriptInterpreter& interp)
        {
            TempProjects projects("statics_replaced");
            const fs::path first = projects.library(
                "TallyLib", counterClass("Tally", "  public static int count = 10;\n", "1"));
            const fs::path second = projects.library("TallyLib",
                counterClass("Tally", "  public static string name = \"b\";\n  public static int other = 5;\n"
                                      "  public static int count = 100000;\n", "3"), "v2");
            loadWithLibraries(interp, projects.program(kTallyUser, "TallyLib"), {first});
            for (const int64_t n : kCounts)
            {
                requireOutcome(interp, "App::run", n, number(10 + 2 * n), "with version 1");
                requireOutcome(interp, "Tally::run", n, number(10 + 3 * n), "with version 1");
                interp.unloadLibrary("TallyLib");
                requireOutcome(interp, "App::run", n, "Class not found: Tally", "without the library");
                load(interp, second);
                requireOutcome(interp, "App::run", n, number(100000 + 2 * n), "with version 2");
                requireOutcome(interp, "Tally::run", n, number(100000 + 5 * n), "with version 2");
                interp.unloadLibrary("TallyLib");
                load(interp, first);
            }
        }

        // The class is not there yet when its name is first used.
        void checkLibraryLoadedLater(ScriptInterpreter& interp)
        {
            TempProjects projects("statics_later");
            const fs::path library = projects.library(
                "TallyLib", counterClass("Tally", "  public static int count = 10;\n", "1"));
            loadWithLibraries(interp, projects.program(kTallyUser, "TallyLib"), {});
            requireOutcome(interp, "App::run", 1, "Class not found: Tally", "before the load");
            requireOutcome(interp, "App::run", 1, "Class not found: Tally", "before the load, again");
            load(interp, library);
            requireOutcome(interp, "App::run", 2000, "4010", "after the load");
        }

        // Compiled code that is running when the library goes and comes back.
        void checkUnloadInsideLoop(ScriptInterpreter& interp)
        {
            TempProjects projects("statics_inside");
            const fs::path library = projects.library(
                "TallyLib", counterClass("Tally", "  public static int count = 10;\n", "1"));
            const std::string source =
                "import lib \"TallyLib\";\n"
                "class App {\n"
                "  public static function reload(): void {\n"
                "    unloadLibrary(\"TallyLib\"); loadLibrary(\"" + library.generic_string() + "\");\n  }\n"
                "  public static function run(int n): int {\n"
                "    int t = 0;\n"
                "    for (int i = 0; i < n; i++) {\n"
                "      if (i % 700 == 699) { App::reload(); }\n"
                "      Tally::count = Tally::count + 1;\n"
                "      t = t + Tally::count;\n    }\n"
                "    return t;\n  }\n}\n";
            loadWithLibraries(interp, projects.program(source, "TallyLib"), {library});
            // The count starts at 10 again after 699 rounds, then after each 700.
            requireOutcome(interp, "App::run", 5000, "1771901", "with reloads in the loop");
        }

        // Where a program reads or writes static fields, and the names there.
        std::vector<std::pair<size_t, uint64_t>> staticAccesses(const vm::bytecode::BytecodeProgram& program)
        {
            using vm::bytecode::OpCode;
            std::vector<std::pair<size_t, uint64_t>> accesses;
            for (size_t ip = 0; ip < program.getInstructionCount(); ++ip)
            {
                const auto& instruction = program.getInstruction(ip);
                if (instruction.opcode == OpCode::GET_STATIC || instruction.opcode == OpCode::SET_STATIC)
                    accesses.emplace_back(ip, instruction.inlineOperands[0]);
            }
            return accesses;
        }

        // One constant index at one instruction offset, two fields.
        void checkSameOffsets(ScriptInterpreter& interp)
        {
            TempProjects projects("statics_offsets");
            loadWithLibraries(interp, projects.program(counterClass("AppPart", "  public static int count = 1;\n", "3")),
                 {projects.library("PartLib", counterClass("LibPart", "  public static int count = 5;\n", "4"))});
            const auto& programs = interp.getVM()->getLoadedPrograms();
            require(programs.size() == 2, "the program and one library should be loaded");
            const auto accesses = staticAccesses(*programs[0]);
            require(!accesses.empty() && accesses == staticAccesses(*programs[1]),
                    "the two programs should access static fields at the same offsets, by the same constants");
            int64_t rounds = 0;
            for (const int64_t n : kCounts)
            {
                rounds += n;
                requireOutcome(interp, "AppPart::run", n, number(1 + 3 * rounds), "of the program");
                requireOutcome(interp, "LibPart::run", n, number(5 + 4 * rounds), "of the library");
            }
        }

        // The next program of the VM defines the class anew.
        void checkRebuild(ScriptInterpreter& interp)
        {
            TempProjects projects("statics_rebuild");
            for (const int64_t start : {10, 500, 90000})
            {
                const std::string field = "  public static int count = " + number(start) + ";\n";
                loadWithLibraries(interp, projects.program(counterClass("App", field, "1")), {});
                requireOutcome(interp, "App::run", 2000, number(start + 2000), "from " + number(start));
                requireOutcome(interp, "App::run", 2, number(start + 2002), "from " + number(start));
                interp.resetForRebuild();
            }
        }

        // A host may replace a class while the program that names it stays.
        void checkClassReplacedByHost(ScriptInterpreter& interp)
        {
            using runtimeTypes::klass::ClassDefinition;
            using runtimeTypes::klass::FieldDefinition;
            TempProjects projects("statics_host");
            const fs::path library = projects.library(
                "TallyLib", counterClass("Tally", "  public static int count = 10;\n", "1"));
            loadWithLibraries(interp, projects.program(kTallyUser, "TallyLib"), {library});
            requireOutcome(interp, "App::run", 2000, "4010", "with the library's class");

            const auto replacement = std::make_shared<ClassDefinition>("Tally");
            replacement->addStaticField("count", std::make_shared<FieldDefinition>(
                "count", value::ValueType::INT, value::Value(int64_t{700000}), true, false, ast::AccessModifier::PUBLIC));
            interp.getEnvironment()->registerClass("Tally", replacement);
            requireOutcome(interp, "App::run", 2000, "704000", "with the host's class");
            require(interp.getEnvironment()->removeClass("Tally"), "the host should remove Tally");
            requireOutcome(interp, "App::run", 2000, "Class not found: Tally", "without the class");
        }

        // Every access names Vault::secret or Vault::shared by the constant
        // that Vault itself uses.
        const std::string kVault =
            "class Vault {\n"
            "  private static int secret = 7;\n"
            "  protected static int shared = 8;\n"
            "  public static final int LIMIT = 9;\n"
            "  public static function warm(int n): int {\n"
            "    int t = 0;\n"
            "    for (int i = 0; i < n; i++) {\n"
            "      Vault::secret = Vault::secret + 1; Vault::shared = Vault::shared + 1;\n"
            "      t = Vault::secret + Vault::shared + Vault::LIMIT;\n    }\n"
            "    return t;\n  }\n"
            "  public static function raise(int n): int { Vault::LIMIT = n; return n; }\n"
            "}\n"
            "class Keeper extends Vault {\n"
            "  public static function read(int n): int { Vault::shared = Vault::shared + n; return Vault::shared; }\n"
            "  public static function readSecret(int n): int { return Vault::secret + n; }\n}\n"
            "class Thief {\n"
            "  public static function read(int n): int { return Vault::secret + n; }\n"
            "  public static function write(int n): int { Vault::secret = n; return n; }\n"
            "  public static function readShared(int n): int { return Vault::shared + n; }\n"
            "  public static function writeShared(int n): int { Vault::shared = n; return n; }\n"
            "  public static function viaFunction(int n): int { return readVault(n); }\n}\n"
            "function readVault(int n): int { return Vault::secret + n; }\n";

        const std::vector<std::pair<std::string, std::string>> kRefused = {
            {"Thief::read", "Cannot access private field 'secret' of class 'Vault' from class 'Thief'"},
            {"Thief::write", "Cannot access private field 'secret' of class 'Vault' from class 'Thief'"},
            {"Thief::readShared", "Cannot access protected field 'shared' of class 'Vault' from class 'Thief'"},
            {"Thief::writeShared", "Cannot access protected field 'shared' of class 'Vault' from class 'Thief'"},
            {"Thief::viaFunction", "Cannot access private field 'secret' of class 'Vault' from global scope"},
            {"Keeper::readSecret", "Cannot access private field 'secret' of class 'Vault' from class 'Keeper'"},
            {"Vault::raise", "Cannot assign to final static field 'Vault::LIMIT'"},
        };

        void checkRefusedAccesses(ScriptInterpreter& interp)
        {
            TempProjects projects("statics_access");
            loadWithLibraries(interp, projects.program(kVault), {});
            int64_t warmed = 0;
            int64_t added = 0;
            for (const int64_t n : {0, 3, 2000})
            {
                warmed += n;
                const std::string when = "after " + number(warmed) + " accesses of the class itself";
                if (n > 0) requireOutcome(interp, "Vault::warm", n, number(24 + 2 * warmed + added), when);
                for (const auto& [method, error] : kRefused) requireOutcome(interp, method, 1, error, when);
                requireOutcome(interp, "Keeper::read", 1, number(8 + warmed + ++added), when);
            }
        }
    }

    void LibraryTestSuite::setupStaticFieldTests()
    {
        const std::vector<std::pair<std::string, void (*)(ScriptInterpreter&)>> checks = {
            {"Of a replaced library", checkReplacedLibrary},
            {"Of a library that is loaded later", checkLibraryLoadedLater},
            {"Of a library that is reloaded inside a compiled loop", checkUnloadInsideLoop},
            {"At the same offset of two programs", checkSameOffsets},
            {"Of the next program after a rebuild", checkRebuild},
            {"Of a class that the host replaces", checkClassReplacedByHost},
            {"Refused after the class itself used them", checkRefusedAccesses},
        };
        for (const auto& [name, check] : checks)
            addInterpreterCallbackTest("MYT-738 Static Fields: " + name, "", check);
    }
}
