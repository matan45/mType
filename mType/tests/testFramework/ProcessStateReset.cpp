#include "ProcessStateReset.hpp"
#include "../../gc/GC.hpp"
#include "../../json/JsonNatives.hpp"
#include "../../reflection/ReflectionNatives.hpp"
#include "../../util/StandardLibraryLocations.hpp"
#include <filesystem>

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

        // MYT-718: the release layout, the library beside the program, whatever
        // this machine's MTYPE_LIB or build folder holds.
        util::StandardLibraryLocations locations;
        locations.besideExecutable = std::filesystem::absolute("mType/tests/testFiles/lib").string();
        util::StandardLibraryLocations::replaceForTests(std::move(locations));
    }
}
