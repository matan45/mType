#include "LibraryTestSuite.hpp"
#include <cstddef>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <utility>
#include "../testFramework/TempProjects.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/bytecode/BytecodeProgram.hpp"
#include "../../vm/jit/JitCodeCache.hpp"
#include "../../vm/jit/LoopProfiler.hpp"
#include "../../vm/jit/OSRManager.hpp"
#include "../../vm/jit/ic/InlineCacheTable.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-745: compiled code holds the address of the inline cache of each of its
// sites. When a library is replaced, code that is still running goes on with
// the caches it has, and must not answer for the classes of the new version.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;
    namespace fs = std::filesystem;

    namespace
    {
        void require(bool condition, const std::string& message)
        {
            if (!condition) throw std::runtime_error(message);
        }

        enum class Start { Exe, Script };

        // Five classes; `fields` come before n, so versions differ in where n
        // is, and `factor` in what sum() answers.
        std::string cellSource(const std::string& fields, const std::string& factor)
        {
            std::string source = "class Cell {\n" + fields + "  public int n;\n"
                                 "  public constructor(int n) { this.n = n; }\n"
                                 "  public function sum(int a): int { return this.n * " + factor + "; }\n}\n";
            std::string make = "class Cells {\n  public static function make(int kind): Cell {\n";
            for (const std::string kind : {"1", "2", "3", "4"})
            {
                source += "class Cell" + kind + " extends Cell {\n  public constructor(int n) : super(n) {}\n"
                          "  @Override\n  public function sum(int a): int { return this.n * " + factor +
                          " + a * " + kind + "; }\n}\n";
                make += "    if (kind == " + kind + ") { return new Cell" + kind + "(0); }\n";
            }
            return source + make + "    return new Cell(0);\n  }\n}\n";
        }

        // step (compiled as a function) and loop (compiled by OSR) use a cell
        // of the version loaded now and one of the first, whose class may be
        // unloaded, and count the right answers. `swap` replaces the library
        // in the middle: the code after it is the code that was running. Each
        // runs with four swaps and at last without, to be there compiled.
        std::string appSource(const fs::path& tens, const fs::path& hundreds)
        {
            const std::string use =
                "      Cell c = now[(i + j) % kinds];\n"
                "      c.n = i + j;\n"
                "      if (c.n == i + j) { good = good + 1; }\n"
                "      if (c.sum(j) == (i + j) * factor + j * ((i + j) % kinds)) { good = good + 1; }\n"
                "      Cell o = old[(i + j) % kinds];\n"
                "      o.n = i - j;\n"
                "      if (o.n == i - j) { good = good + 1; }\n";
            return "import * from \"exceptions/Exception.mt\";\nimport lib \"CellLib\";\n"
                   "class App {\n  public static string result = \"not run\";\n"
                   "  public static function fill(Cell[] cells): void {\n"
                   "    for (int k = 0; k < 5; k++) { cells[k] = Cells::make(k); }\n  }\n"
                   "  public static function swap(Cell[] now, int factor): int {\n"
                   "    unloadLibrary(\"CellLib\");\n"
                   "    if (factor == 100) { loadLibrary(\"" + tens.generic_string() + "\"); App::fill(now); return 10; }\n"
                   "    loadLibrary(\"" + hundreds.generic_string() + "\");\n    App::fill(now);\n    return 100;\n  }\n"
                   "  public static function step(Cell[] now, Cell[] old, int i, int kinds, int factor, bool swaps): int {\n"
                   "    int good = 0;\n    for (int j = 0; j < 4; j++) {\n" + use +
                   "      if (swaps && j == 1) { factor = App::swap(now, factor); }\n    }\n    return good;\n  }\n"
                   "  public static function loop(Cell[] now, Cell[] old, int n, int kinds, int every): int {\n"
                   "    int good = 0;\n    int factor = 10;\n    int j = 1;\n    for (int i = 0; i < n; i++) {\n" + use +
                   "      if (i % every == every - 1) { factor = App::swap(now, factor); }\n    }\n    return good;\n  }\n"
                   "  public static function steps(Cell[] now, Cell[] old, int n, int kinds, int every): int {\n"
                   "    int good = 0;\n    int factor = 10;\n    for (int i = 0; i < n; i++) {\n"
                   "      bool swaps = i % every == every - 1;\n"
                   "      good = good + App::step(now, old, i, kinds, factor, swaps);\n"
                   "      if (swaps) { factor = 110 - factor; }\n    }\n    return good;\n  }\n"
                   "  public static function run(): string {\n    string s = \"\";\n"
                   "    for (int kinds = 1; kinds < 6; kinds++) {\n"
                   "      loadLibrary(\"" + tens.generic_string() + "\");\n"
                   "      Cell[] now = new Cell[5];\n      Cell[] old = new Cell[5];\n"
                   "      App::fill(now);\n      App::fill(old);\n"
                   "      s = s + App::steps(now, old, 2000, kinds, 500) + \"/\" + App::loop(now, old, 6000, kinds, 1500);\n"
                   "      s = s + \"/\" + App::steps(now, old, 1000, kinds, 9000);\n"
                   "      s = s + \"/\" + App::loop(now, old, 6000, kinds, 9000) + \" \";\n"
                   "      if (kinds < 5) { unloadLibrary(\"CellLib\"); }\n    }\n    return s;\n  }\n}\n";
        }

        void requireCompiled(ScriptInterpreter& interp)
        {
            const auto vm = interp.getVM();
            if (!vm->isJitEnabled()) return;
            require(vm->getJitCodeCache()->contains(vm->getProgram()->id(), "App::step/Cell[],Cell[],int,int,int,bool$static"),
                    "App::step should be compiled");
            size_t compiledLoops = 0;
            for (const auto& [site, profile] : vm->getOSRManager()->getLoopProfiler().getProfiles())
                compiledLoops += profile.osrCompiled ? 1 : 0;
            require(compiledLoops >= 1, "the loop of App::loop should compile by OSR");
        }

        // A program as an exe starts it, or as a .mtc is run.
        void checkReplacedLibrary(ScriptInterpreter& interp, Start start)
        {
            TempProjects projects("cached_sites");
            const fs::path tens = projects.library("CellLib", cellSource("", "10"));
            const fs::path hundreds = projects.library("CellLib",
                cellSource("  public string pad = \"p\";\n  public int pad2 = 77;\n", "100"), "hundreds");
            std::string source = appSource(tens, hundreds);
            value::Value result;
            if (start == Start::Exe)
            {
                interp.loadFromProgram(projects.program(source, "CellLib"), true);
                result = interp.callStaticMethod("App", "run", {});
            }
            else
            {
                interp.runFromProgram(projects.program(source + "App::result = App::run();\n", "CellLib"));
                result = interp.getStaticField("App", "result");
            }
            const std::string got = value::isAnyString(result) ? std::string(value::asStringView(result)) : "no string";
            // Steps of 4 rounds and loops of 6000, with 3 answers a round.
            std::string expected;
            for (int kinds = 1; kinds < 6; ++kinds) expected += "24000/18000/12000/18000 ";
            require(got == expected, "expected '" + expected + "', got '" + got + "'");
            requireCompiled(interp);
        }

        // Retired code still runs and may look a function up that was compiled
        // since. When that code is freed, the retired cache must forget it.
        void checkRetiredCacheForgetsFreedCode()
        {
            using namespace vm::jit::ic;
            const runtimeTypes::klass::ClassDefinition shape("Cell");
            const int code = 0;  // stands for native code
            InlineCacheTable table;
            const vm::bytecode::SiteKey site(1, 7);
            MethodInlineCache& cache = table.getMethodIC(site);
            MethodICEntry entry;
            entry.shape = &shape;
            cache.addEntry(entry);
            table.retireAll();
            require(!table.hasMethodIC(site), "the table should be empty after it was retired");
            cache.entries[0].cachedJit = &code;
            table.clearCachedJitForFunction(&code);
            require(cache.entries[0].cachedJit == nullptr, "the retired cache should have forgotten the freed code");
        }
    }

    void LibraryTestSuite::setupCachedSiteTests()
    {
        addInterpreterCallbackTest("MYT-745 Cached sites of a replaced library (exe)", "",
            [](ScriptInterpreter& interp) { checkReplacedLibrary(interp, Start::Exe); });
        addInterpreterCallbackTest("MYT-745 Cached sites of a replaced library (.mtc)", "",
            [](ScriptInterpreter& interp) { checkReplacedLibrary(interp, Start::Script); });
        addCallbackTest("MYT-745 A retired cache forgets freed code", "",
            [](ScriptAPI&) { checkRetiredCacheForgetsFreedCode(); });
    }
}
