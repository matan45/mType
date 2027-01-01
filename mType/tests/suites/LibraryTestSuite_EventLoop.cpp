#include "LibraryTestSuite.hpp"
#include <chrono>
#include <functional>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>
#include "../../errors/ScriptException.hpp"
#include "../../runtime/EventLoop.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/PromiseValue.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-681: the event loop and the promises on their own, without a script.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;

    namespace
    {
        using ::runtime::EventLoop;
        using ::runtime::LoopStatus;
        using std::chrono::milliseconds;
        using Clock = std::chrono::steady_clock;

        void require(bool condition, const std::string& message)
        {
            if (!condition) throw std::runtime_error(message);
        }

        void requireOrder(const std::string& got, const std::string& expected)
        {
            require(got == expected, "expected the order '" + expected + "', got '" + got + "'");
        }

        long long millisecondsOf(const std::function<void()>& action)
        {
            const auto start = Clock::now();
            action();
            return std::chrono::duration_cast<milliseconds>(Clock::now() - start).count();
        }

        class NoteReaction final : public value::PromiseReaction
        {
        public:
            NoteReaction(EventLoop& loop, std::string& order, std::string name)
                : loop(loop), order(order), name(std::move(name)) {}
            void onSettled(const value::PromiseOutcome& outcome) override
            {
                loop.enqueueJob([&order = order, text = name + (outcome.isRejected() ? "!" : "")] { order += text; });
            }

        private:
            EventLoop& loop;
            std::string& order;
            std::string name;
        };

        void checkSettlingRunsNothing()
        {
            EventLoop loop;
            std::string order;
            value::PromiseValue first;
            value::PromiseValue second;
            first.addReaction(std::make_shared<NoteReaction>(loop, order, "a"));
            second.addReaction(std::make_shared<NoteReaction>(loop, order, "c"));
            first.addReaction(std::make_shared<NoteReaction>(loop, order, "b"));
            first.resolve(value::Value(int64_t{1}));
            second.reject("no");
            requireOrder(order, "");
            first.addReaction(std::make_shared<NoteReaction>(loop, order, "d"));  // settled already
            requireOrder(order, "");
            require(loop.run() == LoopStatus::Drained, "the loop should be drained");
            requireOrder(order, "abc!d");
        }

        // Every job, those a job adds too, runs before the next timer or
        // callback of the inbox.
        void checkJobsRunFirst()
        {
            EventLoop loop;
            std::string order;
            const auto job = [&](const std::string& name) { return [&order, name] { order += name; }; };
            loop.addTimer(milliseconds(0), [&] { order += "T"; loop.enqueueJob(job("t")); });
            loop.addTimer(milliseconds(0), job("U"));
            loop.post([&] { order += "P"; loop.enqueueJob([&] { order += "p"; loop.enqueueJob(job("q")); }); });
            loop.post(job("Q"));
            loop.enqueueJob([&] { order += "1"; loop.enqueueJob(job("3")); });
            loop.enqueueJob(job("2"));
            std::this_thread::sleep_for(milliseconds(2));
            require(!loop.tick(), "one tick should do all of it");
            requireOrder(order, "123PpqQTtU");
        }

        void checkTimerOrder()
        {
            EventLoop loop;
            std::string order;
            const auto note = [&](const std::string& name) { return [&order, name] { order += name; }; };
            loop.addTimer(milliseconds(6), note("c"));
            loop.addTimer(milliseconds(2), note("a"));
            loop.addTimer(milliseconds(4), note("b"));
            loop.addTimer(milliseconds(-5), note("0"));
            std::this_thread::sleep_for(milliseconds(10));  // all of them are due
            loop.run();
            requireOrder(order, "0abc");
            bool ran = false;
            loop.addTimer(milliseconds(int64_t{1} << 62), [&] { ran = true; });
            require(!loop.tick() && !ran && loop.hasWork(), "a timer far away should wait");
        }

        void checkBudgets()
        {
            EventLoop loop;
            int ran = 0;
            std::function<void()> again = [&] { ++ran; loop.enqueueJob(again); };
            loop.enqueueJob(again);
            require(loop.run({.callbacks = 100}) == LoopStatus::BudgetExceeded && ran == 100,
                    "100 callbacks were allowed, ran " + std::to_string(ran));
            require(loop.run({.time = milliseconds(20)}) == LoopStatus::BudgetExceeded && ran > 100,
                    "jobs that add jobs should end with the time");
            EventLoop waiting;
            const auto signal = waiting.expectCompletion([] {});
            const auto took = millisecondsOf([&] {
                require(waiting.run({.time = milliseconds(30)}) == LoopStatus::BudgetExceeded, "nothing completed");
            });
            require(took >= 29 && took < 2000, "the budget was 30 ms, took " + std::to_string(took));
            signal();
            require(waiting.run() == LoopStatus::Drained, "the completion was signalled");
        }

        // An idle loop sleeps until something is handed over, however far away
        // the next timer is; stop() wakes it too.
        void checkIdleLoopWakesUp()
        {
            EventLoop loop;
            bool ran = false;
            const auto signal = loop.expectCompletion([&] { ran = true; });
            std::thread worker([&] { std::this_thread::sleep_for(milliseconds(20)); signal(); });
            const auto took = millisecondsOf([&] { loop.run(); });
            worker.join();
            require(ran && took < 5000, "the signal should wake the loop");

            loop.addTimer(std::chrono::hours(1), [] {});
            std::thread stopper([&] { std::this_thread::sleep_for(milliseconds(20)); loop.stop(); });
            require(loop.run() == LoopStatus::Stopped, "stop() should wake the loop");
            stopper.join();
            require(loop.run({.time = milliseconds(1)}) == LoopStatus::BudgetExceeded, "a stop ends one run only");
        }

        void checkReferences()
        {
            EventLoop loop;
            auto server = loop.keepAlive();
            require(loop.hasWork() && !loop.tick(), "a reference is work, but nothing to run now");
            loop.addTimer(milliseconds(10), [&] { server.reset(); });
            require(loop.run() == LoopStatus::Drained && !loop.hasWork(), "the loop should end with the reference");
            auto left = std::make_unique<EventLoop>();
            server = left->keepAlive();
            left.reset();
            server.reset();  // the loop is gone
        }

        void checkRunInsideOfACallback()
        {
            EventLoop loop;
            std::string order;
            bool settled = false;
            loop.enqueueJob([&] {
                order += "(";
                loop.addTimer(milliseconds(5), [&] { settled = true; loop.enqueueJob([&] { order += "after"; }); });
                loop.runUntil([&] { return settled; });
                order += ")";
            });
            loop.enqueueJob([&] { order += "b"; });
            require(loop.run() == LoopStatus::Drained, "the loop should be drained");
            requireOrder(order, "(b)after");

            bool stoppedInside = false;
            loop.enqueueJob([&] {
                loop.addTimer(milliseconds(1), [&] { loop.stop(); });
                stoppedInside = loop.runUntil([] { return false; }) == LoopStatus::Stopped;
            });
            require(loop.run() == LoopStatus::Stopped && stoppedInside, "a stop ends the outer run too");
        }

        void checkThrowingJob()
        {
            EventLoop loop;
            std::string order;
            loop.enqueueJob([] { throw std::runtime_error("job failed"); });
            loop.enqueueJob([&] { order += "b"; });
            std::string error;
            try { loop.run(); }
            catch (const std::runtime_error& e) { error = e.what(); }
            require(error == "job failed" && order.empty(), "the exception should end run()");
            loop.run();
            requireOrder(order, "b");
        }

        void checkUnhandledRejections()
        {
            EventLoop loop;
            std::string told;
            loop.setRejectionHandler([&](const value::PromiseRejection& rejection) { told += rejection.message + ";"; });
            const auto rejected = [&](const std::string& why) {
                auto promise = std::make_shared<value::PromiseValue>();
                promise->setRejectionObserver(loop.rejectionObserver());
                promise->reject(why);
                return promise;
            };
            rejected("dropped");                    // the promise is gone already
            const auto late = rejected("handled in time");
            loop.enqueueJob([&] { late->markHandled(); });
            const auto kept = rejected("kept");
            auto before = std::make_shared<value::PromiseValue>();
            before->reject("before it was watched");
            before->setRejectionObserver(loop.rejectionObserver());
            requireOrder(told, "");
            loop.runUntil([&] { return !loop.hasWork(); });
            requireOrder(told, "");
            loop.tick();
            requireOrder(told, "dropped;kept;before it was watched;");
            kept->markHandled();
            loop.tick();
            requireOrder(told, "dropped;kept;before it was watched;");
        }

        // === A host with a frame loop ===

        const std::string HOST_FRAMES = "mType/tests/testFiles/await/embed/hostFrames.mt";
        using Waits = std::vector<std::shared_ptr<value::PromiseValue>>;

        // Knows neither the VM nor its loop, and does not mind.
        value::Value nextFrame(void* userData, environment::NativeContext&, std::span<const value::Value>)
        {
            auto promise = std::make_shared<value::PromiseValue>();
            static_cast<Waits*>(userData)->push_back(promise);
            return value::Value(promise);
        }

        // Settles while it iterates over the waits: what goes on may add one,
        // but not before the loop runs.
        void runFrame(ScriptInterpreter& interp, Waits& waits)
        {
            for (auto it = waits.begin(); it != waits.end();)
            {
                (*it)->resolve(std::monostate{});
                it = waits.erase(it);
            }
            auto* loop = interp.getVM()->getEventLoop();
            int budget = 64;
            while (budget-- > 0 && loop->tick()) {}
        }

        std::string logOf(ScriptInterpreter& interp)
        {
            const auto text = interp.callStaticMethod("Script", "text", {});
            return std::string(value::asStringView(text));
        }

        void checkHostFrames(ScriptInterpreter& interp)
        {
            Waits waits;
            interp.getEnvironment()->getNativeRegistry()->registerNativeFunction(
                "__native__myt681_nextFrame", {&waits, nextFrame});
            interp.runScript(HOST_FRAMES);
            interp.callStaticMethod("Script", "walk", {value::Value(std::string("a"))});
            interp.callStaticMethod("Script", "walk", {value::Value(std::string("b"))});
            requireOrder(logOf(interp), "");
            runFrame(interp, waits);
            requireOrder(logOf(interp), "a1 b1 ");
            runFrame(interp, waits);
            requireOrder(logOf(interp), "a1 b1 a2 b2 ");
            const auto took = millisecondsOf([&] {
                for (int frame = 0; frame < 1000; ++frame)
                    for (int budget = 64; budget > 0 && interp.getVM()->getEventLoop()->tick(); --budget) {}
            });
            require(took < 200, "1000 frames with nothing to do took " + std::to_string(took) + " ms");
            waits.clear();  // the host gives up; the calls go with their promises
            require(interp.getVM()->getEventLoop()->run() == LoopStatus::Drained, "nothing waits any more");
        }

        void checkHostHearsOfRejections(ScriptInterpreter& interp)
        {
            Waits waits;
            std::string told;
            interp.getEnvironment()->getNativeRegistry()->registerNativeFunction(
                "__native__myt681_nextFrame", {&waits, nextFrame});
            interp.getVM()->setRejectionHandler([&](const value::PromiseRejection& rejection) {
                told += rejection.exceptionTypeName + "|" + rejection.message + "|" +
                        (rejection.thrownAt ? std::to_string(rejection.thrownAt->getLine()) : "?") + ";";
            });
            interp.runScript(HOST_FRAMES);
            interp.callStaticMethod("Script", "fails", {});
            runFrame(interp, waits);
            requireOrder(told, "Exception|lost in a frame|14;");

            // One the host rejects itself, after the script dropped it.
            told.clear();
            interp.callFunction("__native__myt681_nextFrame", {});
            waits.front()->reject("the host gave up");
            interp.getVM()->getEventLoop()->tick();
            requireOrder(told, "|the host gave up|?;");
        }

        // === The end of a program ===

        const std::string EMBED = "mType/tests/testFiles/await/embed/";

        // The message of the error that ends the script, its line and the calls.
        std::string endOf(ScriptInterpreter& interp, const std::string& script)
        {
            try
            {
                interp.runScript(script);
            }
            catch (const errors::ScriptException& error)
            {
                std::string text = error.getMessage() + "|" + std::to_string(error.getLocation().getLine());
                for (const auto& line : error.getStackTrace())
                {
                    text += "|" + line.substr(0, line.find(" at ")) + line.substr(line.rfind('/'));
                }
                return text;
            }
            return "no error";
        }

        // Its promises are nobody's: what waits for one waits for ever.
        value::Value lostPromise(void*, environment::NativeContext&, std::span<const value::Value>)
        {
            return value::Value(std::make_shared<value::PromiseValue>());
        }

        void checkLostPromise(ScriptInterpreter& interp)
        {
            interp.getEnvironment()->getNativeRegistry()->registerNativeFunction("__native__myt681_nextFrame",
                                                                                 {nullptr, lostPromise});
            requireOrder(endOf(interp, EMBED + "waitsForTheHost.mt"),
                         "Runtime error: await would never end: nothing is left to run that could settle the "
                         "promise|6|  load/int waits/waitsForTheHost.mt:6:5|  the script waits/waitsForTheHost.mt:10:17");
        }

        // A call the host made waits when another program takes the place of
        // its own: it is not that program's, and never goes on.
        void checkOthersWait(ScriptInterpreter& interp)
        {
            Waits waits;
            interp.getEnvironment()->getNativeRegistry()->registerNativeFunction(
                "__native__myt681_nextFrame", {&waits, nextFrame});
            interp.runScript(HOST_FRAMES);
            interp.callStaticMethod("Script", "walk", {value::Value(std::string("a"))});
            requireOrder(endOf(interp, EMBED + "second.mt"), "no error");
            runFrame(interp, waits);
            require(interp.getVM()->getEventLoop()->run() == LoopStatus::Drained && waits.empty(),
                    "the call should not have gone on");
        }

        void checkProgramBudget(ScriptInterpreter& interp)
        {
            ::runtime::LoopBudget budget;
            budget.time = milliseconds(60);
            interp.getVM()->setProgramBudget(budget);
            std::string end;
            const auto took = millisecondsOf([&] { end = endOf(interp, EMBED + "endless.mt"); });
            requireOrder(end, "Runtime error: The program was still running at the end of its budget|4|"
                              "  poll waits/endless.mt:4:9|  the script waits/endless.mt:8:1");
            require(took < 2000, "it took " + std::to_string(took) + " ms");
        }

        // It goes on until its budget is spent, and ends once the server stops.
        void checkServerIsWork(ScriptInterpreter& interp)
        {
            ::runtime::LoopBudget budget;
            budget.time = milliseconds(100);
            interp.getVM()->setProgramBudget(budget);
            requireOrder(endOf(interp, EMBED + "listens.mt"),
                         "Runtime error: The program was still running at the end of its budget|1");
            auto* loop = interp.getVM()->getEventLoop();
            require(loop->hasWork(), "a server that listens should be work");
            interp.callStaticMethod("Listener", "close", {});
            const auto took = millisecondsOf([&] {
                require(loop->run() == LoopStatus::Drained, "nothing should be left when it has stopped");
            });
            require(took < 1000, "the end took " + std::to_string(took) + " ms");
        }
    }

    void LibraryTestSuite::setupEventLoopTests()
    {
        const std::vector<std::pair<std::string, void (*)()>> checks = {
            {"settling a promise runs nothing", checkSettlingRunsNothing},
            {"jobs run before anything else", checkJobsRunFirst},
            {"timers run in the order of their time", checkTimerOrder},
            {"a budget ends the run", checkBudgets},
            {"an idle loop wakes up", checkIdleLoopWakesUp},
            {"a reference keeps it running", checkReferences},
            {"it runs inside of a callback", checkRunInsideOfACallback},
            {"a job that throws loses nothing behind it", checkThrowingJob},
            {"unhandled rejections", checkUnhandledRejections},
        };
        for (const auto& [name, check] : checks)
            addCallbackTest("MYT-681 Event loop: " + name, "", [check = check](ScriptAPI&) { check(); });
        addInterpreterCallbackTest("MYT-681 Event loop: a host that settles promises once a frame", "", checkHostFrames);
        addInterpreterCallbackTest("MYT-681 Event loop: a host hears of unhandled rejections", "",
                                   checkHostHearsOfRejections);
        addInterpreterCallbackTest("MYT-696 End of a program: the promise it waits for is gone", "", checkLostPromise);
        addInterpreterCallbackTest("MYT-696 End of a program: a call of the host waits", "", checkOthersWait);
        addInterpreterCallbackTest("MYT-696 End of a program: its budget", "", checkProgramBudget);
        addInterpreterCallbackTest("MYT-696 End of a program: a server listens", "", checkServerIsWork);
    }
}
