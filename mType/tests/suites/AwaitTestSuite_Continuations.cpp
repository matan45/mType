#include "AwaitTestSuite.hpp"
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "../testFramework/TempProjects.hpp"
#include "../../gc/GC.hpp"
#include "../../runtime/EventLoop.hpp"
#include "../../services/ProgramEnd.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/PromiseValue.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"
#include "../../vm/runtime/context/AsyncContinuation.hpp"

// MYT-690: calls that wait at an `await`, from the outside: where their frame
// goes, what keeps them alive and what ends them.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;
    using vm::runtime::AsyncContinuation;
    using vm::runtime::CallFrame;

    namespace
    {
        void require(bool condition, const std::string& message)
        {
            if (!condition) throw std::runtime_error(message);
        }

        void requireNumber(int64_t got, int64_t expected, const std::string& what)
        {
            require(got == expected, what + ": expected " + std::to_string(expected) + ", got " + std::to_string(got));
        }

        value::Value number(int64_t n) { return value::Value(n); }

        std::vector<value::Value> numbers(int64_t count)
        {
            std::vector<value::Value> values;
            for (int64_t i = 0; i < count; ++i) values.push_back(number(100 + i));
            return values;
        }

        void checkAnotherDepth()
        {
            std::vector<value::Value> stack = numbers(3);
            std::vector<CallFrame> calls(2);
            calls.back().frameBase = 3;
            calls.back().localBase = 4;
            calls.back().returnAddress = 17;
            for (const int64_t n : {7, 8, 9}) stack.push_back(number(n));

            AsyncContinuation call({}, std::make_shared<value::PromiseValue>());
            call.takeTopCall(calls, stack, 42, std::make_shared<value::PromiseValue>());
            require(call.isWaiting() && call.awaitAt() == 42, "it should wait at 42");
            requireNumber(static_cast<int64_t>(stack.size()), 3, "values left to the callers");
            requireNumber(static_cast<int64_t>(calls.size()), 1, "calls left");

            stack = numbers(10);
            calls.resize(5);
            call.putBack(calls, stack);
            const CallFrame& frame = calls.back();
            require(!call.isWaiting() && frame.isResumed, "it should run on");
            requireNumber(static_cast<int64_t>(frame.frameBase), 10, "frame base");
            requireNumber(static_cast<int64_t>(frame.localBase), 11, "local base");
            requireNumber(value::asInt(stack[frame.localBase]), 8, "its first local");
            require(frame.returnAddress == AsyncContinuation::END_OF_CALL, "its return should end the loop");
        }

        // The promises __native__myt690_pending() gave the script.
        struct Pending
        {
            std::vector<std::weak_ptr<value::PromiseValue>> given;
            std::vector<std::shared_ptr<value::PromiseValue>> held;  // the first `toHold` of them
            size_t toHold = 0;

            int64_t alive() const
            {
                return std::count_if(given.begin(), given.end(), [](const auto& promise) { return !promise.expired(); });
            }
        };

        value::Value givePending(void* userData, environment::NativeContext&, std::span<const value::Value>)
        {
            auto& pending = *static_cast<Pending*>(userData);
            auto promise = std::make_shared<value::PromiseValue>();
            pending.given.push_back(promise);
            if (pending.held.size() < pending.toHold) pending.held.push_back(promise);
            return value::Value(std::move(promise));
        }

        const std::string kSource =
            "import * from \"primitives/Int.mt\";\nimport * from \"exceptions/Exception.mt\";\n"
            "class Holder {\n  public Promise<Int> promise;\n  public int number;\n"
            "  public constructor(int number) { this.number = number; this.promise = __native__myt690_pending(); }\n}\n"
            "class Log {\n  public static int sum = 0;\n  public static int started = 0;\n"
            "  public static function getSum(): int { return Log::sum; }\n"
            "  public static function getStarted(): int { return Log::started; }\n"
            "  public static function box(int n): Int { return new Int(n); }\n}\n"
            "class Waits {\n"
            // Only the frame of the call holds the promise it waits for.
            "  public static function async own(Holder holder): Promise<Int> {\n"
            "    Holder other = new Holder(holder.number * 10);\n    Int got = await holder.promise;\n"
            "    Log::sum = Log::sum + holder.number + other.number + got.getValue();\n    return got;\n  }\n"
            "  public static function begin(int count): void {\n"
            "    for (int i = 1; i <= count; i++) { Waits::own(new Holder(i)); }\n  }\n"
            "  public static function async direct(): Promise<Int> { return await __native__myt690_pending(); }\n"
            "  public static function async link(Promise<Int> last): Promise<Int> { return await last; }\n"
            "  public static function chain(int count): void {\n    Promise<Int> last = Waits::direct();\n"
            "    for (int i = 0; i < count; i++) { last = Waits::link(last); }\n  }\n"
            "  public static function async twice(Holder first, Holder second): Promise<Int> {\n"
            "    Int one = await first.promise;\n    Int two = await second.promise;\n"
            "    Log::sum = one.getValue() * 100 + two.getValue() * 10 + first.number + second.number;\n    return two;\n  }\n"
            "  public static function beginTwice(): void { Waits::twice(new Holder(3), new Holder(4)); }\n}\n";

        const std::string kWaitingMain =
            "Log::started = Log::started + 1;\nHolder mine = new Holder(5);\nInt got = await mine.promise;\n"
            "Log::sum = Log::sum + mine.number + got.getValue();\n";

        class Script
        {
        public:
            Script(ScriptInterpreter& interp, const std::string& main, size_t toHold)
                : interp(interp), projects("waiting_calls")
            {
                pending.toHold = toHold;
                interp.getEnvironment()->getNativeRegistry()->registerNativeFunction("__native__myt690_pending",
                                                                                     {&pending, givePending});
                loadWithLibraries(interp, projects.program(kSource + main), {});
            }

            void call(const std::string& method, const std::vector<value::Value>& args = {})
            {
                interp.callStaticMethod("Waits", method, args);
            }
            void settle(size_t index, int64_t n) { pending.held[index]->resolve(interp.callStaticMethod("Log", "box", {number(n)})); }
            void runLoop() { interp.getVM()->ensureEventLoop()->run(); }
            void begin() { interp.getVM()->execute(*interp.getVM()->getProgram()); }
            void requireLog(const std::string& getter, int64_t expected, const std::string& when)
            {
                requireNumber(value::asInt(interp.callStaticMethod("Log", getter, {})), expected, getter + " " + when);
            }

            ScriptInterpreter& interp;
            TempProjects projects;
            Pending pending;
        };

        size_t collected()
        {
            const size_t before = gc::GC::getStats()->objectsCollected.load();
            require(gc::GC::forceCollect(), "the collection should have run");
            return gc::GC::getStats()->objectsCollected.load() - before;
        }

        // What waits for a promise only its own frame holds is garbage. A call
        // whose promise can still be settled is not, nor what its frame holds.
        void checkCollected(ScriptInterpreter& interp)
        {
            Script script(interp, "", 2);
            script.call("begin", {number(50)});
            requireNumber(script.pending.alive(), 100, "promises before the collection");
            collected();
            collected();  // what the frames of the calls that are gone held
            // Those of the call 1: the test holds the promise of its parameter
            // and that of its local variable.
            requireNumber(script.pending.alive(), 2, "promises after the collection");
            script.settle(0, 7);
            script.runLoop();
            script.requireLog("getSum", 1 + 10 + 7, "of the call that could go on");
        }

        void checkStatistics(ScriptInterpreter& interp)
        {
            Script script(interp, "", 0);
            script.call("begin", {number(50)});
            // For each call: the call, its promise, the one it waits for, the
            // other one, and two holders.
            const auto count = static_cast<int64_t>(collected());
            require(count >= 50 * 4, "a collection should count the calls, got " + std::to_string(count));
            requireNumber(script.pending.alive(), 0, "promises after the collection");
            requireNumber(static_cast<int64_t>(collected()), 0, "objects left for a second collection");
        }

        // A long chain of calls goes without native recursion: when its first
        // promise goes, and when the collector finds it.
        void checkLongChain(ScriptInterpreter& interp)
        {
            Script script(interp, "", 1);
            script.call("chain", {number(100000)});
            requireNumber(script.pending.alive(), 1, "the promise the chain waits for");
            script.pending.held.clear();
            requireNumber(script.pending.alive(), 0, "the promise nobody holds");
            collected();
        }

        // The second wait of a call takes the same continuation, with a
        // collection between.
        void checkSecondWait(ScriptInterpreter& interp)
        {
            Script script(interp, "", 2);
            script.call("beginTwice");
            for (size_t i = 0; i < 2; ++i)
            {
                collected();
                script.settle(i, static_cast<int64_t>(i) + 1);
                script.runLoop();
            }
            script.requireLog("getSum", 100 + 20 + 3 + 4, "of the call that waited twice");
        }

        // The program starts from the beginning: what waited does not go on.
        void checkSecondExecute(ScriptInterpreter& interp)
        {
            Script script(interp, kWaitingMain, 2);
            script.begin();
            script.begin();
            script.requireLog("getStarted", 2, "after two starts");
            script.settle(0, 1000);
            script.runLoop();
            script.requireLog("getSum", 0, "after the promise of the first start");
            script.settle(1, 1);
            script.runLoop();
            script.requireLog("getSum", 6, "after the promise of the second start");
        }

        // As an exe with an async main and nothing to initialize: no code of
        // the program has run when the host calls it.
        void checkFirstCall(ScriptInterpreter& interp)
        {
            TempProjects projects("first_call");
            interp.loadFromProgram(projects.program(
                "class App {\n  public static int done = 0;\n"
                "  public static function async step(int n): Promise<void> { await delay(1); App::done = App::done + n; }\n"
                "  public static function async main(): Promise<void> {\n"
                "    await App::step(1);\n    await App::step(20);\n  }\n}\n"), false);
            const auto promise = interp.callStaticMethod("App", "main", {});
            require(value::isPromise(promise) && value::asPromise(promise)->isPending(), "the host should get a pending promise");
            runToEnd(*interp.getVM());
            require(value::asPromise(promise)->isFulfilled(), "the call should have ended");
            requireNumber(value::asInt(interp.getStaticField("App", "done")), 21, "the steps that are done");
        }

        const std::string kLibrary =
            "import * from \"primitives/Int.mt\";\nimport * from \"exceptions/Exception.mt\";\n"
            "class Lib {\n  public static int sum = 0;\n  public static string text = \"\";\n"
            "  public static function getText(): string { return Lib::text; }\n"
            "  public static function getSum(): int { return Lib::sum; }\n"
            "  public static function async wait(int n): Promise<Int> {\n"
            "    await __native__myt690_pending();\n    Lib::sum = Lib::sum + n;\n    return new Int(n);\n  }\n"
            "  public static function async follow(Promise<Int> other): Promise<Int> {\n"
            "    try { await other; } catch (Exception e) { Lib::text = e.getMessage(); }\n    return new Int(0);\n  }\n}\n";

        // A library's call waits while the main program is set and replaced.
        // Before there is one only an initializer can make a call.
        void checkLibraryCallStays(ScriptInterpreter& interp)
        {
            Pending pending;
            pending.toHold = 1;
            interp.getEnvironment()->getNativeRegistry()->registerNativeFunction("__native__myt690_pending",
                                                                                 {&pending, givePending});
            TempProjects projects("waiting_library");
            const auto library = projects.library(
                "Lib", kLibrary + "class Early { public static Promise<Int> begun = Lib::wait(5); }\n");
            interp.loadLibraryWithDependencies(library.string());
            interp.runStaticInitializersForLoadedPrograms();
            require(pending.held.size() == 1, "the initializer should have begun a call");
            interp.loadFromProgram(projects.program("class First { }\n"), true);
            interp.loadFromProgram(projects.program("class Second { }\n"), true);
            pending.held[0]->resolve(std::monostate{});
            interp.getVM()->ensureEventLoop()->run();
            requireNumber(value::asInt(interp.callStaticMethod("Lib", "getSum", {})), 5, "the library's sum");
        }

        // A call of the program that is replaced never goes on; the library
        // that awaits it is told.
        void checkReplacedProgram(ScriptInterpreter& interp)
        {
            Script script(interp, "", 1);
            const auto library = script.projects.library("Lib", kLibrary);
            interp.loadLibraryWithDependencies(library.string());
            const auto promise = interp.callStaticMethod("Waits", "direct", {});
            interp.callStaticMethod("Lib", "follow", {promise});
            interp.loadFromProgram(script.projects.program("class Other { }\n"), true);
            script.runLoop();
            const value::Value text = interp.callStaticMethod("Lib", "getText", {});
            const std::string heard(value::isAnyString(text) ? value::asStringView(text) : "no text");
            require(heard.find("was abandoned: its program was replaced") != std::string::npos, "the library heard: " + heard);
        }
    }

    void AwaitTestSuite::setupContinuationTests()
    {
        addOutputVerificationTest("MYT-690 Wait After A Block Has Ended", passPath + "asyncWaitAfterEndedBlock.mt");
        addCallbackTest("MYT-690 A Call Goes On At Another Depth", "", [](ScriptAPI&) { checkAnotherDepth(); });
        const std::vector<std::pair<std::string, void (*)(ScriptInterpreter&)>> checks = {
            {"Only Calls That Can Go On Survive A Collection", checkCollected},
            {"The Collector Counts Calls That Wait", checkStatistics},
            {"A Long Chain Of Waiting Calls Goes", checkLongChain},
            {"A Call Waits Twice", checkSecondWait},
            {"A Second Execute", checkSecondExecute},
            {"An Async Call Is The First Thing A Host Runs", checkFirstCall},
            {"A Library Call Waits While The Program Changes", checkLibraryCallStays},
            {"A Call Of A Replaced Program", checkReplacedProgram},
        };
        for (const auto& [name, check] : checks) addInterpreterCallbackTest("MYT-690 " + name, "", check);
    }
}
