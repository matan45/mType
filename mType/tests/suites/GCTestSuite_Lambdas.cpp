#include "GCTestSuite.hpp"
#include "CollectorCounts.hpp"
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <variant>
#include <vector>
#include "../testFramework/TempProjects.hpp"
#include "../../gc/CycleDetector.hpp"
#include "../../gc/WriteBarrier.hpp"
#include "../../runtime/EventLoop.hpp"
#include "../../services/ScriptAPI.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/PromiseValue.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/jit/JitProfiler.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-746: a lambda, and the variables a call shares with its lambdas, can be
// part of a cycle.
namespace tests::testSuite
{
    using namespace testFramework;
    using services::ScriptInterpreter;

    namespace
    {
        constexpr int64_t ROUNDS = 40;
        constexpr int64_t SUM = ROUNDS * (ROUNDS - 1) / 2;

        struct Dropped
        {
            std::string name;
            std::string function;  // makes ROUNDS cycles
            int64_t objects;       // in each: objects, lambdas, and the calls they have variables of
            int64_t sum = SUM;
        };

        const std::vector<Dropped> kDropped = {
            {"Reads Its Own Object", "readsItselfs", 3},
            {"Of A Method, Names Nothing", "namesNothings", 3},
            {"Two Of One Call", "readTwices", 4},
            {"Reads A Local Variable", "readsALocals", 3},
            {"Calls Itself", "callsItselfs", 2},
            {"In A Lambda", "nesteds", 5},
            {"Assigned By Another Lambda", "assignedLaters", 3},
            {"Replaced In A Field", "replaceds", 2},
            {"Of A Local Variable, No Cycle", "plains", 0},
        };

        struct Kept
        {
            std::string name;
            std::string function;  // keeps one lambda
            std::string read;      // calls it
            int64_t result;
            int64_t freed = 0;     // what else the call made
        };

        // Each is called with 7.
        const std::vector<Kept> kKept = {
            {"The Other One Of The Call Is Dropped", "keepFirstOfTwo", "one", 21},
            {"Its Variables Are Shared With A Dropped One", "keepOneOfAFrame", "one", 21},
            {"In A List", "keepInList", "listed", 14},
            {"Made In A Lambda", "keepNested", "one", 21},
            // The last object of the loop is still one of the shared variables.
            {"Dropped Ones Share Its Variables", "keepBesideDropped", "one", 21, 4 * 2},
        };

        // What the program asks the host for.
        struct Host
        {
            ScriptInterpreter& interp;
            std::vector<std::shared_ptr<value::PromiseValue>> promises;
        };

        value::Value collectNow(void*, environment::NativeContext&, std::span<const value::Value>)
        {
            CollectorCounts::collect();
            return value::Value(std::monostate{});
        }

        value::Value givePending(void* host, environment::NativeContext&, std::span<const value::Value>)
        {
            auto& promises = static_cast<Host*>(host)->promises;
            promises.push_back(std::make_shared<value::PromiseValue>());
            return value::Value(promises.back());
        }

        // The script has dropped the lambda: this has the only references.
        value::Value collectAndCall(void* host, environment::NativeContext&, std::span<const value::Value> args)
        {
            CollectorCounts::collect();
            return static_cast<Host*>(host)->interp.callLambda(args[0]);
        }

        void registerNatives(Host& host)
        {
            auto& natives = *host.interp.getEnvironment()->getNativeRegistry();
            natives.registerNativeFunction("__native__gcLambda_collect", {nullptr, collectNow});
            natives.registerNativeFunction("__native__gcLambda_pending", {&host, givePending});
            natives.registerNativeFunction("__native__gcLambda_collectAndCall", {&host, collectAndCall});
        }

        class LambdaProgram
        {
        public:
            LambdaProgram(ScriptInterpreter& interp, const std::string& path) : host{interp, {}}
            {
                registerNatives(host);
                auto& vm = *interp.getVM();
                if (vm.isJitEnabled()) vm.getJitProfiler()->setHotThreshold(2);
                interp.runScript(path);
            }

            LambdaProgram(const LambdaProgram&) = delete;  // the natives have its host
            LambdaProgram& operator=(const LambdaProgram&) = delete;

            value::Value call(const std::string& function, const std::vector<value::Value>& args = {})
            {
                return host.interp.callFunction(function, args);
            }
            void requireResult(const std::string& function, const std::vector<value::Value>& args, int64_t expected)
            {
                requireCount(value::asInt(call(function, args)), expected, "what " + function + " gives");
            }

