#include "InterfaceRegistry.hpp"
#include "../../constants/SecurityConstants.hpp"
#include <cstddef>
#include <unordered_set>
#include <utility>

namespace runtimeTypes::klass
{
    void InterfaceRegistry::registerInterface(const std::string& name, std::shared_ptr<InterfaceDefinition> interface)
    {
        interfaces[name] = std::move(interface);
    }

    std::shared_ptr<InterfaceDefinition> InterfaceRegistry::findInterface(const std::string& name) const
    {
        // First try direct lookup (for non-generic interfaces)
        auto it = interfaces.find(name);
        if (it != interfaces.end())
        {
            return it->second;
        }

        // If not found and name contains generic parameters, try base name lookup
        if (name.find('<') != std::string::npos)
        {
            auto baseIt = interfaces.find(extractBaseTypeName(name));
            if (baseIt != interfaces.end())
            {
                return baseIt->second;
            }
        }

        return nullptr;
    }

    bool InterfaceRegistry::hasInterface(const std::string& name) const
    {
        return findInterface(name) != nullptr;
    }

    const std::unordered_map<std::string, std::shared_ptr<InterfaceDefinition>>& InterfaceRegistry::
    getAllInterfaces() const
    {
        return interfaces;
    }

    void InterfaceRegistry::clear()
    {
        interfaces.clear();
    }

    bool InterfaceRegistry::removeInterface(const std::string& name)
    {
        return interfaces.erase(name) > 0;
    }

    size_t InterfaceRegistry::count() const
    {
        return interfaces.size();
    }

    std::vector<std::string> InterfaceRegistry::findUnusedInterfaces() const
    {
        std::vector<std::string> unused;
        for (const auto& [name, interfaceDef] : interfaces)
        {
            // Simple heuristic: if use_count is 1, only registry holds it
            if (interfaceDef.use_count() == 1)
            {
                unused.push_back(name);
            }
        }
        return unused;
    }

    size_t InterfaceRegistry::cleanupUnusedInterfaces()
    {
        return removeInterfacesIf([](const std::string&, const std::shared_ptr<InterfaceDefinition>& def)
        {
            return def.use_count() == 1; // Only registry references it
        });
    }

    bool InterfaceRegistry::isInheritanceTooDeep(const std::string& interfaceName) const
    {
        // Level by level, an interface at every level it is reached on: the
        // last level is the end of the longest path.
        std::unordered_set<std::string> level{extractBaseTypeName(interfaceName)};
        for (size_t depth = 0; !level.empty(); ++depth)
        {
            if (depth > constants::security::MAX_INHERITANCE_DEPTH) return true;
            std::unordered_set<std::string> above;
            for (const auto& name : level)
            {
                const auto definition = findInterface(name);
                if (!definition) continue;
                for (const auto& extended : definition->getExtendedInterfaces())
                {
                    above.insert(extractBaseTypeName(extended));
                }
            }
            level.swap(above);
        }
        return false;
    }

    std::string InterfaceRegistry::extractBaseTypeName(const std::string& typeName)
    {
        // Extract base type name from generic instantiation (e.g., "Predicate<Person>" -> "Predicate")
        return typeName.substr(0, typeName.find('<'));
    }
}
