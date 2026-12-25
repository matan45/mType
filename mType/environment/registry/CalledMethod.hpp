#pragma once

#include <string>
#include <vector>
#include "../../ast/GenericTypeParameter.hpp"

namespace environment { class Environment; }

namespace runtimeTypes::klass
{
    /**
     * MYT-750: the method a compiled call names, "Shelf::take/Bag<T>": the class
     * or interface that declares it, and its parameter types as declared there.
     */
    struct CalledMethod
    {
        std::string declaringType;  // empty for a name without one
        std::string name;
        std::string signature;      // without spaces

        explicit CalledMethod(const std::string& callName);

        // Whether these are the types of the call. A `?` does not count.
        bool spells(const std::string& declared) const;

        // The same but for the names of `typeParameters`: a library may have been
        // compiled with another text of the class ("Labelled<E>", MYT-718).
        bool renames(const std::string& declared, const std::vector<ast::GenericTypeParameter>& typeParameters,
                     const environment::Environment& environment) const;
    };
}
