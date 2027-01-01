#include "GCTestSuite.hpp"
#include "CollectorCounts.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/jit/JitCodeCache.hpp"
#include "../../vm/jit/JitProfiler.hpp"
#include "../../vm/jit/LoopProfiler.hpp"
#include "../../vm/jit/OSRManager.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// Follow-up of MYT-694: whoever makes an object, the collector has to know it.
namespace tests::testSuite
{
    using namespace testFramework;
    using services::ScriptInterpreter;

    namespace
    {
        constexpr int64_t PAIRS = 100;
        constexpr uint32_t NEVER = std::numeric_limits<uint32_t>::max();

        struct Cycles
        {
            std::string name;
            std::string function;  // makes PAIRS cycles of two objects
            std::string compiled;  // the function that has to be compiled, or empty: its loop has to be
            int64_t dropped = 0;   // other objects it makes
        };

        const std::vector<Cycles> kCycles = {
            {"A Compiled Function, Plain Constructor", "plainCalls", "plainPair/int"},
            {"A Compiled Function, Constructor With A Body", "builtCalls", "builtPair/int"},
            {"A Compiled Loop, Plain Constructor", "plainLoop", ""},
            {"A Compiled Loop, Constructor With A Body", "builtLoop", ""},
            {"An Object In The Place Of A Dead One", "reusedCalls", "reusedPair/int", PAIRS},
        };

        void requireCompiled(vm::runtime::VirtualMachine& vm, const Cycles& cycles)
        {
            if (!cycles.compiled.empty())
            {
                if (!vm.getJitCodeCache()->contains(vm.getProgram()->id(), cycles.compiled))
                    throw std::runtime_error(cycles.compiled + " should be compiled");
                return;
            }
            const auto& loops = vm.getOSRManager()->getLoopProfiler().getProfiles();
            if (std::none_of(loops.begin(), loops.end(), [](const auto& loop) { return loop.second.osrCompiled; }))
                throw std::runtime_error("the loop of " + cycles.function + " should be compiled");
        }

        void checkCycles(ScriptInterpreter& interp, const Cycles& cycles)
        {
            auto& vm = *interp.getVM();
            const bool inFunction = !cycles.compiled.empty();
            if (vm.isJitEnabled())
            {
                vm.getJitProfiler()->setHotThreshold(inFunction ? 2 : NEVER);
                vm.getOSRManager()->getLoopProfiler().setOsrThreshold(inFunction ? NEVER : 3);
            }
            const CollectorCounts counts;
            const auto sum = value::asInt(interp.callFunction(cycles.function, {value::Value(PAIRS)}));
            requireCount(sum, PAIRS * (PAIRS - 1) / 2, "the sum");
            if (vm.isJitEnabled()) requireCompiled(vm, cycles);
            counts.requireMade(2 * PAIRS + cycles.dropped);
            counts.requireCollected(2 * PAIRS);
        }

        // The host's objects come from the function compiled code calls.
        void checkObjectsOfTheHost(ScriptInterpreter& interp)
        {
            const CollectorCounts counts;
            {
                const auto first = interp.createObject("Plain", {value::Value(int64_t{1})});
                const auto second = interp.createObject("Plain", {value::Value(int64_t{2})});
                counts.requireMade(2);
                interp.callFunction("link", {first, second});
                counts.requireCollected(0);
                // Only a store into a field makes an object a suspect again.
                interp.callFunction("link", {first, second});
            }
            counts.requireCollected(2);
            interp.createObject("Built", {value::Value(int64_t{3})});
            counts.requireMade(3);
        }
    }

    void GCTestSuite::addCompiledCodeTests()
    {
        const std::string program = passPath + "cyclesOfCompiledCode.mt";
        for (const auto& cycles : kCycles)
        {
            addInterpreterCallbackTest("Cycles Of " + cycles.name, program,
                                       [cycles](ScriptInterpreter& interp) { checkCycles(interp, cycles); });
        }
        addInterpreterCallbackTest("Cycles Of Objects The Host Makes", program, checkObjectsOfTheHost);
    }
}
