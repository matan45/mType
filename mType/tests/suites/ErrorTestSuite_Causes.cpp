#include "ErrorTestSuite.hpp"

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "../testFramework/ParityRun.hpp"

// Follow-up of MYT-698: the report of an exception that nothing catches has a
// line for each exception that caused it, after the calls. Both tiers.
namespace tests::testSuite
{
    using namespace testFramework;

    namespace
    {
        // A line of a stack trace, as the report shows it.
        std::string shown(const std::string& line) { return "       " + line + "\n"; }

        std::string shown(const std::vector<std::string>& lines)
        {
            std::string text;
            for (const auto& line : lines) text += shown(line);
            return text;
        }
    }

    void ErrorTestSuite::setupCauseTests()
    {
        // The report of `name` ends with `lines`; `place` stands for its file.
        const auto add = [this](const std::string& title, const std::string& name, std::vector<std::string> lines) {
            const std::string script = tracePath + name;
            for (auto& line : lines)
            {
                if (const auto at = line.find('@'); at != std::string::npos) line.replace(at, 1, script);
            }
            addInterpreterCallbackTest("MYT-698 Causes Of An Uncaught Exception: " + title, "",
                                       [script, lines](services::ScriptInterpreter&) {
                                           requireReport(script, {shown(lines) + "\n"});
                                       });
        };
        add("one", "causeOne.mt",
            {"  at Store::save/int (@:17:13)", "  at __script_main__ (@)",
             "  caused by IllegalStateException: disk full at 7 (thrown at @:7:43)"});
        add("a chain, one without a message and one nobody threw", "causeChain.mt",
            {"  at start (@:19:8)", "  at __script_main__ (@)",
             "  caused by RuntimeException: no data (thrown at @:13:43)",
             "  caused by SilentException (thrown at @:11:25)",
             "  caused by Exception: cable pulled"});
        add("a circle", "causeCircle.mt",
            {"  at __script_main__ (@)", "  caused by Exception: second", "  caused by Exception: first",
             "  caused by Exception: second (again)"});
        add("a long chain", "causeMany.mt",
            {"  caused by Exception: step 11", "  ... 10 more", "  caused by Exception: step 0"});
        add("a field of a class of its own", "causeOwnField.mt", {"  at __script_main__ (@)"});
        add("of an InvocationTargetException", "causeInvoke.mt",
            {"  at Job::run (@:16:5)", "  at __script_main__ (@)",
             "  caused by RuntimeException: job failed (thrown at @:11:9)", "  caused by Exception: no input"});
        add("of a rejection nobody awaits", "causeUnhandled.mt",
            {"  at save/int (@:17:8)", "  nothing awaited the promise this rejected",
             "  caused by IllegalStateException: no line for 3 (thrown at @:7:5)"});
    }
}
