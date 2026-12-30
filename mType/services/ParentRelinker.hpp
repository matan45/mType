#pragma once
#include <string>

namespace environment::registry
{
    class ClassRegistry;
}

namespace services
{
    /**
     * MYT-719: links registered classes to parents that were registered later.
     *
     * The main program is registered before its libraries (it must be
     * loadedPrograms[0]), so a main class that extends a library class finds
     * no parent at that moment; a script's loadLibrary() and a reload after
     * Library.unload come later still. Registering classes ends with relink():
     * every class that records a parent and has none linked is looked up
     * again, and what was computed without the parent (field layout, method
     * lookups) is dropped for it and its descendants.
     */
    class ParentRelinker
    {
    public:
        static void relink(environment::registry::ClassRegistry& registry);

        // The opposite, before the classes of `library` go: the other classes
        // that extend one have no parent again, until the next relink().
        static void unlink(environment::registry::ClassRegistry& registry, const std::string& library);
    };
}
