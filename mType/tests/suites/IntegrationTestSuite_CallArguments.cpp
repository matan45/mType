#include "IntegrationTestSuite.hpp"
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>
#include "../testFramework/SmallStackThread.hpp"
#include "../testFramework/TempProjects.hpp"
#include "../testFramework/WatchedObjects.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/jit/JitCodeCache.hpp"
#include "../../vm/jit/JitProfiler.hpp"
#include "../../vm/jit/LoopProfiler.hpp"
#include "../../vm/jit/OSRManager.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-754: compiled code hands its operand slots to the function it calls. The
// callee owns the arguments: an object it overwrites its parameter with, or
// leaves with an exception, is not kept alive by the caller.
namespace tests::testSuite
{
    using namespace testFramework;
    using services::ScriptInterpreter;

    namespace
    {
        void require(bool condition, const std::string& message)
        {
            if (!condition) throw std::runtime_error(message);
        }

        // One way to call something with five arguments.
        struct Callee
        {
            std::string name;
            std::string call;      // takes the arguments in parentheses, or "" for a constructor
            std::string result;    // what of the call is the int
            std::string compiled;  // the callee, when the JIT compiles it
        };

        const std::string kParameters = "Node,int,Node,int,Node";
        const std::vector<Callee> kCallees = {
            {"Function", "take", "", "take/" + kParameters},
            {"Static", "App::takeStatic", "", "App::takeStatic/" + kParameters + "$static"},
            {"Method", "App::sink.takeAll", "", "Sink::takeAll/" + kParameters},
            {"Interface", "App::taker.take", "", "Sink::take/" + kParameters},
            {"Lambda", "App::lambda.take", "", ""},
            {"Constructor", "new Made", ".alive", ""},
            {"ValueConstructor", "new MadeValue", ".alive", ""},
        };

        // Overwrites two of its parameters, then throws or counts.
        std::string body(const std::string& finish)
        {
            return "{ n = new Node(-1); m = n; if (mode == 1) { throw new Exception(\"stop\"); } " + finish + " }\n";
        }

        // once<Name>(i, mode) calls with new objects. mode 1 throws from the
        // callee, mode 2 while the third argument is evaluated. guard<Name>
        // catches what once<Name> throws, direct<Name> what it calls throws.
        // run<Name> counts the objects that outlive their call.
        std::string source()
        {
            const std::string parameters = "(Node n, int mode, Node m, int i, Node o)";
            const std::string count = body("return App::alive();");
            std::string text =
                "import * from \"exceptions/Exception.mt\";\n"
                "class Node { public int id; public constructor(int id) { this.id = id; } }\n"
                "interface Taker { function take" + parameters + ": int; }\n"
                "class Made {\n  public int alive = 0;\n  public constructor" + parameters + " " +
                body("this.alive = App::alive();") + "}\n"
                "value class MadeValue {\n  public int alive;\n  public constructor" + parameters + " " +
                body("this.alive = App::alive();") + "}\n"
                "class Sink implements Taker {\n  public constructor() { }\n"
                "  public function takeAll" + parameters + ": int " + count +
                "  @Override\n  public function take" + parameters + ": int " + count + "}\n"
                "function take" + parameters + ": int " + count +
                "class App {\n  public static Sink sink = new Sink();\n  public static Taker taker = new Sink();\n"
                "  public static Taker lambda = (n, mode, m, i, o) -> " + body("return App::alive();") +
                ";\n  public static int thrown = 0;\n"
                "  public static function alive(): int { return __native__h_alive(); }\n"
                "  public static function make(int i): Node { Node n = new Node(i); __native__h_watch(n); return n; }\n"
                "  public static function third(int i, int mode): Node {\n"
                "    if (mode == 2) { throw new Exception(\"third\"); }\n    return App::make(i);\n  }\n"
                "  public static function takeStatic" + parameters + ": int " + count;
            for (const Callee& callee : kCallees)
                text += "  public static function once" + callee.name + "(int i, int mode): int {\n"
                        "    return " + callee.call + "(App::make(i), mode, App::third(i, mode), i, new Node(i))" +
                        callee.result + ";\n  }\n"
                        "  public static function guard" + callee.name + "(int i): int {\n"
                        "    try { return App::once" + callee.name + "(i, i % 3); }\n"
                        "    catch (Exception e) { App::thrown = App::thrown + 1; }\n    return App::alive();\n  }\n"
                        "  public static function direct" + callee.name + "(int i): int {\n"
                        "    try { return " + callee.call +
                        "(App::make(i), i % 3, App::third(i, i % 3), i, App::make(i))" + callee.result + "; }\n"
                        "    catch (Exception e) { App::thrown = App::thrown + 1; }\n    return App::alive();\n  }\n"
                        "  public static function run" + callee.name + "(int rounds): int {\n    int alive = 0;\n"
                        "    for (int i = 0; i < rounds; i++) { alive = alive + App::once" + callee.name + "(i, 0); }\n"
                        "    for (int i = 0; i < rounds; i++) { alive = alive + App::guard" + callee.name + "(i); }\n"
                        "    for (int i = 0; i < rounds; i++) { alive = alive + App::direct" + callee.name + "(i); }\n"
                        "    return alive;\n  }\n";
            return text + "}\n";
        }

