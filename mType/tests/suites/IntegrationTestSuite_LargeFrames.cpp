#include "IntegrationTestSuite.hpp"
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>
#include <asmjit/x86.h>
#include "../testFramework/SmallStackThread.hpp"
#include "../testFramework/TempProjects.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/NativeRegistry.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/jit/JitCodeCache.hpp"
#include "../../vm/jit/JitCompiler.hpp"
#include "../../vm/jit/JitEmissionState.hpp"
#include "../../vm/jit/JitProfiler.hpp"
#include "../../vm/jit/LoopProfiler.hpp"
#include "../../vm/jit/OSRManager.hpp"
#include "../../vm/optimization/InlineAnalysis.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"
#include "../../vm/runtime/utils/NativeStack.hpp"

// MYT-745: a compiled frame larger than a page used to skip the guard page of
// the native stack, which ended the process, and a function of tens of
// thousands of instructions took the JIT seconds and gigabytes.
namespace tests::testSuite
{
    using namespace testFramework;
    using services::ScriptInterpreter;
    using vm::jit::JitCompiler;
    using vm::jit::OSRBailoutReason;

    namespace
    {
        constexpr std::size_t kMegabyte = 1024 * 1024;

        void require(bool condition, const std::string& message)
        {
            if (!condition) throw std::runtime_error(message);
        }

        // === The frame itself ===

        // Compiles a function with `bytes` of locals that writes the low end
        // of them first.
        OSRBailoutReason compileFrame(vm::jit::JitCodeCache& cache, uint32_t bytes)
        {
            asmjit::CodeHolder code;
            code.init(cache.getRuntime().environment());
            asmjit::x86::Compiler cc(&code);
            asmjit::FuncNode* func = cc.add_func(asmjit::FuncSignature::build<void, vm::jit::JitContext*>());
            const asmjit::x86::Mem area = cc.new_stack(bytes, 8);
            cc.mov(area.clone_resized(1), 1);
            cc.ret();
            cc.end_func();
            return vm::jit::finalizeAndStore(cc, code, func, cache, 1, "frame" + std::to_string(bytes));
        }

        void checkFramesOfEverySize()
        {
            constexpr uint32_t kLargest = static_cast<uint32_t>(vm::runtime::utils::nativeStack::kMaxJitFrame);
            vm::jit::JitCodeCache cache;
            for (const uint32_t bytes : {64u, 4000u, 4096u, 4200u, 8192u, 12000u, 20000u, kLargest - 64u})
            {
                require(compileFrame(cache, bytes) == OSRBailoutReason::NONE,
                        "a frame of " + std::to_string(bytes) + " bytes should compile");
                // On a new thread nothing below the first page was used yet.
                const auto function = cache.lookup(1, "frame" + std::to_string(bytes));
                runOnThreadWithStack(kMegabyte, [function] { function(nullptr); });
            }
            require(compileFrame(cache, kLargest + 1) == OSRBailoutReason::FRAME_TOO_LARGE,
                    "a frame above the limit should be refused");
        }

        // === Scripts with such frames ===

        struct Recursion
        {
            size_t locals;
            std::string type;
            std::string value;  // of each variable; a # is its number
            OSRBailoutReason reason;
        };

        // A page, several pages, and above the limits of the JIT.
        const std::vector<Recursion> kRecursions = {
            {150, "Int", "new Int(n + #)", OSRBailoutReason::NONE},
            {550, "Int", "new Int(n + #)", OSRBailoutReason::NONE},
            {950, "Int", "new Int(#)", OSRBailoutReason::FRAME_TOO_LARGE},
            {900, "int", "n + #", OSRBailoutReason::NONE},
            {1100, "int", "n + #", OSRBailoutReason::LOCAL_COUNT_EXCEEDED},
        };

        // `r` keeps the variables over its call of itself.
        std::string recursionSource(const Recursion& shape)
        {
            std::string declare;
            std::string add;
            for (size_t i = 0; i < shape.locals; ++i)
            {
                const std::string number = std::to_string(i);
                std::string value = shape.value;
                value.replace(value.find('#'), 1, number);
                declare += "    " + shape.type + " a" + number + " = " + value + ";\n";
                add += (i % 10 == 0 ? "    s = s + a" : " + a") + number + (i % 10 == 9 ? ";\n" : "");
            }
            if (shape.locals % 10 != 0) add += ";\n";
            return "import * from \"primitives/Int.mt\";\n"
                   "function r(int n): int {\n" + declare +
                   "    if (n <= 0) { return 0; }\n    int s = r(n - 1);\n" + add +
                   "    return s % 1000003;\n}\n"
                   "class App {\n  public static function down(int n): int { return r(n); }\n"
                   // The loop of `spin` is compiled, `spin` itself is not.
                   "  public static function spin(int n): int {\n" + declare +
                   "    int s = 0;\n    for (int i = 0; i < 2000; i++) {\n      s = (s + i) % 1000003;\n    }\n" + add +
                   "    return s % 1000003;\n  }\n}\n";
        }

