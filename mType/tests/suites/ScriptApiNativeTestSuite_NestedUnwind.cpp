#include "ScriptApiNativeTestSuite.hpp"
#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include "../testFramework/SmallStackThread.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/NativeContext.hpp"
#include "../../environment/registry/NativeRegistry.hpp"
#include "../../errors/ScriptException.hpp"
#include "../../errors/UserException.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"
#include "../../vm/runtime/context/TypeArgMapPtr.hpp"

// MYT-643: a native call back into the VM (invokeMethod, invokeLambda,
// executeFunction, ...) put back a copy of the whole call stack when it
// ended, because the exception handler's search unwound the frames below the
// call as well. The search now stops at the call's depth, and the call keeps
// only that depth. These tests pin both halves: the caller's frames and
// locals survive an exception, and nested calls hold no copies of frames.
namespace tests::testSuite
{
    using namespace testFramework;
    using services::ScriptInterpreter;

    namespace
    {
        const std::string kUnwind = "mType/tests/testFiles/scriptapi/myt643NestedUnwind.mt";
        const std::string kGeneric = "mType/tests/testFiles/scriptapi/myt643GenericRecursion.mt";

        void require(bool condition, const std::string& message)
        {
            if (!condition)
            {
                throw std::runtime_error(message);
            }
        }

        std::shared_ptr<vm::runtime::BytecodeLambda> lambdaArg(std::span<const value::Value> args)
        {
            require(args.size() == 1 && value::isLambda(args[0]), "the native expects one lambda");
            return value::asLambda(args[0]);
        }

        value::Value callLambda(void*, environment::NativeContext& ctx, std::span<const value::Value> args)
        {
            return ctx.vm->invokeLambda(lambdaArg(args), std::vector<value::Value>{});
        }