        void setThresholds(ScriptInterpreter& interp)
        {
            const auto vm = interp.getVM();
            if (!vm->isJitEnabled()) return;
            vm->getJitProfiler()->setHotThreshold(100);
            vm->getOSRManager()->getLoopProfiler().setOsrThreshold(500);
        }

        void requireCompiled(ScriptInterpreter& interp, const std::string& function)
        {
            const auto vm = interp.getVM();
            require(!vm->isJitEnabled() || function.empty() ||
                        vm->getJitCodeCache()->contains(vm->getProgram()->id(), function),
                    function + " should be compiled");
        }

        void checkOwnership(ScriptInterpreter& interp, const Callee& callee)
        {
            constexpr int64_t kRounds = 1200;
            const WatchedObjects watched(interp);
            TempProjects projects("callarguments");
            loadWithLibraries(interp, projects.program(source()), {});
            setThresholds(interp);
            const value::Value alive = interp.callStaticMethod("App", "run" + callee.name, {value::Value(kRounds)});
            // direct<Name> watches the last argument, which the callee keeps:
            // one is alive in each call that returns.
            require(value::isInt(alive) && value::asInt(alive) == kRounds / 3,
                    "arguments that outlive their call: " +
                        std::to_string(value::isInt(alive) ? value::asInt(alive) - kRounds / 3 : -1));
            const value::Value thrown = interp.getStaticField("App", "thrown");
            require(value::isInt(thrown) && value::asInt(thrown) == 2 * (2 * kRounds / 3), "two of three calls should throw");
            requireCompiled(interp, "App::once" + callee.name + "/int,int$static");
            requireCompiled(interp, "App::guard" + callee.name + "/int$static");
            requireCompiled(interp, "App::direct" + callee.name + "/int$static");
            requireCompiled(interp, callee.compiled);
        }

        // A recursion of a function with 20 parameters, ints or objects, that
        // never ends: the same error as in the interpreter, on every stack.
        std::string recursionSource(const std::string& type, const std::string& next)
        {
            std::string parameters;
            std::string arguments;
            for (int i = 0; i < 20; ++i)
            {
                const std::string name = "a" + std::to_string(i);
                parameters += (i ? ", " : "") + type + " " + name;
                arguments += i ? ", " + name : next;
            }
            return "class Node { public int id; public constructor(int id) { this.id = id; } }\n"
                   "class App {\n  public static function down(" + parameters + "): int {\n"
                   "    if (" + (type == "int" ? "a0" : "a0.id") + " == 0) { return 0; }\n"
                   "    return 1 + App::down(" + arguments + ");\n  }\n"
                   "  public static function start(int n): int {\n    " + type + " x = " +
                   (type == "int" ? "n" : "new Node(n)") + ";\n    return App::down(x" +
                   [] { std::string rest; for (int i = 1; i < 20; ++i) rest += ", x"; return rest; }() + ");\n  }\n}\n";
        }

        void checkEndlessRecursion(ScriptInterpreter& interp, const std::string& type, const std::string& next)
        {
            constexpr std::size_t kMegabyte = 1024 * 1024;
            TempProjects projects("argumentrecursion");
            loadWithLibraries(interp, projects.program(recursionSource(type, next)), {});
            setThresholds(interp);
            const auto start = [&](int64_t n) { return interp.callStaticMethod("App", "start", {value::Value(n)}); };
            for (int i = 0; i < 60; ++i) require(value::asInt(start(3)) == 3, "three calls deep");
            for (const std::size_t stack : {8 * kMegabyte, kMegabyte, kMegabyte / 2})
                runOnThreadWithStack(stack, [&] {
                    require(value::asInt(start(900)) == 900, "900 calls deep");
                    std::string error = "none";
                    try { (void)start(-1); }
                    catch (const std::exception& e) { error = e.what(); }
                    require(error.find("Stack overflow: Maximum call stack depth of") != std::string::npos,
                            "expected the overflow of the call stack, got: " + error);
                });
            requireCompiled(interp, "App::down/" + [&] {
                std::string types = type;
                for (int i = 1; i < 20; ++i) types += "," + type;
                return types;
            }() + "$static");
        }
    }

    void IntegrationTestSuite::setupCallArgumentTests()
    {
        for (const Callee& callee : kCallees)
            addInterpreterCallbackTest("MYT-754 Arguments Belong To The Callee: " + callee.name, "",
                                       [callee](ScriptInterpreter& interp) { checkOwnership(interp, callee); });
        addInterpreterCallbackTest("MYT-754 Endless Recursion With 20 Ints", "", [](ScriptInterpreter& interp) {
            checkEndlessRecursion(interp, "int", "a0 - 1");
        });
        addInterpreterCallbackTest("MYT-754 Endless Recursion With 20 Objects", "", [](ScriptInterpreter& interp) {
            checkEndlessRecursion(interp, "Node", "new Node(a0.id - 1)");
        });
    }
}
