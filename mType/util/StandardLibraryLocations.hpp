#pragma once

#include <optional>
#include <string>

namespace util
{
    /**
     * @brief MYT-718: the machine-wide places a standard library may be in
     *
     * Read only when a program needs a library it did not import, so a program
     * that never does is not affected by them.
     */
    struct StandardLibraryLocations
    {
        static constexpr const char* ENVIRONMENT_VARIABLE = "MTYPE_LIB";

        std::optional<std::string> environment;       // MTYPE_LIB, when set
        std::optional<std::string> besideExecutable;  // <folder of the executable>/lib

        /// The replacement when one is set, else the process's own.
        static StandardLibraryLocations current();

        /// Tests: the locations current() answers from now on, so that neither
        /// the developer's MTYPE_LIB nor the build folder changes a result.
        /// nullopt goes back to the process's own.
        static void replaceForTests(std::optional<StandardLibraryLocations> locations);
    };

    // Replaces the locations for one scope, then puts back what was there.
    class ScopedStandardLibraryLocations
    {
    public:
        explicit ScopedStandardLibraryLocations(StandardLibraryLocations locations);
        ~ScopedStandardLibraryLocations();

        ScopedStandardLibraryLocations(const ScopedStandardLibraryLocations&) = delete;
        ScopedStandardLibraryLocations& operator=(const ScopedStandardLibraryLocations&) = delete;

    private:
        std::optional<StandardLibraryLocations> previous;
    };
}