        int64_t sumOfLocals(const Recursion& shape, int64_t n)
        {
            const auto count = static_cast<int64_t>(shape.locals);
            const bool addsN = shape.value.find("n + ") != std::string::npos;
            return (addsN ? count * n : 0) + count * (count - 1) / 2;
        }

        int64_t expectedDown(const Recursion& shape, int64_t n)
        {
            int64_t s = 0;
            for (int64_t level = 1; level <= n; ++level) s = (s + sumOfLocals(shape, level)) % 1000003;
            return s;
        }

        void requireCall(ScriptInterpreter& interp, const std::string& method, int64_t argument, int64_t expected)
        {
            const value::Value result = interp.callStaticMethod("App", method, {value::Value(argument)});
            require(value::isInt(result) && value::asInt(result) == expected,
                    "App::" + method + "(" + std::to_string(argument) + "): expected " + std::to_string(expected) +
                        ", got " + (value::isInt(result) ? std::to_string(value::asInt(result)) : "no int"));
        }

        bool isCompiled(ScriptInterpreter& interp, const std::string& function)
        {
            const auto vm = interp.getVM();
            return vm->getJitCodeCache()->contains(vm->getProgram()->id(), function);
        }

        // Functions and loops are compiled after these counts, whatever
        // --jit-threshold and --osr-threshold say.
        void setThresholds(ScriptInterpreter& interp)
        {
            const auto vm = interp.getVM();
            if (!vm->isJitEnabled()) return;
            vm->getJitProfiler()->setHotThreshold(100);
            vm->getOSRManager()->getLoopProfiler().setOsrThreshold(500);
        }

        uint64_t refusals(ScriptInterpreter& interp, OSRBailoutReason reason)
        {
            return interp.getVM()->getJitCompiler()->getFunctionBailoutReasons()[static_cast<size_t>(reason)];
        }

        void checkRecursion(ScriptInterpreter& interp, const Recursion& shape)
        {
            TempProjects projects("largeframes");
            loadWithLibraries(interp, projects.program(recursionSource(shape)), {});
            setThresholds(interp);
            for (int i = 0; i < 60; ++i) requireCall(interp, "down", 2, expectedDown(shape, 2));
            // The default for a thread of the system, and a small one. The last
            // recursion is deeper than compiled frames may nest there: the
            // interpreter goes on.
            for (const std::size_t stack : {kMegabyte, kMegabyte / 2})
                runOnThreadWithStack(stack, [&] {
                    for (const int64_t depth : {30, 300}) requireCall(interp, "down", depth, expectedDown(shape, depth));
                });
            requireCall(interp, "spin", 7, (1999000 % 1000003 + sumOfLocals(shape, 7)) % 1000003);

            if (!interp.getVM()->isJitEnabled()) return;
            const bool compiles = shape.reason == OSRBailoutReason::NONE;
            require(isCompiled(interp, "r/int") == compiles,
                    std::string("the function should ") + (compiles ? "" : "not ") + "be compiled");
            require(compiles || refusals(interp, shape.reason) == 1,
                    std::string("the refusal should be counted as ") + vm::jit::osrBailoutReasonName(shape.reason));
        }

        // === Code too large to compile ===

        std::string statements(size_t count)
        {
            std::string text;
            for (size_t i = 0; i < count; ++i) text += "      s = (s * 3 + n + " + std::to_string(i) + ") % 1009;\n";
            return text;
        }

        // `line` is a function of `count` statements, `loop` one with such a
        // loop. The host's own calls run in the interpreter, so it calls
        // `callLine`, whose call runs the compiled code.
        std::string longSource(size_t count)
        {
            return "class App {\n  public static function line(int n): int {\n    int s = 0;\n" + statements(count) +
                   "    return s;\n  }\n"
                   "  public static function callLine(int n): int { return App::line(n); }\n"
                   "  public static function loop(int n): int {\n    int s = 0;\n"
                   "    for (int i = 0; i < 600; i++) {\n" + statements(count) + "    }\n    return s;\n  }\n}\n";
        }

