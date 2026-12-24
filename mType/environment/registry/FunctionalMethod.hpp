#pragma once
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include "InterfaceDefinition.hpp"

namespace environment { class Environment; }

namespace runtimeTypes::klass
{
    /**
     * MYT-744: the method a lambda implements for an interface: the only one
     * among its own and its inherited methods. One that is declared again, or
     * inherited twice with the same types, counts once. Object's methods, which every value has, do not count
     * beside another one (as in Java); an interface whose only method is e.g.
     * `toString(): string` is functional.
     */
    struct FunctionalMethod
    {
        const MethodSignature* signature;
        // An inherited method is written with the type parameters of the
        // interface that declares it: what this interface makes of them.
        bool isInherited;
        std::unordered_map<std::string, std::string> bindings;

        // The same with `arguments` for the type parameters of this interface.
        std::unordered_map<std::string, std::string> bindingsFor(
            const std::unordered_map<std::string, std::string>& arguments) const;

        // None when the interface has no method, or several.
        static std::optional<FunctionalMethod> of(const environment::Environment& environment,
                                                  const InterfaceDefinition& interfaceDef);

        // Own methods first, then inherited ones.
        static std::vector<FunctionalMethod> methodsOf(const environment::Environment& environment,
                                                       const InterfaceDefinition& interfaceDef);

        // Whether `method`, which the interface has or inherits, is only one
        // of Object's declared again: a lambda answers it as every value does.
        static bool redeclaresObjectMethod(const environment::Environment& environment,
                                           const InterfaceDefinition& interfaceDef, const MethodSignature& method);
    };
}
