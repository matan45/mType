#include "ErrorTestSuite.hpp"

#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

#include "../../diagnostics/ExceptionConverter.hpp"
#include "../../services/ScriptInterpreter.hpp"

// MYT-743: what an error that ends the run is reported with.
namespace tests::testSuite
{
    using namespace testFramework;

    namespace
    {
        void require(bool condition, const std::string& message)
        {
            if (!condition) throw std::runtime_error(message);
        }

        diagnostics::Diagnostic reportOf(services::ScriptInterpreter& interp, const std::string& script)
        {
            try
            {
                interp.runScript(script);
            }
            catch (const std::exception& e)
            {
                return diagnostics::fromException(e);
            }
            throw std::runtime_error(script + " should fail");
        }

        // `trace` has one entry per call, the innermost first.
        void requireReport(const diagnostics::Diagnostic& report, const std::string& code, const std::string& message,
                           int line, const std::vector<std::string>& trace)
        {
            require(report.code && std::string(report.code->id) == code, "the code should be " + code);
            require(report.message == message, "expected '" + message + "', got '" + report.message + "'");
            require(report.primarySpan.start.getLine() == line,
                    "the error should be on line " + std::to_string(line));
            require(report.stackTrace.size() == trace.size(),
                    "expected " + std::to_string(trace.size()) + " calls, got " +
                        std::to_string(report.stackTrace.size()));
            for (size_t i = 0; i < trace.size(); ++i)
                require(report.stackTrace[i].find(trace[i]) != std::string::npos,
                        "expected '" + trace[i] + "', got '" + report.stackTrace[i] + "'");
        }
    }

    void ErrorTestSuite::setupTraceTests()
    {
        addOutputVerificationTest("MYT-743 Stack Trace Of Every Kind Of Call", passPath + "myt743StackTraceCalls_pass.mt");
        addMtcRoundTripTest("MYT-743 Stack Trace Of Every Kind Of Call (.mtc)", passPath + "myt743StackTraceCalls_pass.mt");
        addOutputVerificationTest("MYT-743 Stack Trace Of An Error The Run Time Raises", passPath + "myt743RaisedErrorTrace_pass.mt");
        addMtcRoundTripTest("MYT-743 Stack Trace Of An Error The Run Time Raises (.mtc)",
                            passPath + "myt743RaisedErrorTrace_pass.mt");

        addTestFromFile("MYT-743 Operator Error Names Its Place", errorPath + "myt743OperatorErrorPlace.mt",
                        TestType::ERROR_EXPECTED, "myt743OperatorErrorPlace.mt:3:14: Runtime error: GE requires numeric operands");
        addTestFromFile("MYT-743 Uncaught Exception Of A Subclass Keeps Its Message",
                        errorPath + "myt743UncaughtSubclassMessage.mt", TestType::ERROR_EXPECTED,
                        "StockException: only 3 left");

        addInterpreterCallbackTest("MYT-743 Report Of An Operator Error", "", [](services::ScriptInterpreter& interp) {
            requireReport(reportOf(interp, errorPath + "myt743OperatorErrorPlace.mt"), "MT-E5005",
                          "GE requires numeric operands", 3,
                          {"compare/string,string (" + errorPath + "myt743OperatorErrorPlace.mt:6:24)", "__script_main__ ("});
        });
        addInterpreterCallbackTest("MYT-743 Report Of An Uncaught Exception", "", [](services::ScriptInterpreter& interp) {
            requireReport(reportOf(interp, errorPath + "myt743UncaughtSubclassMessage.mt"), "MT-E5003",
                          "uncaught exception of type 'StockException': only 3 left", 9,
                          {"take/int (" + errorPath + "myt743UncaughtSubclassMessage.mt:11:8)", "__script_main__ ("});
        });
        addInterpreterCallbackTest("MYT-743 Report Of An Exception That Await Passes On", "", [](services::ScriptInterpreter& interp) {
            const std::string script = errorPath + "myt743UncaughtAfterAwait.mt";
            requireReport(reportOf(interp, script), "MT-E5003", "uncaught exception of type 'Exception': no item 7", 7,
                          {"load/int (" + script + ":11:29)", "first (" + script + ":14:14)", "__script_main__ (",
                           "  awaited at " + script + ":14:1"});
        });
        addInterpreterCallbackTest("MYT-743 Report Of An Exception Thrown After A Suspension", "", [](services::ScriptInterpreter& interp) {
            const std::string script = errorPath + "myt743UncaughtAfterSuspension.mt";
            requireReport(reportOf(interp, script), "MT-E5003", "uncaught exception of type 'Exception': too late for 3", 8,
                          {"late/int (" + script + ":10:14)", "__script_main__ (", "  awaited at " + script + ":10:1"});
        });
        addInterpreterCallbackTest("MYT-738 Report Of An Exception That Finally Blocks Let Wait", "",
                                   [](services::ScriptInterpreter& interp) {
            const std::string script = errorPath + "myt738UncaughtThroughFinally.mt";
            requireReport(reportOf(interp, script), "MT-E5003",
                          "uncaught exception of type 'RuntimeException': no rounds", 6,
                          {"check/int (" + script + ":11:", "run/int (" + script + ":18:", "__script_main__ ("});
        });
    }
}