        int64_t runStatements(size_t count, int64_t n, int rounds)
        {
            int64_t s = 0;
            for (int round = 0; round < rounds; ++round)
                for (size_t i = 0; i < count; ++i) s = (s * 3 + n + static_cast<int64_t>(i)) % 1009;
            return s;
        }

        void checkLongCode(ScriptInterpreter& interp, size_t count, OSRBailoutReason reason)
        {
            TempProjects projects("longcode");
            loadWithLibraries(interp, projects.program(longSource(count)), {});
            setThresholds(interp);
            for (int i = 0; i < 150; ++i) requireCall(interp, "callLine", 5, runStatements(count, 5, 1));
            requireCall(interp, "loop", 5, runStatements(count, 5, 600));
            const auto vm = interp.getVM();
            if (vm->isJitEnabled())
            {
                const size_t instructions = vm->getProgram()->getFunction("App::line/int$static")->instructionCount;
                const bool compiles = reason == OSRBailoutReason::NONE;
                require((instructions <= JitCompiler::MAX_COMPILED_INSTRUCTIONS) == compiles,
                        "the function has " + std::to_string(instructions) + " instructions");
                require(isCompiled(interp, "App::line/int$static") == compiles, "wrong decision on the long function");
                require(compiles || refusals(interp, reason) == 1, "the refused function should be counted");
                for (const auto& [id, loop] : vm->getOSRManager()->getLoopProfiler().getProfiles())
                {
                    if (loop.iterationCount < 500) continue;  // a loop of the library
                    require(loop.osrCompiled == compiles && loop.bailoutReason == reason,
                            std::string("wrong decision on the long loop: ") +
                                vm::jit::osrBailoutReasonName(loop.bailoutReason));
                }
            }
        }

        // === Small methods called hundreds of times ===

        constexpr int kCalls = 900;

        std::string callsSource()
        {
            std::string calls;
            for (int i = 0; i < kCalls; ++i) calls += "    s = s + p.mix(s + " + std::to_string(i) + ");\n";
            return "class Mixer {\n  public int a;\n  public int b;\n"
                   "  public constructor(int a, int b) { this.a = a; this.b = b; }\n"
                   "  public function mix(int x): int {\n    int r = this.a * x + this.b;\n    r = r % 1009 + this.a;\n"
                   "    r = r * 3 + this.b * x;\n    return r % 1009;\n  }\n}\n"
                   "class App {\n  private static Mixer mixer = new Mixer(3, 5);\n"
                   "  public static function run(int s): int {\n    Mixer p = App::mixer;\n" + calls + "    return s;\n  }\n"
                   "  public static function callRun(int s): int { return App::run(s); }\n}\n";
        }

        int64_t runCalls(int64_t s)
        {
            for (int i = 0; i < kCalls; ++i)
            {
                const int64_t x = s + i;
                s += (((3 * x + 5) % 1009 + 3) * 3 + 5 * x) % 1009;
            }
            return s;
        }

        // Pasting every one of the calls made a body four times the limit.
        void checkManyInlinedCalls(ScriptInterpreter& interp)
        {
            TempProjects projects("manycalls");
            loadWithLibraries(interp, projects.program(callsSource()), {});
            setThresholds(interp);
            for (int i = 0; i < 150; ++i) requireCall(interp, "callRun", i, runCalls(i));
            const auto vm = interp.getVM();
            if (!vm->isJitEnabled()) return;
            using vm::optimization::InlineDecision;
            const auto& decisions = vm->getJitCompiler()->getInlineDecisions().perReasonMethod;
            const uint64_t inlined = decisions[static_cast<size_t>(InlineDecision::INLINE)];
            const uint64_t left = decisions[static_cast<size_t>(InlineDecision::CALLER_TOO_BIG)];
            require(isCompiled(interp, "App::run/int$static"), "the function should be compiled");
            require(inlined > 0 && left > inlined,
                    "calls inlined: " + std::to_string(inlined) + ", left: " + std::to_string(left));
        }

        // === The arguments of a compiled call ===

        using Watched = std::vector<std::weak_ptr<runtimeTypes::klass::ObjectInstance>>;

