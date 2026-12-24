#include "LibraryTestSuite.hpp"
#include <filesystem>
#include <stdexcept>
#include <string>
#include "../testFramework/InProcessLibraryConsumer.hpp"
#include "../testFramework/LibraryConsumerExe.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/runtime/utils/LambdaInterface.hpp"

// MYT-744: calls of a library's functions, run in the test's process and as an
// exe. Projects: function-lib and function-consumer. The calls that must not
// compile are in LibraryTestSuite_GenericArguments.cpp.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;

    namespace
    {
        const std::string kProjects = "mType/tests/testFiles/library/projects/";
        const std::string kLibrary = kProjects + "function-lib/FunctionLib.mtproj";
        const std::string kConsumerRoot = kProjects + "function-consumer/";
        const std::string kConsumer = kConsumerRoot + "FunctionCalls.mtproj";
        const std::string kExpected =
            "1.5 100 0\n42 shows 5\ntrue false\none, two 5\ncrate, array of 2, grower 2\n"
            "true false crate 1.5 true\ntrue true 6 true false\n750\n1.5\n";

        void requireExpected(const std::string& output)
        {
            if (output.find(kExpected) == std::string::npos)
            {
                throw std::runtime_error("expected:\n" + kExpected + "got:\n" + output);
            }
        }
    }

    void LibraryTestSuite::setupFunctionCallTests()
    {
        addInterpreterCallbackTest("MYT-744 Calls of library functions", "", [](ScriptInterpreter& interp) {
            RemoveOnExit cleanup;
            const std::filesystem::path library = installLibrary(kLibrary, kConsumerRoot, cleanup);
            requireExpected(runConsumerInProcess(interp, kConsumer, library, "App", "main", {value::Value{}}));
        });
        addInterpreterCallbackTest("MYT-744 A lambda keeps its interface when its library is unloaded", "",
                                   [](ScriptInterpreter& interp) {
            RemoveOnExit cleanup;
            const std::filesystem::path library = installLibrary(kLibrary, kConsumerRoot, cleanup);
            runConsumerInProcess(interp, kConsumer, library, "App", "main", {value::Value{}});
            const value::Value lambda = interp.callStaticMethod("App", "theirs");
            interp.unloadLibrary("FunctionLib");
            if (vm::runtime::utils::LambdaInterface::of(*value::asLambda(lambda)) != "Grower")
            {
                throw std::runtime_error("the lambda should still be a Grower");
            }
        });
        addCallbackTest("MYT-744 Calls of library functions (exe)", "", [](ScriptAPI&) {
            RemoveOnExit cleanup;
            installLibrary(kLibrary, kConsumerRoot, cleanup);
            requireExpected(runConsumerExe(kConsumer, cleanup));
        });
    }
}
