#include "DebuggerTestSuite.hpp"

#include "../../debugger/DebugContext.hpp"
#include "../../debugger/DebugProtocol.hpp"
#include "../../debugger/VMVariableInspector.hpp"
#include "../../runtime/EventLoop.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/PromiseValue.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// MYT-757: where a debugged script stops, and the calls it shows there.
namespace tests::testSuite
{
    namespace
    {
        using debugger::DebugContext;
        using debugger::DebugEvent;

        // Runs a script in the debugger, which writes a line for each stop:
        // "<why> <calls, the innermost first>[ | <variables>]".
        class DebuggedScript
        {
        public:
            using Answer = void (DebugContext::*)();

            explicit DebuggedScript(const std::string& name)
                : script("mType/tests/testFiles/debugger/" + name)
            {
                interpreter.getVM()->setJitEnabled(false);  // the debugger runs in the interpreter
                DebugContext::shutdown();
                DebugContext::initialize();
                context().continueExecution();
                context().setEventCallback([this](const DebugEvent& event) { stopped(event); });
                interpreter.enableDebugging();
            }

            ~DebuggedScript()
            {
                context().setEventCallback(nullptr);
                DebugContext::shutdown();
            }

            DebuggedScript& breakAt(int line)
            {
                context().addBreakpoint(script, line);
                return *this;
            }

            DebuggedScript& breakOnExceptions(const std::string& filter)
            {
                context().setExceptionBreakpoints({filter});
                return *this;
            }

            DebuggedScript& show(std::vector<std::string> names)
            {
                shown = std::move(names);
                return *this;
            }

            // How the script goes on after its first stops; then it continues.
            DebuggedScript& answer(std::vector<Answer> first)
            {
                answers = std::move(first);
                return *this;
            }

            // The way `mType --debug` does it.
            DebuggedScript& run()
            {
                context().pushCallFrame("<main>", errors::SourceLocation(script, 1, 1));
                try
                {
                    interpreter.runScript(script);
                }
                catch (const std::exception&)
                {
                    stops += "the script failed\n";
                }
                context().popCallFrame();
                return *this;
            }

            void requireStops(const std::string& expected) const
            {
                if (stops != expected) throw std::runtime_error("expected the stops:\n" + expected + "got:\n" + stops);
            }

            services::ScriptInterpreter interpreter;

        private:
            static DebugContext& context() { return DebugContext::getInstance(); }

            void stopped(const DebugEvent& event)
            {
                stops += event.type == DebugEvent::Type::EXCEPTION_THROWN ? "exception"
                       : event.type == DebugEvent::Type::STEP_COMPLETE ? "step" : "breakpoint";
                auto calls = context().getCallStack();
                std::reverse(calls.begin(), calls.end());
                for (const auto& call : calls)
                {
                    stops += " " + call.functionName + ":" + std::to_string(call.location.getLine());
                }
                if (!calls.empty() && calls.front().location.getLine() != event.location.getLine())
                {
                    stops += " but at line " + std::to_string(event.location.getLine());
                }
                addVariables();
                stops += "\n";
                (context().*(next < answers.size() ? answers[next++] : &DebugContext::continueExecution))();
            }

            void addVariables()
            {
                if (shown.empty()) return;
                stops += " |";
                debugger::VMVariableInspector inspector;
                for (const auto& variable : inspector.getLocalVariables(interpreter.getVM()))
                {
                    if (std::find(shown.begin(), shown.end(), variable.name) == shown.end()) continue;
                    stops += " " + variable.name + "=" + variable.value;
                }
            }

            const std::string script;
            std::string stops;
            std::vector<std::string> shown;
            std::vector<Answer> answers;
            std::size_t next = 0;
        };

        constexpr DebuggedScript::Answer STEP_INTO = &DebugContext::stepInto;
        constexpr DebuggedScript::Answer STEP_OVER = &DebugContext::stepOver;
        constexpr DebuggedScript::Answer STEP_OUT = &DebugContext::stepOut;

        // Once for each exception, with the calls and the variables of the
        // throw: not again behind a finally block or a native call.
        void checkStopsAtExceptions()
        {
            DebuggedScript script("exceptionStops.mt");
            script.breakOnExceptions("all").show({"n", "local"}).run().requireStops(
                "exception thrower/int:5 middle/int:10 outer/int:18 <main>:57 | n=1 local=2\n"
                "exception thrower/int:5 again:28 <main>:58 | n=5 local=10\n"
                "exception again:30 <main>:58 |\n"
                "exception thrower/int:5 Loud::toString:43 throughNativeCall:50 <main>:59 | n=7 local=14\n");
        }

        void checkStopAtAnUncaughtException()
        {
            DebuggedScript("exceptionStops.mt").breakOnExceptions("uncaught").run().requireStops("");
            DebuggedScript script("uncaughtStop.mt");
            script.breakOnExceptions("uncaught").show({"n", "local"}).run().requireStops(
                "exception fails/int:5 cleansUp/int:10 <main>:16 | n=4 local=8\n"
                "the script failed\n");
        }