        value::Value watch(void* userData, environment::NativeContext&, std::span<const value::Value> arguments)
        {
            static_cast<Watched*>(userData)->push_back(value::asObject(arguments[0]));
            return std::monostate{};
        }

        value::Value countAlive(void* userData, environment::NativeContext&, std::span<const value::Value>)
        {
            int64_t alive = 0;
            for (const auto& object : *static_cast<Watched*>(userData)) alive += object.expired() ? 0 : 1;
            static_cast<Watched*>(userData)->clear();
            return value::Value(alive);
        }

        // `run...` counts the arguments that outlive their call.
        const std::string kSinkSource =
            "import * from \"exceptions/Exception.mt\";\n"
            "class Node { public int id; public constructor(int id) { this.id = id; } }\n"
            "class Sink {\n  public int sum = 0;\n  public constructor() { }\n"
            "  public function guarded(Node n, int i, float f): void {\n"
            "    try { this.sum = this.sum + i + n.id; } catch (Exception e) { this.sum = 0; }\n  }\n"
            "  public function counted(int i, Node n, bool b, int j): void {\n"
            "    for (int k = 0; k < 3; k++) { this.sum = this.sum + i * n.id + k; }\n"
            "    for (int k = 0; k < 3; k++) { this.sum = this.sum % 1009 + k * j; }\n  }\n}\n"
            "class App {\n  private static Sink sink = new Sink();\n"
            "  private static function make(int i): Node { Node n = new Node(i); __native__h_watch(n); return n; }\n"
            "  private static function alive(): int { return __native__h_alive(); }\n"
            "  public static function guarded(int i): int {\n"
            "    Sink s = App::sink;\n    s.guarded(App::make(i), i, 0.5);\n    return App::alive();\n  }\n"
            "  public static function counted(int i): int {\n"
            "    Sink s = App::sink;\n    s.counted(i, App::make(i), i > 7, i);\n    return App::alive();\n  }\n"
            "  public static function runGuarded(int rounds): int {\n"
            "    int alive = 0;\n    for (int i = 0; i < rounds; i++) { alive = alive + App::guarded(i); }\n    return alive;\n  }\n"
            "  public static function runCounted(int rounds): int {\n"
            "    int alive = 0;\n    for (int i = 0; i < rounds; i++) { alive = alive + App::counted(i); }\n    return alive;\n  }\n}\n";

        // An argument beside primitive ones used to stay in the compiled
        // frame, any argument in the slots of the call, so the object lived on
        // after the call.
        void checkArgumentsAreReleased(ScriptInterpreter& interp)
        {
            Watched watched;
            const auto natives = interp.getEnvironment()->getNativeRegistry();
            natives->registerNativeFunction("__native__h_watch", {&watched, watch});
            natives->registerNativeFunction("__native__h_alive", {&watched, countAlive});
            TempProjects projects("releasedargs");
            loadWithLibraries(interp, projects.program(kSinkSource), {});
            setThresholds(interp);
            for (const std::string method : {"runGuarded", "runCounted"}) requireCall(interp, method, 1000, 0);
            if (!interp.getVM()->isJitEnabled()) return;
            for (const std::string method : {"App::guarded/int$static", "App::counted/int$static"})
                require(isCompiled(interp, method), method + " should be compiled");
        }
    }

    void IntegrationTestSuite::setupLargeFrameTests()
    {
        addCallbackTest("MYT-745 Compiled Frames Of Every Size", "",
                        [](services::ScriptAPI&) { checkFramesOfEverySize(); });
        for (const Recursion& shape : kRecursions)
            addInterpreterCallbackTest("MYT-745 Recursion Of A Function With " + std::to_string(shape.locals) + " " +
                                           shape.type + " Variables", "",
                                       [shape](ScriptInterpreter& interp) { checkRecursion(interp, shape); });
        addInterpreterCallbackTest("MYT-745 Long Function And Loop", "", [](ScriptInterpreter& interp) {
            checkLongCode(interp, 600, OSRBailoutReason::NONE);
        });
        addInterpreterCallbackTest("MYT-745 Function And Loop Too Long To Compile", "", [](ScriptInterpreter& interp) {
            checkLongCode(interp, 1500, OSRBailoutReason::TOO_MANY_INSTRUCTIONS);
        });
        addInterpreterCallbackTest("MYT-745 Many Calls Of A Small Method", "", checkManyInlinedCalls);
        addInterpreterCallbackTest("MYT-745 Arguments Of A Compiled Call Are Released", "", checkArgumentsAreReleased);
    }
}
