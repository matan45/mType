#include "AwaitTestSuite.hpp"
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>
#include "../testFramework/TempProjects.hpp"
#include "../../gc/GC.hpp"
#include "../../runtime/EventLoop.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/jit/JitCodeCache.hpp"
#include "../../vm/jit/JitProfiler.hpp"
#include "../../vm/jit/LoopProfiler.hpp"
#include "../../vm/jit/OSRManager.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-694: a pending `await` in compiled code. The output tests pass too when
// the JIT refuses the functions; what is here does not.
namespace tests::testSuite
{
    using namespace testFramework;
    using services::ScriptInterpreter;

    namespace
    {
        struct WaitingProgram
        {
            std::string name;
            std::string file;
            std::vector<std::string> functions;  // compiled at the end
            bool waitsCompiled;                  // not only in loops, which leave for the interpreter
        };

        const std::vector<WaitingProgram> kPrograms = {
            {"Order", "jitAwaitOrder.mt", {"inner/int", "outer/int", "Svc::step/int", "Svc::sstep/int$static"}, true},
            {"What A Function Holds", "jitAwaitShapes.mt",
             {"locals/int", "operands/int", "promoted/int", "Box::add/int", "tries/int", "rethrows/int", "returnsInTry/int",
              "captures/int", "lambdas/int", "callsTwo/int"}, true},
            {"Methods And Branches", "jitAwaitClasses.mt",
             {"Holder::swap/T,int", "Base::calc/int", "Derived::count/int$static", "byValue/int", "nestedTry/int",
              "nullable/int", "ternary/int", "whiles/int", "switches/int"}, true},
            {"Hot Loops", "jitAwaitLoops.mt", {}, false},
            {"Calls Of Every Kind", "jitAwaitCalls.mt", {"tick/int", "ticks/int", "Sq::area/int", "deepThrow/int"}, true},
            {"A Loop That Waited Goes On Compiled", "jitAwaitLoopTier.mt", {}, false},
            {"A Recursion That Waits", "jitAwaitRecursion.mt", {"down/int,int"}, true},
            {"Stack Traces", "jitAwaitTraces.mt",
             {"leaf/int", "mid/int", "Svc::run/int", "Svc::twice/int$static", "guarded/int,int"}, true},
            {"blockOn While Compiled Calls Wait", "jitAwaitBlockOn.mt",
             {"step/int,bool", "twice/int,bool", "block/int,bool", "both/int,bool", "nested/int,bool", "guarded/int,bool"}, true},
        };

        void require(bool condition, const std::string& message)
        {
            if (!condition) throw std::runtime_error(message);
        }

        class CapturedOutput
        {
        public:
            CapturedOutput() : outside(std::cout.rdbuf(text.rdbuf())) {}
            CapturedOutput(const CapturedOutput&) = delete;
            CapturedOutput& operator=(const CapturedOutput&) = delete;
            ~CapturedOutput() { std::cout.rdbuf(outside); }
            std::string str() const { return text.str(); }

        private:
            std::ostringstream text;
            std::streambuf* outside;
        };

        std::string outputOf(ScriptInterpreter& interp, const std::string& path)
        {
            const CapturedOutput captured;
            interp.runScript(path);
            return captured.str();
        }

        void requireSameAsInterpreter(ScriptInterpreter& interp, const WaitingProgram& program, const std::string& path)
        {
            const auto vm = interp.getVM();
            if (!vm->isJitEnabled()) return;  // the --no-jit pass
            vm->getJitProfiler()->setHotThreshold(2);
            vm->getOSRManager()->getLoopProfiler().setOsrThreshold(3);
            const std::string compiled = outputOf(interp, path);

            ScriptInterpreter plain;
            plain.getVM()->setJitEnabled(false);
            require(compiled == outputOf(plain, path), "compiled code printed something else than the interpreter");

            for (const auto& function : program.functions)
                require(vm->getJitCodeCache()->contains(vm->getProgram()->id(), function),
                        function + " should still be compiled");
            require(!program.waitsCompiled || vm->getCompiledSuspensions() > 0, "no compiled function waited");
            for (const auto& [id, profile] : vm->getOSRManager()->getLoopProfiler().getProfiles())
                require(!profile.osrFailed, "a loop failed to compile: " +
                        std::string(vm::jit::osrBailoutReasonName(profile.bailoutReason)));
        }
    }

