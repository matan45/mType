#pragma once
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "InterfaceDefinition.hpp"

namespace environment { class Environment; }

namespace runtimeTypes::klass
{
    /**
     * An interface that another one extends, directly or not, with its type
     * parameters as that one binds them: `Source<Apple>` for
     * `interface Apples extends Source<Apple>`.
     */
    struct InterfaceAncestor
    {
        using Bindings = std::unordered_map<std::string, std::string>;

        std::string type;
        std::shared_ptr<InterfaceDefinition> definition;
        Bindings bindings;  // empty for a raw `extends Source`

        // Each one once per type, the nearest first.
        static std::vector<InterfaceAncestor> of(const environment::Environment& environment,
                                                 const std::string& interfaceName);

        // The same for the interfaces of a clause, `implements` or `extends`, these included.
        static std::vector<InterfaceAncestor> ofClause(const environment::Environment& environment,
                                                       std::vector<std::string> clause);
    };
}
