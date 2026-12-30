#include "IntegrationTestSuite.hpp"
#include <cstddef>
#include <stdexcept>
#include <string>
#include "../../services/ScriptInterpreter.hpp"
#include "../../vm/jit/JitCodeCache.hpp"
#include "../../vm/jit/JitCompiler.hpp"
#include "../../vm/jit/LoopProfiler.hpp"
#include "../../vm/jit/OSRManager.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-646: a JIT-compiled top-level function that called a void top-level
// function crashed the process. Every call leaves one value in the bytecode
// (a void body ends PUSH_NULL; RETURN_VALUE, and a call statement is followed
// by POP), but the JIT's plain-call emitters pushed nothing for a void callee,
// so the POP took the stack model to -1 and the next push wrote outside it.
namespace tests::testSuite
{
    using namespace testFramework;

    namespace
    {
        void require(bool cond, const std::string& msg)
        {
            if (!cond) throw std::runtime_error(msg);
        }

        // The fix must keep these shapes compiled. checkOpStackFloor turns a
        // future stack-model imbalance into a bailout, and the output tests
        // would still pass then; this test would not.
        void checkVoidCallersCompile(services::ScriptInterpreter& interp, const std::string& script)
        {
            interp.runScript(script);
            const auto vm = interp.getVM();
            if (!vm->isJitEnabled())
                return;  // the --no-jit pass: running the script is the check

            const auto* cache = vm->getJitCodeCache();
            require(cache != nullptr, "the JIT is on but there is no code cache");
            for (const char* name : {"voidCaller/int", "voidCallee/int", "descendPure/int"})
                require(cache->contains(vm->getProgram()->id(), name), std::string(name) + " should be JIT-compiled");
            require(vm->getJitCompiler()->getSelfDirectCalls() >= 1,
                    "descendPure's void self call should compile to a self direct call");

            std::size_t compiledLoops = 0;
            std::size_t failedLoops = 0;
            for (const auto& [id, profile] : vm->getOSRManager()->getLoopProfiler().getProfiles())
            {
                if (profile.osrCompiled) ++compiledLoops;
                if (profile.osrFailed) ++failedLoops;
            }
            require(compiledLoops >= 1, "loopWithVoidCall's loop should compile by OSR");
            require(failedLoops == 0, "no loop should fail to compile by OSR, failed: " + std::to_string(failedLoops));
        }
    }

    void IntegrationTestSuite::setupMyt646Tests()
    {
        // === MYT-646: the ticket's table, one case per function pair ===
        addOutputVerificationTest("MYT-646 JIT void call from a function",
                                  passPath + "myt646VoidCallFromFunction.mt");
        // === MYT-646: void self recursion (boxed, self direct call, fallback) ===
        addOutputVerificationTest("MYT-646 JIT void self recursion",
                                  passPath + "myt646VoidSelfRecursion.mt");
        // === MYT-646: OSR loops that call a void function ===
        addOutputVerificationTest("MYT-646 JIT void call in an OSR loop",
                                  passPath + "myt646VoidCallOsrLoop.mt");
        // === MYT-646: boxed frames and a throwing void callee ===
        addOutputVerificationTest("MYT-646 JIT void call from a boxed frame",
                                  passPath + "myt646VoidCallBoxedFrame.mt");
        // === MYT-646: the void callers really compile ===
        addOutputVerificationTest("MYT-646 JIT void callers output",
                                  passPath + "myt646JitCompilesVoidCallers.mt");
        addInterpreterCallbackTest("MYT-646 JIT void callers stay compiled", "",
            [](services::ScriptInterpreter& interp)
            {
                checkVoidCallersCompile(interp, passPath + "myt646JitCompilesVoidCallers.mt");
            });
    }
}
