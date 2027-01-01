#include "LibraryTestSuite.hpp"
#include <cstdint>
#include <exception>
#include <functional>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>
#include "../testFramework/TempProjects.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/NativeContext.hpp"
#include "../../environment/registry/NativeRegistry.hpp"
#include "../../runtime/EventLoop.hpp"
#include "../../services/BytecodeExecutor.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/AsyncPromiseValue.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-719: an async call that waits has put its frames aside, and they name
// programs by index, as active frames do. A library can be unloaded meanwhile:
// the frames of its own code would resume in another program, and so would
// those of a library loaded after it, whose index moved.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;
    namespace fs = std::filesystem;

    namespace
    {
        const std::string kNotFinished = "an async call into its code has not finished";

        // What "result" the calls below leave in the class's static field.
        void requireResult(ScriptInterpreter& interp, const std::string& className, int64_t expected,
                           const std::string& when)
        {
            const value::Value result = interp.getStaticField(className, "result");
            const std::string got = value::isInt(result) ? std::to_string(value::asInt(result)) : "no int";
            if (got != std::to_string(expected))
            {
                throw std::runtime_error(className + "::result " + when + ": expected " +
                                         std::to_string(expected) + ", got " + got);
            }
        }

        // The error of unloading the library now; "unloaded" when it is gone.
        std::string tryUnload(ScriptInterpreter& interp, const std::string& library)
        {
            try
            {
                interp.unloadLibrary(library);
            }
            catch (const std::exception& e)
            {
                return e.what();
            }
            return "unloaded";
        }

        void requireOutcome(const std::string& got, const std::string& expected, const std::string& when)
        {
            if (got.find(expected) == std::string::npos)
            {
                throw std::runtime_error("the unload " + when + ": expected '" + expected + "', got '" + got + "'");
            }
        }

        void requireUnload(ScriptInterpreter& interp, const std::string& library, const std::string& expected,
                           const std::string& when)
        {
            requireOutcome(tryUnload(interp, library), expected, when);
        }

        void runLoop(ScriptInterpreter& interp)
        {
            interp.getVM()->ensureEventLoop()->run();
        }

        // Runs the main program on the event loop, as mType runs a script.
        void runMain(ScriptInterpreter& interp)
        {
            BytecodeExecutor().executeProgram(interp.getVM(), *interp.getVM()->getProgram());
        }

        void later(ScriptInterpreter& interp, int milliseconds, std::function<void()> action)
        {
            interp.getVM()->ensureEventLoop()->scheduleDelayedTask([action = std::move(action)]() -> value::Value {
                action();
                return std::monostate{};
            }, milliseconds);
        }

        const std::string kIdleSource = "class Idle { public static function one(int v): int { return v + 1; } }\n";

        // It bundles no stdlib class, so nothing else goes when it is unloaded.
        const std::string kEarlySource = "class Early { public static function one(int v): int { return v + 1; } }\n";

        // Two awaits, in a helper of the class too, with locals on both sides.
        std::string workerSource(const std::string& className)
        {
            return "import * from \"primitives/Int.mt\";\n"
                   "class " + className + " {\n"
                   "  public static int result = 0;\n"
                   "  public static function twice(int v): int { return v * 2; }\n"
                   "  public static function async work(int n): Promise<Int> {\n"
                   "    int a = n * 10;\n    await delay(30);\n    int b = " + className + "::twice(a);\n"
                   "    await delay(30);\n    " + className + "::result = " + className + "::result + a + b;\n"
                   "    return new Int(a + b);\n  }\n}\n";
        }

        const value::Value kThree(int64_t{3});

        // Runs an async static method up to its first pending await.
        // (ScriptInterpreter::callStaticMethod only queues it on the loop.)
        std::shared_ptr<value::PromiseValue> startCall(ScriptInterpreter& interp, const std::string& className,
                                                       const std::string& method)
        {
            return value::asPromise(
                interp.getVM()->invokeStaticMethod(className, method, std::span<const value::Value>(&kThree, 1)));
        }

        // The library's own body waits, started by a call from native code.
        void checkOwnBody(ScriptInterpreter& interp)
        {
            TempProjects projects("async_own");
            const fs::path library = projects.library("WorkLib", workerSource("Worker"));
            loadWithLibraries(interp, projects.program(kIdleSource), {library});
            // Set before the call, so that it runs between the call's two
            // timers, however long the unload below takes.
            std::string atSecond;
            later(interp, 45, [&]() { atSecond = tryUnload(interp, "WorkLib"); });
            startCall(interp, "Worker", "work");
            requireUnload(interp, "WorkLib", kNotFinished, "at the first await");
            runLoop(interp);
            requireOutcome(atSecond, kNotFinished, "at the second await");
            requireResult(interp, "Worker", 90, "after the refused unloads");
            requireUnload(interp, "WorkLib", "unloaded", "when the call has finished");

            interp.loadLibraryWithDependencies(library.string());
            interp.runStaticInitializersForLoadedPrograms();
            startCall(interp, "Worker", "work");
            runLoop(interp);
            requireResult(interp, "Worker", 90, "in the library loaded again");
        }

        // A call the host queued has not begun: it names the class, and finds
        // it gone.
        void checkQueuedCall(ScriptInterpreter& interp)
        {
            TempProjects projects("async_queued");
            const fs::path library = projects.library("WorkLib", workerSource("Worker"));
            loadWithLibraries(interp, projects.program(kIdleSource), {library});
            const value::Value queued = interp.callStaticMethod("Worker", "work", {kThree});
            requireUnload(interp, "WorkLib", "unloaded", "before the queued call begins");
            runLoop(interp);
            const auto promise = value::asPromise(queued);
            requireOutcome(promise->isRejected() ? promise->getError() : "not rejected", "Worker",
                           "rejects the queued call with the class's name");
        }

        std::string awaitingMain(const std::string& library, const std::string& className)
        {
            return "import lib \"" + library + "\";\nimport * from \"primitives/Int.mt\";\n"
                   "class App { public static int result = 0; }\n"
                   "function async main(): Promise<void> {\n"
                   "  int before = 1000;\n  Int got = await " + className + "::work(3);\n"
                   "  App::result = before + got.getValue();\n}\n"
                   "await main();\n";
        }

        // The same, awaited by the running main program.
        void checkAwaitedByMain(ScriptInterpreter& interp)
        {
            TempProjects projects("async_main");
            const fs::path library = projects.library("WorkLib", workerSource("Worker"));
            loadWithLibraries(interp, projects.program(awaitingMain("WorkLib", "Worker"), "WorkLib"), {library});
            std::string during;
            later(interp, 10, [&]() { during = tryUnload(interp, "WorkLib"); });
            runMain(interp);
            requireOutcome(during, kNotFinished, "while the program waits in the library");
            requireResult(interp, "App", 1090, "after the refused unload");
            requireUnload(interp, "WorkLib", "unloaded", "when the program has ended");
        }

        // An earlier library goes: the waiting one's index moves, and the one
        // it had is the last library's, whose code has the same shape.
        void checkMovedBody(ScriptInterpreter& interp)
        {
            TempProjects projects("async_moved");
            const fs::path early = projects.library("EarlyLib", kEarlySource);
            const fs::path late = projects.library("WorkLib", workerSource("Worker"));
            const fs::path last = projects.library("LastLib", workerSource("Last"));
            loadWithLibraries(interp, projects.program(kIdleSource), {early, late, last});
            startCall(interp, "Worker", "work");
            requireUnload(interp, "EarlyLib", "unloaded", "of a library nothing runs in");
            runLoop(interp);
            requireResult(interp, "Worker", 90, "after the earlier library went");
            requireResult(interp, "Last", 0, "which nothing called");
        }

        void checkMovedMain(ScriptInterpreter& interp)
        {
            TempProjects projects("async_moved_main");
            const fs::path early = projects.library("EarlyLib", kEarlySource);
            const fs::path late = projects.library("WorkLib", workerSource("Worker"));
            const fs::path last = projects.library("LastLib", workerSource("Last"));
            loadWithLibraries(interp, projects.program(awaitingMain("WorkLib", "Worker"), "WorkLib"),
                              {early, late, last});
            std::string during;
            later(interp, 10, [&]() { during = tryUnload(interp, "EarlyLib"); });
            runMain(interp);
            requireOutcome(during, "unloaded", "of a library nothing runs in");
            requireResult(interp, "App", 1090, "after the earlier library went");
        }

        // The program's lambda waits, called by a library's async function:
        // the frames of both programs are put aside.
        void checkCalledBack(ScriptInterpreter& interp)
        {
            TempProjects projects("async_back");
            const fs::path early = projects.library("EarlyLib", kEarlySource);
            const fs::path back = projects.library("BackLib",
                "import * from \"primitives/Int.mt\";\n"
                "interface BackFn {\n  function async apply(int v): Promise<Int>;\n}\n"
                "class BackRunner {\n  public static int result = 0;\n"
                "  public static function async run(BackFn f): Promise<Int> {\n"
                "    int kept = 7;\n    Int got = await f.apply(5);\n    BackRunner::result = kept + got.getValue();\n"
                "    return got;\n  }\n}\n");
            loadWithLibraries(interp, projects.program(
                "import lib \"BackLib\";\nimport * from \"primitives/Int.mt\";\n"
                "class App {\n  public static function async start(int n): Promise<Int> {\n"
                "    Int r = await BackRunner::run(async v -> { int w = v * 100; await delay(20); return new Int(w + n); });\n"
                "    return r;\n  }\n}\n", "BackLib"), {early, back});
            const auto call = startCall(interp, "App", "start");
            requireUnload(interp, "BackLib", kNotFinished, "while its caller's lambda waits");
            requireUnload(interp, "EarlyLib", "unloaded", "of a library nothing runs in");
            runLoop(interp);
            if (call->isRejected()) throw std::runtime_error("the call failed: " + call->getError());
            requireResult(interp, "BackRunner", 510, "after the unloads");
            requireUnload(interp, "BackLib", "unloaded", "when the call has finished");
        }

        std::string makerSource(const std::string& literal)
        {
            return "import * from \"primitives/Int.mt\";\n"
                   "interface MadeFn {\n  function apply(int v): int;\n}\n"
                   "interface MadeAsync {\n  function async apply(int v): Promise<Int>;\n}\n"
                   "class Maker {\n  public static int result = 0;\n"
                   "  public static function step(int v): int { return v + " + literal + "; }\n"
                   "  public static function plain(int n): MadeFn { return v -> Maker::step(v); }\n"
                   "  public static function waiting(int n): MadeAsync {\n"
                   "    return async v -> { int w = v + n; await delay(20); Maker::result = Maker::step(w); return new Int(w); };\n"
                   "  }\n}\n";
        }

        std::string callError(ScriptInterpreter& interp, const value::Value& lambda)
        {
            try
            {
                const value::Value result = interp.callLambda(lambda, {kThree});
                return "returned " + (value::isInt(result) ? std::to_string(value::asInt(result)) : "something");
            }
            catch (const std::exception& e)
            {
                return e.what();
            }
        }

        // A lambda the program kept has no code once its library is gone: not
        // its caller's, and not that of the library loaded in its place.
        void checkKeptLambda(ScriptInterpreter& interp)
        {
            TempProjects projects("async_lambda");
            const fs::path first = projects.library("MakeLib", makerSource("100"));
            const fs::path second = projects.library("MakeLib", makerSource("5000"), "v2");
            loadWithLibraries(interp, projects.program(kIdleSource), {first});
            const value::Value lambda = interp.callStaticMethod("Maker", "plain", {kThree});
            requireOutcome(callError(interp, lambda), "returned 103", "has not happened, the lambda runs");
            requireUnload(interp, "MakeLib", "unloaded", "with a lambda kept");
            const std::string gone = "the program or library that created it is no longer loaded";
            requireOutcome(callError(interp, lambda), gone, "leaves the lambda without code");
            for (int i = 0; i < 4; ++i)
            {
                interp.loadLibraryWithDependencies(second.string());
                requireOutcome(callError(interp, lambda), gone, "is not undone by another version");
                requireUnload(interp, "MakeLib", "unloaded", "of the other version");
            }
        }

        void checkWaitingLambda(ScriptInterpreter& interp)
        {
            TempProjects projects("async_lambda_waits");
            const fs::path library = projects.library("MakeLib", makerSource("100"));
            loadWithLibraries(interp, projects.program(kIdleSource), {library});
            interp.callLambda(interp.callStaticMethod("Maker", "waiting", {kThree}), {kThree});
            requireUnload(interp, "MakeLib", kNotFinished, "while its lambda waits");
            runLoop(interp);
            requireResult(interp, "Maker", 106, "after the refused unload");
            requireUnload(interp, "MakeLib", "unloaded", "when the lambda has finished");
        }

        // A promise only the test owns: the script awaits it.
        value::Value sharedPromise(void* userData, environment::NativeContext&, std::span<const value::Value>)
        {
            const auto& promise = *static_cast<std::shared_ptr<value::AsyncPromiseValue>*>(userData);
            return value::Value(std::static_pointer_cast<value::PromiseValue>(promise));
        }

        const std::string kGivenSource =
            "import * from \"primitives/Int.mt\";\nimport * from \"exceptions/Exception.mt\";\n"
            "class Given {\n  public static int result = 0;\n"
            "  public static function async take(int n): Promise<Int> {\n"
            "    try { await __native__myt719_promise(); Given::result = n; }\n"
            "    catch (Exception e) { Given::result = 0 - n; }\n"
            "    return new Int(n);\n  }\n}\n";

        // The library is free again however its call ends: the promise
        // resolves, is rejected, or is dropped and can never settle.
        void checkNothingKeepsLibrary(ScriptInterpreter& interp)
        {
            auto promise = std::make_shared<value::AsyncPromiseValue>();
            interp.getEnvironment()->getNativeRegistry()->registerNativeFunction(
                "__native__myt719_promise", {&promise, sharedPromise});
            TempProjects projects("async_free");
            const fs::path library = projects.library("GivenLib", kGivenSource);
            loadWithLibraries(interp, projects.program(kIdleSource), {library});
            const std::vector<std::pair<std::string, std::function<void()>>> endings = {
                {"resolved", [&]() { promise->resolve(std::monostate{}); requireResult(interp, "Given", 3, "resolved"); }},
                {"rejected", [&]() { promise->reject("no"); requireResult(interp, "Given", -3, "rejected"); }},
                {"dropped", []() {}},
            };
            for (const auto& [ending, settle] : endings)
            {
                promise = std::make_shared<value::AsyncPromiseValue>();
                startCall(interp, "Given", "take");
                requireUnload(interp, "GivenLib", kNotFinished, "before the promise is " + ending);
                settle();
                std::weak_ptr<value::AsyncPromiseValue> dropped = promise;
                if (ending == "dropped") promise.reset();
                if (ending == "dropped" && !dropped.expired())
                    throw std::runtime_error("a promise nobody can settle should be freed with its waiting call");
                requireUnload(interp, "GivenLib", "unloaded", "after the promise is " + ending);
                interp.loadLibraryWithDependencies(library.string());
                interp.runStaticInitializersForLoadedPrograms();
            }
        }

        // A native keeps the callback until the server stops.
        void checkServerCallback(ScriptInterpreter& interp)
        {
            TempProjects projects("async_server");
            const fs::path library = projects.library("ServeLib",
                "import * from \"net/TcpServer.mt\";\n"
                "class Serve {\n  private static TcpServer? server = null;\n"
                "  public static function open(int n): int {\n    TcpServer s = new TcpServer();\n"
                "    s.onConnection(async c -> { c.close(); });\n    Serve::server = s;\n    return n;\n  }\n"
                "  public static function close(int n): int { Serve::server?.stop(); return n; }\n}\n");
            loadWithLibraries(interp, projects.program(kIdleSource), {library});
            interp.callStaticMethod("Serve", "open", {kThree});
            requireUnload(interp, "ServeLib", "a server still has a callback of it", "while the server has its lambda");
            interp.callStaticMethod("Serve", "close", {kThree});
            requireUnload(interp, "ServeLib", "unloaded", "when the server has stopped");
        }

        // The program is replaced while a call waits: the call is over.
        void checkRebuildWhileWaiting(ScriptInterpreter& interp)
        {
            TempProjects projects("async_rebuild");
            loadWithLibraries(interp, projects.program(workerSource("Worker")), {});
            startCall(interp, "Worker", "work");
            interp.resetForRebuild();
            loadWithLibraries(interp, projects.program(workerSource("Other")), {});
            runLoop(interp);
            requireResult(interp, "Other", 0, "of the new program");
            startCall(interp, "Other", "work");
            runLoop(interp);
            requireResult(interp, "Other", 90, "of the new program's own call");
        }
    }

    void LibraryTestSuite::setupAsyncUnloadTests()
    {
        const std::vector<std::pair<std::string, void (*)(ScriptInterpreter&)>> checks = {
            {"Its async function waits", checkOwnBody},
            {"A call of it is queued", checkQueuedCall},
            {"The program awaits its async function", checkAwaitedByMain},
            {"A later library's async function waits", checkMovedBody},
            {"The program awaits a later library", checkMovedMain},
            {"Its caller's async lambda waits", checkCalledBack},
            {"A lambda of it is kept", checkKeptLambda},
            {"An async lambda of it waits", checkWaitingLambda},
            {"Nothing keeps it when the call is over", checkNothingKeepsLibrary},
            {"A server has its callback", checkServerCallback},
            {"Rebuild while a call waits", checkRebuildWhileWaiting},
        };
        for (const auto& [name, check] : checks)
            addInterpreterCallbackTest("MYT-719 Unload of a library: " + name, "", check);
    }
}
