#include "ScriptApiNativeTestSuite.hpp"
#include <exception>
#include <stdexcept>
#include <string>
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-699: a host that calls into scripts from its frame loop turns the waiting
// of blockOn() off.
namespace tests::testSuite
{
    using namespace testFramework;
    using services::ScriptInterpreter;

    namespace
    {
        const std::string kHostScript = "mType/tests/testFiles/scriptapi/myt699BlockOn.mt";
        const std::string kNotAllowed =
            "blockOn() may not wait here: the host does not allow it. Await the promise in an async function";

        void require(bool condition, const std::string& message)
        {
            if (!condition) throw std::runtime_error(message);
        }

        std::string text(ScriptInterpreter& interp, const std::string& method)
        {
            const value::Value result = interp.callStaticMethod("Host", method, {});
            return value::isInt(result) ? std::to_string(value::asInt(result))
                                        : std::string(value::asStringView(result));
        }

        void requireText(ScriptInterpreter& interp, const std::string& method, const std::string& expected)
        {
            const std::string got = text(interp, method);
            require(got == expected, method + ": expected '" + expected + "', got '" + got + "'");
        }

        void checkSwitch(ScriptInterpreter& interp)
        {
            require(interp.getVM()->isBlockOnEnabled(), "blockOn() may wait unless the host says otherwise");
            requireText(interp, "readOrMessage", "waited 5");

            interp.getVM()->setBlockOnEnabled(false);
            requireText(interp, "readSettled", "4");
            requireText(interp, "readOrMessage", kNotAllowed);

            interp.getVM()->setBlockOnEnabled(true);
            requireText(interp, "readOrMessage", "waited 5");
        }

        void checkUncaught(ScriptInterpreter& interp)
        {
            interp.getVM()->setBlockOnEnabled(false);
            std::string error;
            try
            {
                text(interp, "readDelay");
            }
            catch (const std::exception& e)
            {
                error = e.what();
            }
            require(error.find(kNotAllowed) != std::string::npos, "the host gets the exception, got '" + error + "'");
            requireText(interp, "readSettled", "4");
        }
    }

    void ScriptApiNativeTestSuite::setupBlockOnTests()
    {
        // === MYT-699: blockOn() in a host ===
        addInterpreterCallbackTest("MYT-699 a host turns the waiting of blockOn off and on", kHostScript,
            [](ScriptInterpreter& interp) { checkSwitch(interp); });
        addInterpreterCallbackTest("MYT-699 blockOn that may not wait throws out of the host's call", kHostScript,
            [](ScriptInterpreter& interp) { checkUncaught(interp); });
    }
}