        // As a host does that logs a callback's failure and carries on.
        value::Value swallow(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
        {
            auto& reports = *static_cast<std::vector<std::string>*>(userData);
            try
            {
                ctx.vm->invokeLambda(lambdaArg(args), std::vector<value::Value>{});
                reports.emplace_back("FAIL: nothing to swallow");
            }
            catch (const errors::UserException&)
            {
                reports.emplace_back("swallowed");
            }
            return std::monostate{};
        }

        // As ScriptAPI::callFunction does.
        value::Value callFunction(void*, environment::NativeContext& ctx, std::span<const value::Value> args)
        {
            require(args.size() == 1 && value::isAnyString(args[0]), "the native expects a function name");
            return ctx.vm->executeFunction(std::string(value::asStringView(args[0])), {});
        }

        value::Value report(void* userData, environment::NativeContext&, std::span<const value::Value> args)
        {
            static_cast<std::vector<std::string>*>(userData)->emplace_back(value::asStringView(args[0]));
            return std::monostate{};
        }

        // Runs `function` (no arguments) of the fixture with the natives
        // registered; returns its result and what it reported.
        int64_t runCase(ScriptInterpreter& interp, const std::string& function, std::vector<std::string>& reports)
        {
            auto registry = interp.getEnvironment()->getNativeRegistry();
            registry->registerNativeFunction("__native__myt643_callLambda", {nullptr, callLambda});
            registry->registerNativeFunction("__native__myt643_swallow", {&reports, swallow});
            registry->registerNativeFunction("__native__myt643_callFunction", {nullptr, callFunction});
            registry->registerNativeFunction("__native__myt643_report", {&reports, report});
            const value::Value result = interp.callFunction(function, {});
            require(value::isInt(result), function + " should return an int");
            return value::asInt(result);
        }

        void requireReports(const std::vector<std::string>& got, const std::vector<std::string>& expected,
                            const std::string& what)
        {
            std::string text;
            for (const auto& line : got) text += "\n  " + line;
            require(got == expected, "MYT-643: " + what + "; reported:" + text);
        }

        // The catch is in the frame that called the native: the search used
        // to pop it (and the frames under it), and the operand stack under
        // the call was lost, locals included.
        void checkCatchAroundNativeKeepsLocals(ScriptInterpreter& interp)
        {
            std::vector<std::string> reports;
            const int64_t sum = runCase(interp, "runCatch", reports);
            requireReports(reports, {"caught: thrown by thrower, local=40, b=2", "sum=42, outerLocal=7"},
                           "the catch around the native call should see its frame's locals");
            require(sum == 42, "runCatch should return 42");
        }

        // A native swallows the exception and the script goes on with its
        // locals as they were.
        void checkSwallowedExceptionKeepsLocals(ScriptInterpreter& interp)
        {
            std::vector<std::string> reports;
            const int64_t kept = runCase(interp, "runSwallow", reports);
            requireReports(reports,
                           {"swallowed", "after the swallowed exception: local=105", "kept=105, outerLocal=7"},
                           "the script should go on with its locals after a native swallowed an exception");
            require(kept == 105, "runSwallow should return 105");
        }

        // executeFunction's frame returns to the caller's own instruction:
        // the search used to find the caller's try there and hand the
        // exception back as the call's result, so the catch never ran.
        void checkReentryExceptionReachesTheCatch(ScriptInterpreter& interp)
        {
            std::vector<std::string> reports;
            const int64_t again = runCase(interp, "runReentry", reports);
            requireReports(reports, {"re-entry caught: thrown by thrower, local=9", "again=9, outerLocal=7"},
                           "an exception from a re-entered function should reach the script's catch");
            require(again == 9, "runReentry should return 9");
        }

        // The handler search now leaves the caller's frames on the stack, so
        // the reflective call must not decorate the exception with them
        // (decorateFromCallStack): the trace would then list the caller's
        // frames, starting at Method.invoke. The throw records no trace of
        // its own today (an empty trace is what it kept before, when the
        // search had emptied the stack); one it records starts at the throw.
        // (The location is kept either way: setLocation only fills an
        // unknown one.)
        void checkUncaughtKeepsItsTrace(ScriptInterpreter& interp)
        {
            std::vector<std::string> trace;
            bool thrown = false;
            try
            {
                interp.callFunction("uncaughtThroughInvoke", {});
            }
            catch (const errors::ScriptException& e)
            {
                thrown = true;
                trace = e.getStackTrace();
            }
            require(thrown, "uncaughtThroughInvoke should throw");
            if (!trace.empty() && trace.front().find("Boomer::boom") == std::string::npos)
            {
                throw std::runtime_error(
                    "MYT-643: the reflective call replaced the exception's trace; it starts at: " + trace.front());
            }
        }

        // Every level of the recursion is a Method.invoke made from a generic
        // method, whose frame holds its type arguments in the thread's pool.
        // On a thread of its own the pool starts empty, so what it owns at
        // the end is the most maps alive at once: one per level now; with a
        // copy of the call stack per call, about levels * levels / 2.
        void checkNestedCallsCopyNoFrames(ScriptInterpreter& interp)
        {
            constexpr int64_t kLevels = 40;
            std::size_t owned = 0;
            runOnThreadWithStack(8 * 1024 * 1024, [&interp, &owned] {
                const value::Value reached = interp.callFunction("genericDown", {value::Value(kLevels)});
                require(value::isInt(reached) && value::asInt(reached) == kLevels,
                        "genericDown should reach level " + std::to_string(kLevels));
                owned = vm::runtime::detail::threadLocalTypeArgPool().ownedCount();
            });
            require(owned >= static_cast<std::size_t>(kLevels),
                    "each level's generic frame should hold its type arguments; the pool owns " +
                    std::to_string(owned) + " map(s)");
            require(owned <= static_cast<std::size_t>(2 * kLevels + 8),
                    "MYT-643: a recursion " + std::to_string(kLevels) + " levels deep should hold one copy of " +
                    "each generic frame, but the pool owns " + std::to_string(owned) + " maps");
        }
    }

    void ScriptApiNativeTestSuite::setupNestedUnwindTests()
    {
        // === MYT-643: an exception in a native call back into the VM ===
        addInterpreterCallbackTest("MYT-643 a catch around a native call keeps its frame's locals",
            kUnwind,
            [](ScriptInterpreter& interp) { checkCatchAroundNativeKeepsLocals(interp); });
        addInterpreterCallbackTest("MYT-643 a native that swallows an exception leaves the script's locals intact",
            kUnwind,
            [](ScriptInterpreter& interp) { checkSwallowedExceptionKeepsLocals(interp); });
        addInterpreterCallbackTest("MYT-643 an exception from a re-entered function reaches the script's catch",
            kUnwind,
            [](ScriptInterpreter& interp) { checkReentryExceptionReachesTheCatch(interp); });
        addInterpreterCallbackTest("MYT-643 an uncaught exception keeps its trace across Method.invoke",
            kUnwind,
            [](ScriptInterpreter& interp) { checkUncaughtKeepsItsTrace(interp); });

        // === MYT-643: nested calls hold no copies of the call stack ===
        addInterpreterCallbackTest("MYT-643 a reflective recursion holds no copies of its frames",
            kGeneric,
            [](ScriptInterpreter& interp) { checkNestedCallsCopyNoFrames(interp); });
    }
}
