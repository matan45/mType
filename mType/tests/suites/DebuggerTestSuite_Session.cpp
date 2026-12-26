#include "DebuggerTestSuite.hpp"

#include "../testFramework/CommandLineProject.hpp"

#include <functional>
#include <string>
#include <utility>
#include <vector>

// MYT-757: a program under `mType --debug` ends when its script ends.
namespace tests::testSuite
{
    namespace
    {
        using namespace testFramework;

        const CommandLineProject::Files FILES = {
            {"good.mt", "print(\"one\");\nprint(\"two\");\n"},
            {"bad.mt", "print(\"one\");\nint[] a = new int[1];\nprint(a[3]);\n"}};

        // VS Code closes the program's input only once the program has ended.
        void checkEndsWithAnOpenInput()
        {
            const CommandLineProject project("debug_end", FILES);
            const std::string output = project.debug("good.mt", "CONTINUE\n");
            requireText(output, "two", "mType --debug");
            requireText(output, "TERMINATED", "mType --debug");
            requireText(output, "ended with 0", "mType --debug");
        }

        void checkReportsAnError()
        {
            const CommandLineProject project("debug_error", FILES);
            const std::string output = project.debug("bad.mt", "CONTINUE\n");
            requireText(output, "one", "mType --debug");
            requireText(output, "bad.mt:3:", "mType --debug");
            requireText(output, "TERMINATED", "mType --debug");
            requireText(output, "ended with 1", "mType --debug");
        }

        // Nobody is left to say CONTINUE.
        void checkRunsOnWithoutADebugger()
        {
            const CommandLineProject project("debug_gone", FILES);
            const std::string output = project.debug("good.mt", "GETSTACKTRACE", CommandLineProject::Input::Closed);
            requireText(output, "STACKTRACE", "mType --debug");
            requireText(output, "two", "mType --debug");
            requireText(output, "ended with 0", "mType --debug");
        }
    }

    void DebuggerTestSuite::setupSessionTests()
    {
        const std::vector<std::pair<std::string, std::function<void()>>> checks = {
            {"session: --debug ends with its script while the input stays open", checkEndsWithAnOpenInput},
            {"session: --debug reports the error of a script and ends", checkReportsAnError},
            {"session: a script runs on when the debugger is gone", checkRunsOnWithoutADebugger},
        };
        for (const auto& [name, check] : checks)
        {
            addCallbackTest(name, "", [check = check](services::ScriptAPI&) { check(); });
        }
    }
}
