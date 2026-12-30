#pragma once

#include <optional>
#include <string>
#include "DefinitionOrigin.hpp"

namespace environment { class Environment; }

namespace environment::registry
{
    /**
     * MYT-718: a program and a linked library, or two libraries, that declare
     * one class or interface name differently. The environment has one definition per name,
     * so the other's code would run on it: fields missing, static fields
     * shared, static methods not found. One rule for every way they meet: the
     * program compiled against the library (--build), and either loaded after
     * the other (an exe, a .mtc, Library.load); a library linked or loaded
     * beside another one.
     *
     * The same declaration in both is no clash: a library repeats the types of
     * the standard library it was built with. Taken for the same are types of
     * one shape; classes only when declared in files of one name (as far as
     * the files are known).
     */
    class TypeDeclarationClash
    {
    public:
        using Origin = runtimeTypes::klass::DefinitionOrigin;

        // The error for class `name` declared by `candidate` when the class
        // registered under the name is another one, nullopt when there is none
        // or it is the same.
        static std::optional<std::string> ofClass(const Environment& environment, const std::string& name,
                                                  const Origin& candidate);
        static std::optional<std::string> ofInterface(const Environment& environment, const std::string& name,
                                                      const Origin& candidate);

        // MYT-737: the origin of the class registered under `name`, when it is
        // `candidate`'s declaration but not its code: one of the two was built
        // with another version of the file. Never for a class whose code is
        // not known on both sides.
        static std::optional<Origin> otherCode(const Environment& environment, const std::string& name,
                                               const Origin& candidate);
    };
}
