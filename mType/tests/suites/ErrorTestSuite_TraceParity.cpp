#include "ErrorTestSuite.hpp"

#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>

#include "../../services/ScriptInterpreter.hpp"
#include "../../vm/runtime/RuntimeFlags.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"
#include "../testFramework/InProcessLibraryConsumer.hpp"
#include "../testFramework/TempTestFiles.hpp"
#include "../testFramework/ParityRun.hpp"

// MYT-743: a stack trace has the same lines and places whether the code was
// interpreted or compiled. The interpreter's text is the expected one; its own
// form is pinned by the .expected files of the pass fixtures.
namespace tests::testSuite
{
    using namespace testFramework;
    using vm::runtime::RuntimeFlags;

    namespace
    {
        // Compiles functions and loops almost at once, so that the callers of
        // compiled code are compiled too.
        class EagerJit
        {
        public:
            EagerJit()
            {
                RuntimeFlags::jitThreshold = 2;
                RuntimeFlags::osrThreshold = 3;
            }
            EagerJit(const EagerJit&) = delete;
            EagerJit& operator=(const EagerJit&) = delete;
            ~EagerJit()
            {
                RuntimeFlags::jitThreshold = functions;
                RuntimeFlags::osrThreshold = loops;
            }

        private:
            const std::uint32_t functions = RuntimeFlags::jitThreshold;
            const std::uint32_t loops = RuntimeFlags::osrThreshold;
        };

        // `run` takes whether the JIT is on, and returns what was printed.
        void requireSameTraces(const auto& run)
        {
            const std::string interpreted = run(false);
            if (interpreted.find("  at ") == std::string::npos) throw std::runtime_error("no trace in: " + interpreted);
            requireIdentical("The compiled run", interpreted, run(true));
            const EagerJit eager;
            requireIdentical("The run with low thresholds", interpreted, run(true));
        }

        void requireSameLibraryTraces(const std::string& projects)
        {
            RemoveOnExit cleanup;
            const std::filesystem::path consumer = projects + "consumer";
            const auto library = installLibrary(projects + "lib/TraceLib.mtproj", consumer, cleanup);
            requireSameTraces([&](bool jitEnabled) {
                services::ScriptInterpreter interp;
                interp.getVM()->setJitEnabled(jitEnabled);
                return runConsumerInProcess(interp, (consumer / "TraceConsumer.mtproj").string(), library, "App", "main",
                                            {value::Value{}});
            });
        }

        void requireLines(const std::string& output, const std::string& lines)
        {
            if (output.find(lines) == std::string::npos) throw std::runtime_error("Expected:\n" + lines + "in:\n" + output);
        }

        // The one trace that differs (docs/limitations.md): a function that
        // calls itself in its `return` runs as a loop when it is compiled.
        void requireOneLinePerLoop(const std::string& script)
        {
            const std::string down = "  at down/int,int (" + script;
            const std::string failing = "  at " + script + ":4:21\n  at fail/int (" + script + ":8:48)\n";
            const std::string started = down + ":13:19)\n";
            std::string repeated;
            for (int call = 0; call < 5; ++call) repeated += down + ":9:30)\n";

            requireLines(runToReport(script, /*jitEnabled=*/false), failing + repeated + started);
            const EagerJit eager;
            requireLines(runToReport(script, /*jitEnabled=*/true), failing + started);
        }
    }

    void ErrorTestSuite::setupTraceParityTests()
    {
        const auto add = [this](const std::string& script) {
            addInterpreterCallbackTest("MYT-743 Same Traces In Compiled Code: " + script.substr(script.rfind('/') + 1), "",
                                       [script](services::ScriptInterpreter&) {
                                           requireSameTraces([&](bool jitEnabled) { return runToReport(script, jitEnabled); });
                                       });
        };
        for (const char* name : {"calls", "inlined", "recursion", "loops", "errors", "interop", "uncaughtDivision",
                                 "uncaughtInLoop", "uncaughtRecursion", "uncaughtArraySize", "uncaughtComparison",
                                 "uncaughtThrow", "uncaughtAwait"})
        {
            add(tracePath + name + ".mt");
        }
        add(passPath + "myt743RaisedErrorTrace_pass.mt");
        add(passPath + "myt743StackTraceCalls_pass.mt");
        addInterpreterCallbackTest("MYT-743 Traces In Compiled Code: a call of itself in return is a loop", "",
                                   [](services::ScriptInterpreter&) { requireOneLinePerLoop(tracePath + "selfTailCall.mt"); });
        addInterpreterCallbackTest("MYT-743 Same Traces In Compiled Code: a program and its library", "",
                                   [](services::ScriptInterpreter&) {
                                       requireSameLibraryTraces(TempTestFiles::copyOf("error/trace/library"));
                                   });
    }
}
