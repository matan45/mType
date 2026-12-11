#include "ProcessStateReset.hpp"
#include "../../gc/GC.hpp"
#include "../../json/JsonNatives.hpp"
#include "../../reflection/ReflectionNatives.hpp"

namespace tests::testFramework
{
    namespace
    {
        // Each interpreter's VirtualMachine is a GC root owner for as long
        // as it lives (MYT-613).
        bool anInterpreterIsAlive()
        {
            const auto* coordinator = gc::GC::get();
            return coordinator != nullptr && coordinator->rootCollectorCount() > 0;
        }
    }

    void resetProcessStateBetweenTests()
    {
        if (!anInterpreterIsAlive())
        {
            reflection::ReflectionNatives::cleanup();
        }
        json::JsonNatives::cleanup();
        gc::GC::reset();
    }
}
