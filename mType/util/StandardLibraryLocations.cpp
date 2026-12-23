#include "StandardLibraryLocations.hpp"
#include "ExecutablePath.hpp"

#include <cstdlib>
#include <utility>

namespace util
{
    namespace
    {
        std::optional<StandardLibraryLocations>& replacement()
        {
            static std::optional<StandardLibraryLocations> locations;
            return locations;
        }
    }

    StandardLibraryLocations StandardLibraryLocations::current()
    {
        if (replacement())
        {
            return *replacement();
        }
        StandardLibraryLocations locations;
        const char* variable = std::getenv(ENVIRONMENT_VARIABLE);
        if (variable && *variable)
        {
            locations.environment = variable;
        }
        if (const auto executable = executablePath())
        {
            locations.besideExecutable = (executable->parent_path() / "lib").string();
        }
        return locations;
    }

    void StandardLibraryLocations::replaceForTests(std::optional<StandardLibraryLocations> locations)
    {
        replacement() = std::move(locations);
    }

    ScopedStandardLibraryLocations::ScopedStandardLibraryLocations(StandardLibraryLocations locations)
        : previous(replacement())
    {
        replacement() = std::move(locations);
    }

    ScopedStandardLibraryLocations::~ScopedStandardLibraryLocations()
    {
        replacement() = std::move(previous);
    }
}
