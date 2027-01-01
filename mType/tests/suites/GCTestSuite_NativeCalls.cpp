#include "GCTestSuite.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "../../environment/Environment.hpp"
#include "../../gc/GC.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-400: the loop that runs a call from native code collects garbage as the
// loop of the script's own code does. It did not: a host that only calls
// methods, and all that runs behind Method.invoke, kept every cycle.
namespace tests::testSuite
{
    using namespace testFramework;
    using services::ScriptInterpreter;

    namespace
    {
        constexpr int64_t PAIRS = 20000;

        void require(bool condition, const std::string& message)
        {
            if (!condition) throw std::runtime_error(message);
        }

        // 1000 suspects are enough for a collection while each of them frees
        // something, so it has to run many times for so many pairs.
        void requireCollections(const std::string& what, const std::function<void()>& churn)
        {
            require(gc::GC::forceCollect(), "the collection should have run");
            const size_t before = gc::GC::getStats()->totalCollections.load();
            const size_t collectedBefore = gc::GC::getStats()->objectsCollected.load();
            churn();
            const size_t ran = gc::GC::getStats()->totalCollections.load() - before;
            const size_t collected = gc::GC::getStats()->objectsCollected.load() - collectedBefore;
            require(ran >= 10, what + ": " + std::to_string(ran) + " collections for " + std::to_string(2 * PAIRS) + " objects");
            require(collected >= 2 * PAIRS * 9 / 10, what + ": only " + std::to_string(collected) + " objects were collected");
        }

        void requireTrue(ScriptInterpreter& interp, const std::string& function, const std::vector<value::Value>& args)
        {
            require(value::asBool(interp.callFunction(function, args)), function + " lost a reference of its object");
        }

        void checkLongCall(ScriptInterpreter& interp)
        {
            requireCollections("a call of the host", [&] { interp.callFunction("churn", {value::Value(PAIRS)}); });
        }

        // None of them is as long as the time between two collections.
        void checkShortCalls(ScriptInterpreter& interp)
        {
            requireCollections("short calls of the host", [&] {
                for (int64_t i = 0; i < PAIRS; ++i) interp.callFunction("dropPair", {});
            });
        }

        void checkInvoke(ScriptInterpreter& interp)
        {
            requireCollections("Method.invoke", [&] { interp.callFunction("churnByInvoke", {value::Value(PAIRS)}); });
        }

        // The most objects the collector knew of during `frames` calls.
        size_t peakOfFrames(ScriptInterpreter& interp, const value::Value& game, int frames)
        {
            size_t peak = 0;
            for (int i = 0; i < frames; ++i)
            {
                interp.callMethod(game, "onUpdate", {});
                peak = std::max(peak, gc::GCTracker::getInstance().getTotalTrackedObjects());
            }
            return peak;
        }

        // 10000 frames that make 220000 objects, all of them in cycles.
        void checkFrames(ScriptInterpreter& interp)
        {
            const value::Value game = interp.createObject("Game", {});
            peakOfFrames(interp, game, 2000);  // the JIT compiles what is hot
            const size_t early = peakOfFrames(interp, game, 2000);
            peakOfFrames(interp, game, 4000);
            const size_t late = peakOfFrames(interp, game, 2000);
            require(late * 100 <= early * 105, "the tracked objects grew from " + std::to_string(early) + " to " +
                                                   std::to_string(late) + " while the host called frames");
            require(value::asBool(interp.callMethod(game, "isIntact", {value::Value(int64_t{10000})})),
                    "the game lost an object it uses");
        }

        // A cycle that only a C++ variable holds while a collection runs.
        void checkObjectOfTheHost(ScriptInterpreter& interp)
        {
            const value::Value held = interp.callFunction("makePair", {value::Value(int64_t{3})});
            requireCollections("a call of the host that holds an object",
                               [&] { interp.callFunction("churn", {value::Value(PAIRS)}); });
            requireTrue(interp, "isWhole", {held});
        }

        value::Value churnAround(void*, environment::NativeContext& ctx, std::span<const value::Value> args)
        {
            const value::Value held = args[0];
            ctx.vm->executeFunction("churn", {value::Value(PAIRS)});
            return held;
        }

        void checkArguments(ScriptInterpreter& interp)
        {
            interp.getEnvironment()->getNativeRegistry()->registerNativeFunction("__native__test_churnAround",
                                                                                {nullptr, churnAround});
            requireCollections("a native that churns", [&] { requireTrue(interp, "keptByNative", {}); });
            requireTrue(interp, "keptByInvoke", {});
        }
    }

    void GCTestSuite::addNativeCallTests()
    {
        const std::pair<const char*, void (*)(ScriptInterpreter&)> checks[] = {
            {"A Long Call", checkLongCall},
            {"Many Short Calls", checkShortCalls},
            {"10000 Frames Of A Host", checkFrames},
            {"Method.invoke", checkInvoke},
            {"An Object Only The Host Holds", checkObjectOfTheHost},
            {"The Arguments Of A Native And Of Method.invoke", checkArguments},
        };
        for (const auto& [name, check] : checks)
        {
            addInterpreterCallbackTest(std::string("MYT-400 Collections In Calls From Native Code: ") + name,
                                       passPath + "churnInNativeCalls.mt", check);
        }
        addOutputVerificationTest("MYT-400 Collections In Callbacks Keep What Is In Use",
                                  passPath + "collectionsInCallbacks.mt");
    }
}