            Host host;
        };

        value::Value number(int64_t n) { return value::Value(n); }

        void checkDropped(LambdaProgram& program, const Dropped& dropped)
        {
            const CollectorCounts counts;
            program.requireResult(dropped.function, {number(ROUNDS)}, dropped.sum);
            counts.requireCollected(ROUNDS * dropped.objects);
        }

        void checkKept(LambdaProgram& program, const Kept& kept)
        {
            const CollectorCounts counts;
            program.call(kept.function, {number(7)});
            program.requireResult(kept.read, {}, kept.result);
            counts.requireCollected(kept.freed);
            program.requireResult(kept.read, {}, kept.result);
        }

        void checkSharedVariable(LambdaProgram& program)
        {
            program.call("makeCounter", {number(5)});
            int64_t count = 5;
            for (int round = 0; round < 3; ++round)
            {
                CollectorCounts::collect();
                program.requireResult("countOn", {}, (count + 3) * 100 + count + 2);
                count += 2;
            }
        }

        void checkRunningLambda(LambdaProgram& program)
        {
            for (int64_t i = 0; i < ROUNDS; ++i) program.requireResult("collectInside", {number(i)}, 3 * i);
        }

        void checkArgumentOfNative(LambdaProgram& program)
        {
            for (int64_t i = 0; i < ROUNDS; ++i) program.requireResult("giveToNative", {number(i)}, i);
        }

        void checkHeldByHost(LambdaProgram& program)
        {
            const CollectorCounts counts;
            auto lambda = program.call("giveToHost", {number(21)});
            counts.requireCollected(0);
            requireCount(value::asInt(program.host.interp.callLambda(lambda)), 42, "what the lambda gives");
            // Native code can have it without a value.
            const auto held = value::asLambda(lambda);
            lambda = value::Value(std::monostate{});
            counts.requireCollected(0);
            requireCount(value::asInt(program.host.interp.callLambda(value::Value(held))), 42, "what it gives then");
        }

        // Each call waits with its lambda; the promise is settled, or nobody has it.
        void checkWaiting(LambdaProgram& program)
        {
            auto& promises = program.host.promises;
            const auto loop = program.host.interp.getVM()->ensureEventLoop();
            program.call("addLaters", {number(ROUNDS)});
            CollectorCounts::collect();
            for (const auto& promise : promises) promise->resolve(program.call("boxed", {number(1)}));
            promises.clear();
            loop->run();
            program.requireResult("added", {}, ROUNDS + 3 * SUM);
        }

        void checkNeverSettled(LambdaProgram& program)
        {
            auto& promises = program.host.promises;
            program.call("startWaits", {number(ROUNDS)});
            const CollectorCounts counts;
            std::vector<std::weak_ptr<value::PromiseValue>> awaited(promises.begin(), promises.end());
            promises.clear();
            // The call, its promise and the one it waits for; object, lambda and variables.
            counts.requireCollected(ROUNDS * 6);
            for (const auto& promise : awaited) requireCount(promise.use_count(), 0, "owners of a promise");
            counts.requireCollected(ROUNDS * 6);
        }

        // Each collection walks through the lambdas too, so there must be few.
        void checkLongList(LambdaProgram& program)
        {
            constexpr int64_t COUNT = 50000;
            const auto& collections = gc::GC::getStats()->totalCollections;
            const size_t before = collections.load();
            program.requireResult("linkUp", {number(COUNT)}, COUNT - 1);
            const size_t ran = collections.load() - before;
            if (ran == 0 || ran > 20)
                throw std::runtime_error(std::to_string(ran) + " collections while the list grew");
        }