        // The calls an exception ended were still shown, and counted by a step.
        void checkCallsAfterExceptions()
        {
            DebuggedScript("exceptionStops.mt").breakAt(60).run().requireStops("breakpoint <main>:60\n");
            DebuggedScript script("exceptionStops.mt");
            script.breakAt(5).answer({STEP_OVER, STEP_OVER, STEP_OUT, STEP_OVER, STEP_INTO, STEP_OVER, STEP_OVER, STEP_OVER})
                .run().requireStops(
                    "breakpoint thrower/int:5 middle/int:10 outer/int:18 <main>:57\n"
                    "step middle/int:11 outer/int:18 <main>:57\n"
                    "step middle/int:12 outer/int:18 <main>:57\n"
                    "step outer/int:19 <main>:57\n"
                    "step outer/int:20 <main>:57\n"
                    "step <main>:57\n"
                    "step <main>:58\n"
                    "step <main>:59\n"
                    "step <main>:60\n");
        }

        void checkBreakpointOnEveryVisit()
        {
            DebuggedScript("lineStops.mt").breakAt(24).run().requireStops(
                "breakpoint <main>:24\nbreakpoint <main>:24\nbreakpoint <main>:24\n");
            DebuggedScript("lineStops.mt").breakAt(2).show({"b"}).run().requireStops(
                "breakpoint add/int,int:2 <main>:24 | b=0\nbreakpoint add/int,int:2 <main>:25 | b=1\n"
                "breakpoint add/int,int:2 <main>:24 | b=1\nbreakpoint add/int,int:2 <main>:25 | b=1\n"
                "breakpoint add/int,int:2 <main>:24 | b=2\nbreakpoint add/int,int:2 <main>:25 | b=1\n");
            // Not again when the inner call returns to the line.
            DebuggedScript("lineStops.mt").breakAt(7).show({"n"}).run().requireStops(
                "breakpoint factorial/int:7 <main>:27 | n=3\n"
                "breakpoint factorial/int:7 factorial/int:7 <main>:27 | n=2\n");
        }

        // A host calls a method for every frame; its only line is all it ran before.
        void checkBreakpointInEveryCallOfAHost()
        {
            DebuggedScript script("lineStops.mt");
            script.run().breakAt(18);
            const auto counter = script.interpreter.createObject("Counter");
            script.interpreter.callMethod(counter, "next", {});
            script.interpreter.callMethod(counter, "next", {});
            script.requireStops("breakpoint Counter::next:18\nbreakpoint Counter::next:18\n");
        }

        void checkSteps()
        {
            DebuggedScript script("lineStops.mt");
            script.breakAt(24).answer({STEP_INTO, STEP_OUT, STEP_OVER, STEP_OVER, STEP_OVER}).run().requireStops(
                "breakpoint <main>:24\n"
                "step add/int,int:2 <main>:24\n"
                "step <main>:24\n"
                "step <main>:25\n"
                "step <main>:23\n"
                "step <main>:24\n"
                "breakpoint <main>:24\n");
        }

        void checkAsyncCalls()
        {
            // Not again where the rejection is awaited.
            DebuggedScript("asyncStops.mt").breakOnExceptions("all").run().requireStops(
                "exception broken:12 main:30 <main>:37\n");
            DebuggedScript("asyncStops.mt").breakAt(28).answer({STEP_OVER, STEP_OVER, STEP_OVER}).run().requireStops(
                "breakpoint main:28 <main>:37\nstep main:29 <main>:37\nstep main:30 <main>:37\nstep main:31 <main>:37\n");

            // An async call of a host, and its rest behind the await.
            DebuggedScript script("asyncStops.mt");
            script.run().breakAt(21).breakAt(23);
            const auto worker = script.interpreter.createObject("Worker");
            const auto result = script.interpreter.callMethod(worker, "run", {value::Value(int64_t{1})});
            const auto promise = value::asPromise(result);
            script.interpreter.getVM()->ensureEventLoop()->run();
            if (!promise->isFulfilled())
            {
                throw std::runtime_error("the call should give its value: " +
                                         (promise->isPending() ? "it still waits" : promise->getError()));
            }
            script.requireStops("breakpoint Worker::run/int:21\nbreakpoint Worker::run/int:23\n");
        }

        // As every client reads it.
        void checkStackTraceOrder()
        {
            std::ostringstream sent;
            debugger::DebugProtocol::setProtocolStream(&sent);
            debugger::DebugProtocol::sendStackTrace({
                {"<main>", errors::SourceLocation("a.mt", 9, 1), 0}, {"inner/int", errors::SourceLocation("a.mt", 2, 1), 1}});
            debugger::DebugProtocol::setProtocolStream(nullptr);
            const auto message = debugger::DebugProtocol::parse(sent.str());
            if (message.getParameter("frame0") != "inner/int@a.mt:2" || message.getParameter("frame1") != "<main>@a.mt:9")
            {
                throw std::runtime_error("the innermost call comes first, got: " + sent.str());
            }
        }
    }

    void DebuggerTestSuite::setupStopTests()
    {
        const std::vector<std::pair<std::string, std::function<void()>>> checks = {
            {"stops: an exception stops once, with the calls and variables of its throw", checkStopsAtExceptions},
            {"stops: the filter 'uncaught' stops at the throw of what nobody catches", checkStopAtAnUncaughtException},
            {"stops: calls that an exception ended are gone", checkCallsAfterExceptions},
            {"stops: a breakpoint is hit at every visit of its line", checkBreakpointOnEveryVisit},
            {"stops: a breakpoint is hit in every call of a host", checkBreakpointInEveryCallOfAHost},
            {"stops: steps into, out of and over calls", checkSteps},
            {"stops: async calls", checkAsyncCalls},
            {"protocol: a stack trace starts with the innermost call", checkStackTraceOrder},
        };
        for (const auto& [name, check] : checks)
        {
            addCallbackTest(name, "", [check = check](services::ScriptAPI&) { check(); });
        }
    }
}
