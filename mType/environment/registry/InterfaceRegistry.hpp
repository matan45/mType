#pragma once

#include "InterfaceDefinition.hpp"
#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace runtimeTypes::klass
{
    class InterfaceRegistry
    {
    private:
        std::unordered_map<std::string, std::shared_ptr<InterfaceDefinition>> interfaces;

    public:
        InterfaceRegistry() = default;
        ~InterfaceRegistry() = default;

        // Interface registration
        void registerInterface(const std::string& name, std::shared_ptr<InterfaceDefinition> interface);

        // Interface lookup with generic type support
        std::shared_ptr<InterfaceDefinition> findInterface(const std::string& name) const;
        
        bool hasInterface(const std::string& name) const;
        
        // Get all registered interfaces
        const std::unordered_map<std::string, std::shared_ptr<InterfaceDefinition>>& getAllInterfaces() const;
        
        // Clear all interfaces (useful for testing)
        void clear();
        

        // Remove specific interface
        bool removeInterface(const std::string& name);

        // Remove interfaces by predicate (for selective cleanup)
        template <typename Predicate>
        size_t removeInterfacesIf(Predicate pred)
        {
            return std::erase_if(interfaces, [&pred](const auto& entry) { return pred(entry.first, entry.second); });
        }

        // Get interface count
        size_t count() const;
        
        // Memory management: Check for unused interfaces
        std::vector<std::string> findUnusedInterfaces() const;
        
        // Cleanup unused interfaces (those only referenced by registry)
        size_t cleanupUnusedInterfaces();

        // More levels of interfaces above it (its longest path of `extends`)
        // than constants::security::MAX_INHERITANCE_DEPTH.
        bool isInheritanceTooDeep(const std::string& interfaceName) const;

    private:
        // Generic type helper method
        static std::string extractBaseTypeName(const std::string& typeName);
    };
}
