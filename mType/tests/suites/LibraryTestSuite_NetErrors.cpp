#include "LibraryTestSuite.hpp"
#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
#include "../../environment/EnvironmentBuilder.hpp"
#include "../../environment/NativeContext.hpp"
#include "../../net/AsyncHelper.hpp"
#include "../../net/NetErrors.hpp"
#include "../../runtime/EventLoop.hpp"
#include "../../services/ScriptAPI.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/AsyncPromiseValue.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/PromiseValue.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-644: a failed network operation rejects its promise with a
// Network*Exception instance (net/NetErrors.hpp), so a script can catch it,
// and `await` turns a rejection that carries only text into a
// RuntimeException. The fixtures need no network: a never-connected socket
// rejects at once, and the loopback ones listen on port 0 of 127.0.0.1 (no
// firewall prompt).
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;

    namespace
    {
        const std::string kNetDir = "mType/tests/testFiles/network/";

        void require(bool condition, const std::string& message)
        {
            if (!condition) throw std::runtime_error(message);
        }

        std::string textField(const value::Value& instance, const std::string& field)
        {
            auto object = value::asObject(instance);
            require(object != nullptr, "the exception should be an object");
            const value::Value text = object->getFieldValue(field);
            require(value::isAnyString(text), "field '" + field + "' should be a string");
            return std::string(value::asStringView(text));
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

        void checkPrefixesSelectTheClass(ScriptInterpreter& interp)
        {
            struct Case { const char* raw; const char* className; const char* message; };
            const Case cases[] = {
                {"dns:no such host", "DnsException", "no such host"},
                {"timeout:recv timed out", "TimeoutException", "recv timed out"},
                {"connection:refused", "ConnectionException", "refused"},
                {"http:bad gateway", "HttpException", "bad gateway"},
                {"socket already connected", "NetworkException", "socket already connected"},
                {"weird:prefix", "NetworkException", "weird:prefix"},
            };
            for (const Case& c : cases)
            {
                const auto error = net::makeNetError(interp.getEnvironment(), c.raw);
                require(error.has_value(), std::string("no exception built for '") + c.raw + "'");
                require(error->className == c.className,
                        std::string("'") + c.raw + "' should be a " + c.className + ", got " + error->className);
                require(textField(error->instance, "message") == c.message,
                        std::string("'") + c.raw + "' should carry the message '" + c.message + "'");
                require(textField(error->instance, "stackTrace").empty(), "stackTrace should be empty");
            }
            // The constructor does not run: HttpException.status is set by hand.
            const auto http = net::makeNetError(interp.getEnvironment(), "http:bad gateway");
            const value::Value status = value::asObject(http->instance)->getFieldValue("status");
            require(value::isInt(status) && value::asInt(status) == 0, "HttpException.status should be 0");
        }

        void checkFallsBackToALoadedClass(ScriptInterpreter& interp)
        {
            const auto error = net::makeNetError(interp.getEnvironment(), "connection:refused");
            require(error.has_value(), "Exception is loaded: an exception should be built");
            require(error->className == "Exception",
                    "with no network class loaded the error should be an Exception, got " + error->className);
            require(textField(error->instance, "message") == "refused", "the message should lose its prefix");
        }

        void checkNoClassKeepsTheText()
        {
            environment::EnvironmentBuilder builder;
            const auto bare = builder.build();
            require(!net::makeNetError(bare, "connection:refused").has_value(),
                    "with no exception class loaded nothing should be built");
            require(!net::makeNetError(nullptr, "connection:refused").has_value(),
                    "without an environment nothing should be built");

            auto promise = std::make_shared<value::AsyncPromiseValue>();
            net::rejectWithNetError(*promise, bare, "connection:refused");
            require(promise->isRejected(), "the promise should be rejected");
            require(promise->getError() == "connection:refused", "the rejection should keep its text");
            require(!value::isObject(promise->getExceptionValue()), "there is no class to build an instance of");
        }

        void checkRunAsyncRejectsWithAnInstance(ScriptInterpreter& interp)
        {
            ::runtime::EventLoop loop;
            auto promise = net::runAsync<int>(
                loop,
                []() -> int { throw std::runtime_error("connection:refused"); },
                [](int) -> value::Value { return static_cast<int64_t>(0); },
                interp.getEnvironment());
            require(tickUntil(loop, [&]() { return !promise->isPending(); }), "the promise was never settled");
            require(promise->isRejected(), "failed work should reject the promise");
            require(promise->getExceptionTypeName() == "ConnectionException",
                    "the rejection should carry a ConnectionException, got '" + promise->getExceptionTypeName() + "'");
            require(value::isObject(promise->getExceptionValue()), "the rejection should carry an instance");
            require(promise->getError() == "connection:refused", "getError() should keep the raw text");
        }

        // === Natives for the await fallback fixtures ===

        value::Value rejectNow(void*, environment::NativeContext&, std::span<const value::Value> args)
        {
            auto promise = std::make_shared<value::AsyncPromiseValue>();
            promise->reject(std::string(value::asStringView(args[0])));
            return value::Value(std::static_pointer_cast<value::PromiseValue>(promise));
        }

        // Pending until the event loop runs the posted rejection.
        value::Value rejectLater(void*, environment::NativeContext& ctx, std::span<const value::Value> args)
        {
            auto promise = std::make_shared<value::AsyncPromiseValue>();
            const std::string text(value::asStringView(args[0]));
            ctx.vm->ensureEventLoop()->post([promise, text]() { promise->reject(text); });
            return value::Value(std::static_pointer_cast<value::PromiseValue>(promise));
        }

        value::Value report(void* userData, environment::NativeContext&, std::span<const value::Value> args)
        {
            static_cast<std::vector<std::string>*>(userData)->emplace_back(value::asStringView(args[0]));
            return std::monostate{};
        }

        void registerRejectingNatives(ScriptInterpreter& interp, std::vector<std::string>& reports)
        {
            auto registry = interp.getEnvironment()->getNativeRegistry();
            registry->registerNativeFunction("__native__myt644_rejectNow", {nullptr, rejectNow});
            registry->registerNativeFunction("__native__myt644_rejectLater", {nullptr, rejectLater});
            registry->registerNativeFunction("__native__myt644_report", {&reports, report});
        }

        void checkTextOnlyRejectionsAreCaught(ScriptInterpreter& interp)
        {
            std::vector<std::string> reports;
            registerRejectingNatives(interp, reports);
            interp.runScript(kNetDir + "myt644PlainRejection.mt");
            const std::vector<std::string> expected = {
                "caught: rejected at once",
                "caught: rejected later",
                "caught: rejected in async function",
            };
            std::string got;
            for (const auto& line : reports) got += "\n  " + line;
            require(reports == expected, "MYT-644: text-only rejections should be caught with their text; got:" + got);
        }

        void checkUncaughtTextOnlyRejectionIsLocated(ScriptInterpreter& interp)
        {
            std::vector<std::string> reports;
            registerRejectingNatives(interp, reports);
            std::string error;
            try
            {
                interp.runScript(kNetDir + "myt644PlainRejectionUncaught.mt");
            }
            catch (const std::exception& e)
            {
                error = e.what();
            }
            require(!error.empty(), "the uncaught rejection should end the script with an error");
            require(error.find("myt644PlainRejectionUncaught.mt:6") != std::string::npos,
                    "the error should be located at the await, got: " + error);
            require(error.find("nobody catches this") != std::string::npos,
                    "the error should carry the rejection's text, got: " + error);
        }
    }

    void LibraryTestSuite::setupNetErrorTests()
    {
        const std::string netPass = kNetDir + "pass/";
        const std::string netError = kNetDir + "error/";

        // === MYT-644: what a network error becomes (net::makeNetError) ===
        addInterpreterCallbackTest("MYT-644 an error's prefix selects its network exception class",
            kNetDir + "myt644NetErrorClasses.mt",
            [](ScriptInterpreter& interp) { checkPrefixesSelectTheClass(interp); });
        addInterpreterCallbackTest("MYT-644 a network error falls back to a class the script loaded",
            kNetDir + "myt644ExceptionOnly.mt",
            [](ScriptInterpreter& interp) { checkFallsBackToALoadedClass(interp); });
        addCallbackTest("MYT-644 with no exception class loaded a rejection keeps only its text",
            "",
            [](ScriptAPI&) { checkNoClassKeepsTheText(); });
        addInterpreterCallbackTest("MYT-644 runAsync with an environment rejects with an instance",
            kNetDir + "myt644NetErrorClasses.mt",
            [](ScriptInterpreter& interp) { checkRunAsyncRejectsWithAnInstance(interp); });

        // === MYT-644: rejections a script can catch (no listener) ===
        addOutputVerificationTest("MYT-644 a network rejection is caught by class, base class and Exception",
                                  netPass + "myt644RejectionCaught.mt");
        addOutputVerificationTest("MYT-644 a network rejection crosses Method.invoke of an async method",
                                  netPass + "myt644RejectionThroughInterop.mt");
        addOutputVerificationTest("MYT-644 network rejections classified by compiled code",
                                  netPass + "myt644RejectionWarm.mt");
        addTestFromFile("MYT-644 an uncaught network rejection reports its class, message and place",
                        netError + "myt644RejectionUncaught.mt", TestType::ERROR_EXPECTED,
                        "TcpSocket.mt:35:20: User exception thrown: ConnectionException: socket not connected");

        // === MYT-644: await of a promise rejected with text only ===
        addInterpreterCallbackTest("MYT-644 a text-only rejection is caught as a RuntimeException",
            "",
            [](ScriptInterpreter& interp) { checkTextOnlyRejectionsAreCaught(interp); });
        addInterpreterCallbackTest("MYT-644 an uncaught text-only rejection is located at the await",
            "",
            [](ScriptInterpreter& interp) { checkUncaughtTextOnlyRejectionIsLocated(interp); });

        // === MYT-644: loopback sockets (127.0.0.1, port 0) ===
        addOutputVerificationTest("MYT-644 loopback echo on a port the system picked",
                                  netPass + "myt644LoopbackEcho.mt");
        addOutputVerificationTest("MYT-750 a consumer with another accept",
                                  netPass + "consumerWithTwoAccepts.mt");
        addOutputVerificationTest("MYT-644 a refused connection is a ConnectionException",
                                  netPass + "myt644LoopbackRefused.mt");
        addOutputVerificationTest("MYT-644 a receive timeout is a TimeoutException",
                                  netPass + "myt644LoopbackTimeout.mt");
        addOutputVerificationTest("MYT-699 Http And TcpSocket Calls That Wait",
                                  netPass + "httpSyncLoopback.mt");
        addOutputVerificationTest("MYT-644 listen errors are caught",
                                  netPass + "myt644ListenErrorsCaught.mt");
    }
}
