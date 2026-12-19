#include "ScriptApiNativeTestSuite.hpp"
#include <span>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include "../../environment/Environment.hpp"
#include "../../environment/NativeContext.hpp"
#include "../../environment/registry/NativeRegistry.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-647: a native that calls VirtualMachine::invokeLambda on an async lambda
// gets the Promise of the async invocation driver. The driver resolved it with
// the lambda's own promise, so the script needed two awaits for the value.
namespace tests::testSuite
{
    using namespace testFramework;
    using services::ScriptInterpreter;

    namespace
    {
        const std::string kAsyncLambda = "mType/tests/testFiles/scriptapi/myt647AsyncLambdaThroughNative.mt";

        void require(bool condition, const std::string& message)
        {
            if (!condition)
            {
                throw std::runtime_error(message);
            }
        }

        value::Value callAsync(void*, environment::NativeContext& ctx, std::span<const value::Value> args)
        {
            require(args.size() == 2 && value::isLambda(args[0]), "the native expects a lambda and an argument");
            return ctx.vm->invokeLambda(value::asLambda(args[0]), std::vector<value::Value>{args[1]});
        }

        value::Value report(void* userData, environment::NativeContext&, std::span<const value::Value> args)
        {
            static_cast<std::vector<std::string>*>(userData)->emplace_back(value::asStringView(args[0]));
            return std::monostate{};
        }

        void checkAsyncLambdaThroughNative(ScriptInterpreter& interp)
        {
            std::vector<std::string> reports;
            auto registry = interp.getEnvironment()->getNativeRegistry();
            registry->registerNativeFunction("__native__myt647_callAsync", {nullptr, callAsync});
            registry->registerNativeFunction("__native__myt647_report", {&reports, report});
            interp.runScript(kAsyncLambda);

            const std::vector<std::string> expected = {"value: 42", "caught: bad 5"};
            std::string got;
            for (const auto& line : reports) got += "\n  " + line;
            require(reports == expected,
                    "MYT-647: one await on an async lambda invoked by a native should give its value; reported:" + got);
        }
    }

    void ScriptApiNativeTestSuite::setupAsyncLambdaTests()
    {
        // === MYT-647: an async lambda invoked by a native ===
        addInterpreterCallbackTest("MYT-647 an async lambda invoked by a native gives its value after one await", "",
            [](ScriptInterpreter& interp) { checkAsyncLambdaThroughNative(interp); });
    }
}
