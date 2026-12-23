#pragma once

#include <optional>
#include <string>

namespace environment { class Environment; }

namespace environment::registry
{
    /**
     * MYT-718: a class and an interface may not share a name: each use of it
     * would pick one of the two. TypeDeclarations covers what one compiler
     * registers; this covers the definitions loaded from bytecode, which have
     * no declaration node (a .mtcLib's, a .mtc's).
     *
     * Two definitions of the same kind are another matter, because libraries
     * repeat the standard library's types: see TypeDeclarationClash.
     */
    class TypeKindClash
    {
    public:
        enum class Kind { Class, Interface };

        // "class 'S' is already defined as an interface by library 'L'" when
        // `name`, about to be registered as `kind`, is of the other kind;
        // nullopt when it is free or of the same kind.
        static std::optional<std::string> find(const Environment& environment, const std::string& name, Kind kind);

        // The same for a definition of a library only. A program's own earlier
        // definition may be of the other kind when a host reloads the program.
        static std::optional<std::string> withLibrary(const Environment& environment, const std::string& name,
                                                      Kind kind);
    };
}
