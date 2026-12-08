#include "ScriptApiNativeTestSuite.hpp"
#include <cstddef>
#include <cstdint>
#include <exception>
#include <stdexcept>
#include <string>

#include "../testFramework/SmallStackThread.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"

// MYT-642: a recursion through native callbacks (reflection's Method.invoke
// and Constructor.newInstance, a toString() run by a string concatenation)
// nests an interpreter loop on the native stack per level. It used to end the
// process with a native stack overflow, and an ordinary script exception
// thrown ~45 levels deep did the same on its way out.
namespace tests::testSuite
{
    using namespace testFramework;
    using services::ScriptInterpreter;

    namespace
    {
        const std::string kNested = "mType/tests/testFiles/scriptapi/myt642NestedCallbacks.mt";

        // The Windows default for a thread. The tests run on a thread of
        // their own with this stack, so the depth they reach does not depend
        // on the platform's default (see SmallStackThread.hpp).
        constexpr std::size_t kStackBytes = 1024 * 1024;

        // Far past what any stack holds.
        constexpr int64_t kUnbounded = 1000000;

        void require(bool condition, const std::string& message)
        {
            if (!condition)
            {
                throw std::runtime_error(message);
            }
        }

        value::Value call(ScriptInterpreter& interp, const std::string& function, int64_t argument)
        {
            return interp.callFunction(function, {value::Value(argument)});
        }

        int64_t callInt(ScriptInterpreter& interp, const std::string& function, int64_t argument)
        {
            const value::Value result = call(interp, function, argument);
            require(value::isInt(result), function + " should return an int");
            return value::asInt(result);
        }

        std::string callString(ScriptInterpreter& interp, const std::string& function, int64_t argument)
        {
            const value::Value result = call(interp, function, argument);
            require(value::isAnyString(result), function + " should return a string");
            return std::string(value::asStringView(result));
        }

        // What `function(kUnbounded)` ends with: the error's text, or "" when
        // it returned.
        std::string errorOfUnbounded(ScriptInterpreter& interp, const std::string& function)
        {
            try
            {
                call(interp, function, kUnbounded);
            }
            catch (const std::exception& error)
            {
                return error.what();
            }
            return "";
        }

        // `down` recurses through a native callback up to its argument and
        // returns the deepest level it reached.
        //   1. Unbounded, it ends with the located stack-overflow error.
        //   2. That error left through every nested loop and each restored
        //      the VM: the same recursion still runs to a small depth.
        // Returns the level the unbounded recursion reached.
        int64_t checkOverflowIsReported(ScriptInterpreter& interp, const std::string& down)
        {
            const std::string error = errorOfUnbounded(interp, down);
            require(error.find("Stack overflow: the native stack is exhausted") != std::string::npos,
                    down + " without a bound should end with the native stack-overflow error, got: '" +
                    error + "'");
            const int64_t deepest = value::asInt(interp.callFunction("deepestReached"));
            require(deepest >= 8, down + " reached only level " + std::to_string(deepest) +
                                  " before the stack ran out");
            require(callInt(interp, down, 6) == 6,
                    down + "(6) should reach level 6 after the overflow was reported");
            return deepest;
        }

        // `thrower` throws at the bottom of the same recursion and catches at
        // the top. Three quarters of the way to the overflow, the exception
        // must cross every level: each used to rethrow inside its catch
        // block, and those stacked up on the native stack.
        void checkExceptionCrossesLevels(ScriptInterpreter& interp, const std::string& thrower,
                                         int64_t deepest)
        {
            const int64_t depth = deepest * 3 / 4;
            const std::string caught = callString(interp, thrower, depth);
            require(caught == "bottom reached",
                    thrower + "(" + std::to_string(depth) + ") should catch the exception thrown " +
                    "at the bottom, got: '" + caught + "'");
            // And again: the first crossing left the VM usable.
            require(callString(interp, thrower, 5) == "bottom reached",
                    thrower + "(5) should still work after a deep exception");
        }
    }

    void ScriptApiNativeTestSuite::setupNativeStackTests()
    {
        // === MYT-642: recursion through native callbacks ===

        // VirtualMachine::invokeMethod per level.
        addInterpreterCallbackTest("MYT-642 reflective method recursion ends with a stack-overflow error",
            kNested,
            [](ScriptInterpreter& interp) {
                runOnThreadWithStack(kStackBytes, [&interp] {
                    const int64_t deepest = checkOverflowIsReported(interp, "reflectDown");
                    checkExceptionCrossesLevels(interp, "reflectThrow", deepest);
                });
            });

        // VirtualMachine::createObject per level.
        addInterpreterCallbackTest("MYT-642 reflective constructor recursion ends with a stack-overflow error",
            kNested,
            [](ScriptInterpreter& interp) {
                runOnThreadWithStack(kStackBytes, [&interp] {
                    checkOverflowIsReported(interp, "constructDown");
                });
            });

        // A host may call the VM from a thread with a small stack (a
        // job-system worker). The guard keeps a quarter of such a stack free;
        // asking for the full 128 KB would refuse every call made there.
        addInterpreterCallbackTest("MYT-642 a host thread with a small stack can still call into the VM",
            kNested,
            [](ScriptInterpreter& interp) {
                runOnThreadWithStack(128 * 1024, [&interp] {
                    const value::Value result = interp.callFunction("deepestReached");
                    require(value::isInt(result), "deepestReached() should return an int on a 128 KB stack");
                });
            });

        // The mini-interpreter (VirtualMachine::callMethodFromJit) per level,
        // in both tiers: string concatenation calls toString() through it.
        addInterpreterCallbackTest("MYT-642 toString recursion through concatenation ends with a stack-overflow error",
            kNested,
            [](ScriptInterpreter& interp) {
                runOnThreadWithStack(kStackBytes, [&interp] {
                    const int64_t deepest = checkOverflowIsReported(interp, "toStringDown");
                    checkExceptionCrossesLevels(interp, "toStringThrow", deepest);
                });
            });
    }
}
