#include "LibraryTestSuite.hpp"
#include <atomic>
#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
#include "../../net/AsyncHelper.hpp"
#include "../../runtime/EventLoop.hpp"
#include "../../services/ScriptAPI.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/PromiseValue.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-640: only the VM thread touches VM state. The network natives run
// their blocking work on worker threads; a worker hands plain data back and
// the event loop, on the VM thread, turns it into script values and settles
// the promise. The HTTP response used to be built on the worker (instance
// pool, class registry), and EventLoop::post pushed onto an unlocked queue.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;

    namespace
    {
        void require(bool condition, const std::string& message)
        {
            if (!condition) throw std::runtime_error(message);
        }

        // Ticks `loop` until `done()`; false when it did not happen in time.
        bool tickUntil(::runtime::EventLoop& loop, const std::function<bool()>& done)
        {
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
            while (!done())
            {
                if (std::chrono::steady_clock::now() > deadline)
                {
                    return false;
                }
                loop.tick();
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            return true;
        }

        // Which thread ran what. Shared with the worker, which may outlive
        // a failing test.
        struct Ran
        {
            std::atomic<bool> workOnLoopThread{false};
            std::atomic<bool> convertOnLoopThread{false};
            std::atomic<int> conversions{0};
        };

        void checkResultIsConvertedOnTheLoopThread()
        {
            ::runtime::EventLoop loop;
            const std::thread::id loopThread = std::this_thread::get_id();
            auto ran = std::make_shared<Ran>();
            auto promise = net::runAsync<int>(
                loop,
                [ran, loopThread]() {
                    ran->workOnLoopThread = std::this_thread::get_id() == loopThread;
                    return 41;
                },
                [ran, loopThread](int answer) -> value::Value {
                    ran->convertOnLoopThread = std::this_thread::get_id() == loopThread;
                    ++ran->conversions;
                    return static_cast<int64_t>(answer + 1);
                });
            require(tickUntil(loop, [&]() { return !promise->isPending(); }),
                    "the promise was never settled");
            require(promise->isFulfilled(), "the promise should be fulfilled");
            require(value::isInt(promise->getValue()) && value::asInt(promise->getValue()) == 42,
                    "the promise should hold the converted result");
            require(!ran->workOnLoopThread, "the work should run on a worker thread");
            require(ran->conversions == 1, "the result should be converted once");
            require(ran->convertOnLoopThread,
                    "MYT-640: the worker's result must be converted on the event loop's thread");
        }

        void checkFailuresRejectOnTheLoopThread()
        {
            ::runtime::EventLoop loop;
            auto failedWork = net::runAsync<int>(
                loop,
                []() -> int { throw std::runtime_error("connection:refused"); },
                [](int) -> value::Value { return static_cast<int64_t>(0); });
            // A conversion that fails (the HTTP one does when HttpResponse is
            // not imported) rejects the promise as failed work does.
            auto failedConvert = net::runAsync<int>(
                loop,
                []() { return 1; },
                [](int) -> value::Value { throw std::runtime_error("HttpResponse class not loaded"); });
            // Until the loop runs, nothing settles a promise.
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            require(failedWork->isPending() && failedConvert->isPending(),
                    "MYT-640: a promise was settled before the event loop ran");
            require(tickUntil(loop, [&]() { return !failedWork->isPending() && !failedConvert->isPending(); }),
                    "the promises were never settled");
            require(failedWork->isRejected() && failedWork->getError() == "connection:refused",
                    "failed work should reject with its message, got: '" + failedWork->getError() + "'");
            require(failedConvert->isRejected() && failedConvert->getError() == "HttpResponse class not loaded",
                    "a failed conversion should reject with its message, got: '" +
                    failedConvert->getError() + "'");
        }

        // Background threads post while the loop's thread drains: every
        // callback runs once. The queue had no lock.
        void checkPostFromManyThreadsLosesNothing()
        {
            constexpr int kThreads = 8;
            constexpr int kPostsPerThread = 5000;
            ::runtime::EventLoop loop;
            int ranCallbacks = 0;  // loop thread only
            std::atomic<int> finishedThreads{0};
            std::vector<std::thread> posters;
            for (int t = 0; t < kThreads; ++t)
            {
                posters.emplace_back([&loop, &ranCallbacks, &finishedThreads]() {
                    for (int i = 0; i < kPostsPerThread; ++i)
                    {
                        loop.post([&ranCallbacks]() { ++ranCallbacks; });
                    }
                    ++finishedThreads;
                });
            }
            while (finishedThreads < kThreads)
            {
                loop.tick();
            }
            for (auto& poster : posters)
            {
                poster.join();
            }
            loop.tick();
            require(ranCallbacks == kThreads * kPostsPerThread,
                    "MYT-640: " + std::to_string(kThreads * kPostsPerThread) + " callbacks were posted, " +
                    std::to_string(ranCallbacks) + " ran");
        }

        // Records the thread it is destroyed on.
        struct DestructionProbe
        {
            std::shared_ptr<std::atomic<int>> destroyedOnLoopThread;  // -1 not yet, 0 no, 1 yes
            std::thread::id loopThread;
            ~DestructionProbe()
            {
                *destroyedOnLoopThread = std::this_thread::get_id() == loopThread ? 1 : 0;
            }
        };

        // An interpreter can go away while a request is in flight. What the
        // completion owns (the promise, script values) dies with the loop, on
        // its thread; the worker's late signal reaches neither.
        void checkWorkerThatOutlivesItsLoopTouchesNothing()
        {
            auto destroyed = std::make_shared<std::atomic<int>>(-1);
            auto ran = std::make_shared<std::atomic<bool>>(false);
            auto loop = std::make_unique<::runtime::EventLoop>();
            std::shared_ptr<DestructionProbe> probe(new DestructionProbe{destroyed, std::this_thread::get_id()});
            std::function<void()> signalDone = loop->expectCompletion([probe, ran]() { *ran = true; });
            probe.reset();  // the loop's completion is the only owner now
            require(*destroyed == -1, "the completion should keep what it owns while the loop lives");

            loop.reset();
            require(*destroyed == 1,
                    "MYT-640: what a completion owns must be destroyed with its loop, on the loop's thread");

            std::thread lateWorker([signalDone]() { signalDone(); });
            lateWorker.join();
            require(!*ran, "MYT-640: a completion signalled after its loop is gone must not run");
        }

        // A body that awaits a network promise from a native callback is not
        // a suspended task. The loop must still report work until the
        // operation completes, or `while (loop.tick())` (a host's pump, and
        // run()) stops before the promise is settled.
        void checkLoopHasWorkWhileACompletionIsPending()
        {
            ::runtime::EventLoop loop;
            bool ran = false;
            const std::function<void()> signalDone = loop.expectCompletion([&ran]() { ran = true; });
            require(loop.hasWork(), "MYT-640: the loop should have work while a completion is pending");
            require(!loop.tick(), "nothing can run before the signal, and tick() does not wait for it");
            require(!ran, "the completion must not run before it is signalled");
            signalDone();
            loop.tick();
            require(ran, "the completion should run at the first tick after its signal");
            require(!loop.tick() && !loop.hasWork(), "the loop should be out of work once the completion ran");
        }

        // One callback that throws used to take the rest of the drained
        // batch with it: the promises behind it were never settled.
        void checkAThrowingCallbackLosesNothing()
        {
            ::runtime::EventLoop loop;
            bool laterCallbackRan = false;
            bool completionRan = false;
            loop.post([]() { throw std::runtime_error("callback failed"); });
            loop.post([&laterCallbackRan]() { laterCallbackRan = true; });
            loop.expectCompletion([&completionRan]() { completionRan = true; })();
            bool thrown = false;
            try
            {
                loop.tick();
            }
            catch (const std::runtime_error&)
            {
                thrown = true;
            }
            require(thrown, "the callback's exception should leave tick()");
            loop.tick();
            require(laterCallbackRan, "MYT-640: the callback posted after the one that threw was lost");
            require(completionRan, "MYT-640: the completion signalled with the callback that threw was lost");
        }

        // The real natives: with no event loop yet (a host that calls into a
        // script), the worker thread used to settle the promise itself, and
        // with it ran whatever awaited the promise.
        void checkNativePromiseIsSettledByTheLoop()
        {
            ScriptInterpreter interpreter;
            const value::Value result = interpreter.callFunction(
                "__net_socket_sendAsync", {value::Value(int64_t{987654321}), value::Value(std::string("x"))});
            require(value::isPromise(result), "__net_socket_sendAsync should return a promise");
            const auto promise = value::asPromise(result);

            // The worker fails at once: there is no such socket.
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            require(promise->isPending(),
                    "MYT-640: the promise was settled without the event loop, so by the worker thread");

            auto* loop = interpreter.getVM()->getEventLoop();
            require(loop != nullptr, "an async native should create the VM's event loop");
            require(tickUntil(*loop, [&]() { return !promise->isPending(); }),
                    "the promise was never settled");
            require(promise->isRejected() &&
                    promise->getError().find("invalid or closed socket handle") != std::string::npos,
                    "the send on an unknown socket should reject, got: '" + promise->getError() + "'");
        }
    }

    void LibraryTestSuite::setupWorkerThreadTests()
    {
        // === MYT-640: worker threads hand plain data to the VM thread ===
        addCallbackTest("MYT-640 a worker's result is converted on the event loop's thread",
            "",
            [](ScriptAPI&) { checkResultIsConvertedOnTheLoopThread(); });
        addCallbackTest("MYT-640 failed work and a failed conversion reject on the event loop",
            "",
            [](ScriptAPI&) { checkFailuresRejectOnTheLoopThread(); });
        addCallbackTest("MYT-640 callbacks posted from many threads all run",
            "",
            [](ScriptAPI&) { checkPostFromManyThreadsLosesNothing(); });
        addCallbackTest("MYT-640 a worker that outlives its event loop touches nothing",
            "",
            [](ScriptAPI&) { checkWorkerThatOutlivesItsLoopTouchesNothing(); });
        addCallbackTest("MYT-640 the event loop has work while a completion is pending",
            "",
            [](ScriptAPI&) { checkLoopHasWorkWhileACompletionIsPending(); });
        addCallbackTest("MYT-640 a posted callback that throws loses nothing behind it",
            "",
            [](ScriptAPI&) { checkAThrowingCallbackLosesNothing(); });
        addCallbackTest("MYT-640 a network native's promise is settled by the event loop",
            "",
            [](ScriptAPI&) { checkNativePromiseIsSettledByTheLoop(); });
    }
}