        // The time is up after every suspect. The detector keeps the others, and
        // forgets the lambdas it met.
        void checkTimeIsUp()
        {
            using gc::config::GCObjectType;
            auto& tracker = gc::GCTracker::getInstance();
            gc::SuspectBuffer suspects;
            gc::CycleDetector detector(tracker, suspects);
            detector.setReferenceVisitor([&tracker](void* object, std::function<void(const gc::GCEdge&)> visit) {
                gc::visitEdges(object, tracker.getHeader(object)->type, visit);
            });
            const auto lambdaInItsOwnVariable = [&] {
                const auto frame = std::make_shared<vm::runtime::SharedStackFrame>();
                const auto lambda = std::make_shared<vm::runtime::BytecodeLambda>();
                lambda->capturedFrame = frame;
                frame->setLocal(0, value::Value(lambda));
                tracker.registerObject(frame, GCObjectType::SHARED_FRAME);
                tracker.getHeader(frame.get())->color = gc::config::ObjectColor::PURPLE;
                tracker.getHeader(frame.get())->buffered = suspects.addSuspect(frame.get());
                return lambda;
            };
            lambdaInItsOwnVariable();
            const auto held = lambdaInItsOwnVariable();
            lambdaInItsOwnVariable();

            auto tracked = static_cast<int64_t>(tracker.getTotalTrackedObjects());
            size_t left = 3;
            for (const int64_t expected : {2, 0, 2})
            {
                const auto result = detector.collectCycles(std::chrono::milliseconds(0));
                requireCount(static_cast<int64_t>(result.objectsCollected), expected, "objects collected");
                requireCount(static_cast<int64_t>(suspects.size()), static_cast<int64_t>(--left), "suspects left");
                tracked -= expected / 2;  // the variables; only they were known before
                requireCount(static_cast<int64_t>(tracker.getTotalTrackedObjects()), tracked, "objects tracked");
            }
            requireCount(static_cast<int64_t>(held->capturedFrame->locals.size()), 1, "variables of the lambda in use");
            held->capturedFrame.reset();
            tracker.cleanupDeadObjects();
        }

        const std::string kLibrary =
            "public interface Reader { function get(): int; }\n"
            "public class Holder {\n  public int n;\n  public Reader? reader = null;\n"
            "  public constructor(int n) { this.n = n; }\n"
            "  public function link(): void { int k = this.n; this.reader = () -> this.n + k; }\n"
            "  public function read(): int { return this.reader == null ? 0 : this.reader.get(); }\n}\n";
        const std::string kOfLibrary =
            "import lib \"CycleLib\";\nclass App {\n  public static Holder? kept = null;\n"
            "  public static function run(int count): int {\n    int sum = 0;\n"
            "    for (int i = 0; i < count; i++) { Holder h = new Holder(i); h.link(); sum = sum + h.read(); App::kept = h; }\n"
            "    return sum;\n  }\n"
            "  public static function last(): int { return App::kept == null ? -1 : App::kept.read(); }\n}\n";

        void checkLibrary(ScriptInterpreter& interp)
        {
            if (interp.getVM()->isJitEnabled()) interp.getVM()->getJitProfiler()->setHotThreshold(2);
            TempProjects projects("lambda_cycles");
            const auto library = projects.library("CycleLib", kLibrary);
            loadWithLibraries(interp, projects.program(kOfLibrary, "CycleLib"), {library});
            const CollectorCounts counts;
            requireCount(value::asInt(interp.callStaticMethod("App", "run", {number(ROUNDS)})), 2 * SUM, "the sum");
            counts.requireCollected((ROUNDS - 1) * 3);
            requireCount(value::asInt(interp.callStaticMethod("App", "last", {})), 2 * (ROUNDS - 1), "the last one");
        }
    }

    void GCTestSuite::addLambdaTests()
    {
        const std::string path = passPath + "cyclesOfLambdas.mt";
        const auto add = [&](const std::string& name, const auto& check) {
            addInterpreterCallbackTest(name, "", [path, check](ScriptInterpreter& interp) {
                LambdaProgram program(interp, path);
                check(program);
            });
        };
        for (const auto& dropped : kDropped)
            add("A Dropped Lambda: " + dropped.name, [dropped](LambdaProgram& program) { checkDropped(program, dropped); });
        for (const auto& kept : kKept)
            add("A Lambda In Use: " + kept.name, [kept](LambdaProgram& program) { checkKept(program, kept); });
        add("A Lambda In Use: Two Assign One Variable", checkSharedVariable);
        add("A Lambda In Use: It Runs", checkRunningLambda);
        add("A Lambda In Use: An Argument Of A Native Function", checkArgumentOfNative);
        add("A Lambda In Use: The Host Has It", checkHeldByHost);
        add("A Lambda In Use: Of A Call That Waits", checkWaiting);
        add("A Lambda In Use: In Every Node Of A Long List", checkLongList);
        add("A Dropped Lambda: Of A Call That Waits For Ever", checkNeverSettled);
        addCallbackTest("A Collection Without Time Keeps Its Suspects, With Lambdas", "",
                        [](services::ScriptAPI&) { checkTimeIsUp(); });
        addInterpreterCallbackTest("A Dropped Lambda: Of A Library", "", checkLibrary);
    }
}
