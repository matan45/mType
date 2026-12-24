#include "TypeRegistry.hpp"
#include <cstddef>
#include <utility>

namespace parser
{
    std::string TypeRegistry::extractBaseName(const std::string& typeName) const noexcept
    {
        size_t genericStart = typeName.find('<');
        if (genericStart != std::string::npos)
        {
            return typeName.substr(0, genericStart);
        }
        return typeName;
    }

    bool TypeRegistry::isClassAmongAncestors(const std::string& className, const std::string& firstAncestor) const
    {
        // Ends: the registered parents never form a circle.
        const std::string* current = &firstAncestor;
        while (*current != className)
        {
            const auto it = classParents.find(*current);
            if (it == classParents.end()) return false;
            current = &it->second;
        }
        return true;
    }

    bool TypeRegistry::isInterfaceAmongAncestors(const std::string& interfaceName,
                                                 const std::vector<std::string>& firstAncestors) const
    {
        std::vector<std::string> toVisit = firstAncestors;
        std::unordered_set<std::string> visited;
        while (!toVisit.empty())
        {
            const std::string current = std::move(toVisit.back());
            toVisit.pop_back();
            if (current == interfaceName) return true;
            if (!visited.insert(current).second) continue;
            const auto it = interfaceParents.find(current);
            if (it != interfaceParents.end())
            {
                toVisit.insert(toVisit.end(), it->second.begin(), it->second.end());
            }
        }
        return false;
    }

    bool TypeRegistry::isTypeDeclared(const std::string& typeName) const noexcept
    {
        return declaredTypeNames.count(typeName) > 0;
    }

    void TypeRegistry::registerTypeName(const std::string& typeName) noexcept
    {
        declaredTypeNames.insert(typeName);
    }

    void TypeRegistry::clearDeclaredTypes() noexcept
    {
        declaredTypeNames.clear();
        declaredClasses.clear();
        declaredInterfaces.clear();
        finalClasses.clear();
        finalInterfaces.clear();
        classParents.clear();
        interfaceParents.clear();
        typeDeclarationLocations.clear();
    }

    bool TypeRegistry::isClassDeclared(const std::string& className) const noexcept
    {
        return declaredClasses.count(className) > 0;
    }

    bool TypeRegistry::isInterfaceDeclared(const std::string& interfaceName) const noexcept
    {
        return declaredInterfaces.count(interfaceName) > 0;
    }

    void TypeRegistry::registerClass(const std::string& className, bool isFinal,
                                     const errors::SourceLocation& location) noexcept
    {
        declaredClasses.insert(className);
        declaredTypeNames.insert(className);
        typeDeclarationLocations[className] = location;
        if (isFinal)
        {
            finalClasses.insert(className);
        }
    }

    void TypeRegistry::registerInterface(const std::string& interfaceName, bool isFinal,
                                         const errors::SourceLocation& location) noexcept
    {
        declaredInterfaces.insert(interfaceName);
        declaredTypeNames.insert(interfaceName);
        typeDeclarationLocations[interfaceName] = location;
        if (isFinal)
        {
            finalInterfaces.insert(interfaceName);
        }
    }

    bool TypeRegistry::isClassFinal(const std::string& className) const noexcept
    {
        return finalClasses.count(className) > 0;
    }

    bool TypeRegistry::isInterfaceFinal(const std::string& interfaceName) const noexcept
    {
        return finalInterfaces.count(interfaceName) > 0;
    }

    bool TypeRegistry::registerClassInheritance(const std::string& childClass, const std::string& parentClass) noexcept
    {
        const std::string baseParent = extractBaseName(parentClass);
        if (isClassAmongAncestors(childClass, baseParent)) return false;
        classParents[childClass] = baseParent;
        return true;
    }

    bool TypeRegistry::registerInterfaceInheritance(const std::string& childInterface,
                                                    const std::vector<std::string>& parentInterfaces) noexcept
    {
        std::vector<std::string> baseParents;
        for (const auto& parent : parentInterfaces)
        {
            baseParents.push_back(extractBaseName(parent));
        }
        if (isInterfaceAmongAncestors(childInterface, baseParents)) return false;
        interfaceParents[childInterface] = std::move(baseParents);
        return true;
    }

    std::vector<std::string> TypeRegistry::getClassInheritanceChain(const std::string& className) const noexcept
    {
        std::vector<std::string> chain;
        std::string current = className;

        while (classParents.count(current) > 0)
        {
            chain.push_back(current);
            current = classParents.at(current);
        }
        chain.push_back(current); // Add final parent

        return chain;
    }

    bool TypeRegistry::isFunctionDeclared(const std::string& functionName) const noexcept
    {
        return declaredFunctionNames.count(functionName) > 0;
    }

    void TypeRegistry::registerFunctionName(const std::string& functionName,
                                           const errors::SourceLocation& location) noexcept
    {
        declaredFunctionNames.insert(functionName);
        functionDeclarationLocations[functionName] = location;
    }

    void TypeRegistry::clearDeclaredFunctions() noexcept
    {
        declaredFunctionNames.clear();
        functionDeclarationLocations.clear();
    }

    errors::SourceLocation TypeRegistry::getTypeDeclarationLocation(const std::string& typeName) const noexcept
    {
        auto it = typeDeclarationLocations.find(typeName);
        if (it != typeDeclarationLocations.end())
        {
            return it->second;
        }
        return errors::SourceLocation(); // Return default location if not found
    }

    errors::SourceLocation TypeRegistry::getFunctionDeclarationLocation(const std::string& functionName) const noexcept
    {
        auto it = functionDeclarationLocations.find(functionName);
        if (it != functionDeclarationLocations.end())
        {
            return it->second;
        }
        return errors::SourceLocation(); // Return default location if not found
    }
}
