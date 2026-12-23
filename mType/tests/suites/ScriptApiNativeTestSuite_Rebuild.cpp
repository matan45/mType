#include "ScriptApiNativeTestSuite.hpp"

#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

// A host that rebuilds from source: one interpreter compiles one program
// after another, and the AST of each is freed after its compile.
namespace tests::testSuite
{
    using services::ScriptInterpreter;

    namespace
    {
        const std::string kFirst = "mType/tests/testFiles/scriptapi/rebuildSourceFirst.mt";
        const std::string kSecond = "mType/tests/testFiles/scriptapi/rebuildSourceSecond.mt";
        const std::string kGetClass = "mType/tests/testFiles/scriptapi/rebuildGetClass.mt";

        void requireText(const std::string& expected, const std::string& actual, const std::string& what)
        {
            if (actual != expected)
            {
                throw std::runtime_error(what + ": expected '" + expected + "', got '" + actual + "'");
            }
        }

        std::string outputOf(ScriptInterpreter& interp, const std::string& script)
        {
            std::ostringstream output;
            std::streambuf* previous = std::cout.rdbuf(output.rdbuf());
            try
            {
                interp.runScript(script);
            }
            catch (...)
            {
                std::cout.rdbuf(previous);
                throw;
            }
            std::cout.rdbuf(previous);
            return output.str();
        }

        std::string describe(ScriptInterpreter& interp)
        {
            return std::string(value::asStringView(interp.callFunction("describe")));
        }

        // The names of the first build used to stay declared, with pointers
        // into its freed AST: "Duplicate class declaration: 'Square'".
        void checkRunsAgain(ScriptInterpreter& interp)
        {
            requireText("first build 1\n", outputOf(interp, kFirst), "first build");
            interp.resetForRebuild();
            requireText("second build Square 6\n", outputOf(interp, kSecond), "second build");
            interp.resetForRebuild();
            requireText("first build 1\n", outputOf(interp, kFirst), "first build again");
        }

        void checkRegistersAgain(ScriptInterpreter& interp)
        {
            interp.parseAndRegisterClasses(kFirst);
            requireText("first build 1", describe(interp), "first build");
            interp.resetForRebuild();
            interp.parseAndRegisterClasses(kSecond);
            requireText("second build Square 6", describe(interp), "second build");
        }

        void checkGetClassAgain(ScriptInterpreter& interp)
        {
            requireText("Probe\n", outputOf(interp, kGetClass), "first build");
            interp.resetForRebuild();
            requireText("Probe\n", outputOf(interp, kGetClass), "second build");
            interp.resetForRebuild();
            requireText("second build Square 6\n", outputOf(interp, kSecond), "without getClass()");
        }

        // Without a rebuild the first script's classes stay: the error names
        // where, from a location kept apart from the freed AST.
        void checkNoRebuild(ScriptInterpreter& interp)
        {
            outputOf(interp, kFirst);
            std::string error;
            try
            {
                outputOf(interp, kSecond);
            }
            catch (const std::exception& e)
            {
                error = e.what();
            }
            if (error.find("Duplicate interface declaration: 'Shape'") == std::string::npos ||
                error.find("rebuildSourceFirst.mt:2:") == std::string::npos)
            {
                throw std::runtime_error("expected the first Shape's file and line, got: " + error);
            }
        }
    }

    void ScriptApiNativeTestSuite::setupRebuildTests()
    {
        addInterpreterCallbackTest("MYT-718 runScript again after resetForRebuild", "", checkRunsAgain);
        addInterpreterCallbackTest("MYT-718 parseAndRegisterClasses again after resetForRebuild", "",
                                   checkRegistersAgain);
        addInterpreterCallbackTest("MYT-718 getClass() again after resetForRebuild", "", checkGetClassAgain);
        addInterpreterCallbackTest("MYT-718 a second script without resetForRebuild names the first declaration",
                                   "", checkNoRebuild);
    }
}
