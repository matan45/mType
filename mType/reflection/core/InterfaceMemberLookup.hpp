#pragma once

#include <memory>
#include <vector>
#include "../../environment/registry/InterfaceDefinition.hpp"
#include "../../environment/registry/MethodDefinition.hpp"

namespace environment
{
    class Environment;
}

namespace reflection
{
    /**
     * @brief MYT-544: what an interface mirror lists
     *
     * An interface has method signatures, not MethodDefinitions; reflection
     * shows each as an abstract, public instance method (a leading `this`
     * parameter, as a class's instance method has) with the signature's
     * declared types, nullability and type parameters. Invoking one through a
     * Method mirror dispatches on the receiver by name, as a call through the
     * interface does.
     *
     * Stateless; the ReflectionContext keeps the built methods in the
     * interface's record so each has one identity.
     */
    class InterfaceMemberLookup
    {
    public:
        using InterfacePtr = std::shared_ptr<runtimeTypes::klass::InterfaceDefinition>;

        /// One abstract public method per signature, in declaration order.
        static std::vector<std::shared_ptr<runtimeTypes::klass::MethodDefinition>> abstractMethods(
            const runtimeTypes::klass::InterfaceDefinition& iface);

        /// The interfaces `iface` extends, transitively: nearest first
        /// (breadth first), each once; an unknown name is skipped.
        static std::vector<InterfacePtr> superInterfaces(const runtimeTypes::klass::InterfaceDefinition& iface,
                                                         const environment::Environment& env);
    };
}