    namespace
    {
        // 50 compiled calls wait at once, each with two objects that refer to
        // each other, an array and two objects of its own frame.
        const std::string kHolding =
            "import * from \"primitives/Int.mt\";\n"
            "class Node {\n  public Node? other = null;\n  public int n;\n"
            "  public constructor(int n) { this.n = n; }\n}\n"
            "class Point {\n  public int x;\n  public int y;\n"
            "  public constructor(int x, int y) { this.x = x; this.y = y; }\n"
            "  public function sum(): int { return this.x + this.y; }\n}\n"
            "function async settled(): Promise<Int> { return new Int(0); }\n"
            "function async later(): Promise<Int> { await delay(0); return new Int(7); }\n"
            "function async hold(int i, Promise<Int> gate): Promise<Int> {\n"
            "  Node a = new Node(i);\n  Node b = new Node(i * 2);\n  a.other = b;\n  b.other = a;\n"
            "  Int[] boxes = new Int[2];\n  boxes[1] = new Int(i + 5);\n  Point p = new Point(i, 1);\n"
            "  for (int j = 0; j < 2; j++) { Point q = new Point(j, i); p.y = p.y + q.sum(); }\n"
            "  int got = i * 3 + (await gate).getValue() + p.sum();\n  Node? other = a.other;\n"
            "  return new Int(got + (other == null ? -1000000 : other.n) + boxes[1].getValue());\n}\n"
            "class App {\n  public static int sum = 0;\n"
            "  public static function async all(): Promise<Int> {\n"
            "    for (int i = 0; i < 120; i++) { await hold(i, settled()); }\n"
            "    Promise<Int> gate = later();\n    Promise<Int>[] held = new Promise<Int>[50];\n"
            "    for (int i = 0; i < 50; i++) { held[i] = hold(i, gate); }\n"
            "    __native__myt694_collect();\n"
            "    for (int i = 0; i < 50; i++) { App::sum = App::sum + (await held[i]).getValue(); }\n"
            "    return new Int(App::sum);\n  }\n"
            "  public static function start(): void { App::all(); }\n"
            "  public static function getSum(): int { return App::sum; }\n}\n";

        value::Value collectNow(void*, environment::NativeContext&, std::span<const value::Value>)
        {
            require(gc::GC::forceCollect(), "the collection should have run");
            return value::Value(std::monostate{});
        }

        void checkCollection(ScriptInterpreter& interp)
        {
            const auto vm = interp.getVM();
            if (vm->isJitEnabled()) vm->getJitProfiler()->setHotThreshold(2);
            interp.getEnvironment()->getNativeRegistry()->registerNativeFunction("__native__myt694_collect",
                                                                                 {nullptr, collectNow});
            TempProjects projects("compiled_waits");
            loadWithLibraries(interp, projects.program(kHolding), {});
            interp.callStaticMethod("App", "start", {});
            vm->ensureEventLoop()->run();
            // Each: 9 times its number, and 14.
            const int64_t sum = value::asInt(interp.callStaticMethod("App", "getSum", {}));
            require(sum == 9 * 1225 + 50 * 14, "the calls gave " + std::to_string(sum));
            require(!vm->isJitEnabled() || vm->getCompiledSuspensions() >= 50, "fifty compiled calls should have waited");
        }

        // A compiled function that is not async waits with blockOn while the
        // collector runs: what it holds is in its native frame only.
        const std::string kBlocking =
            "import * from \"primitives/Int.mt\";\n"
            "class Node {\n  public Node? other = null;\n  public int n;\n"
            "  public constructor(int n) { this.n = n; }\n}\n"
            "class Point {\n  public Node held;\n  public constructor(Node held) { this.held = held; }\n"
            "  public function sum(): int { return this.held.n; }\n}\n"
            "function async gate(bool waits): Promise<Int> {\n"
            "  if (waits) { await delay(0); __native__myt694_collect(); }\n  return new Int(7);\n}\n"
            "function hold(int i, bool waits): int {\n"
            "  Node a = new Node(i);\n  Node b = new Node(i * 2);\n  a.other = b;\n  b.other = a;\n"
            "  Node[] nodes = new Node[1];\n  nodes[0] = new Node(i + 5);\n  nodes[0].other = nodes[0];\n"
            "  Point p = new Point(new Node(1));\n"
            "  int got = i * 3 + blockOn(gate(waits)).getValue() + p.sum();\n"
            "  Node? other = a.other;\n  Node? self = nodes[0].other;\n"
            "  return got + (other == null ? -1000000 : other.n) + (self == null ? -1000000 : self.n);\n}\n"
            "class App {\n  public static function run(): int {\n    int sum = 0;\n"
            "    for (int i = 0; i < 120; i++) { sum = sum + hold(i, i >= 110); }\n    return sum;\n  }\n}\n";

        void checkCollectionBelowBlockOn(ScriptInterpreter& interp)
        {
            const auto vm = interp.getVM();
            if (vm->isJitEnabled()) vm->getJitProfiler()->setHotThreshold(2);
            interp.getEnvironment()->getNativeRegistry()->registerNativeFunction("__native__myt694_collect",
                                                                                 {nullptr, collectNow});
            TempProjects projects("compiled_block_on");
            loadWithLibraries(interp, projects.program(kBlocking), {});
            // Each: 6 times its number, and 13.
            const int64_t sum = value::asInt(interp.callStaticMethod("App", "run", {}));
            require(sum == 6 * 7140 + 120 * 13, "the calls gave " + std::to_string(sum));
            require(!vm->isJitEnabled() || vm->getJitCodeCache()->contains(vm->getProgram()->id(), "hold/int,bool"),
                    "hold should be compiled");
        }
    }

    void AwaitTestSuite::addCompiledCodeTests()
    {
        for (const auto& program : kPrograms)
        {
            const std::string path = passPath + program.file;
            addOutputVerificationTest("MYT-694 " + program.name, path);
            addMtcRoundTripTest("MYT-694 " + program.name + " (.mtc)", path);
            addInterpreterCallbackTest("MYT-694 " + program.name + " (compiled)", "",
                [program, path](ScriptInterpreter& interp) { requireSameAsInterpreter(interp, program, path); });
        }
        addInterpreterCallbackTest("MYT-694 A Collection While Compiled Calls Wait", "", checkCollection);
        addInterpreterCallbackTest("MYT-694 A Collection While Compiled Code Is In blockOn", "", checkCollectionBelowBlockOn);
    }
}
