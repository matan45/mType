#include "ClassDefinition.hpp"
#include "InterfaceRegistry.hpp"
#include "InterfaceDefinition.hpp"
#include <unordered_set>
#include <vector>
#include "../../types/TypeSubstitutionService.hpp"

namespace runtimeTypes::klass
{
    std::string ClassDefinition::getGenericClassName() const
    {
        if (!isGeneric()) {
            return getName();
        }

        std::string result = getName() + "<";
        for (size_t i = 0; i < genericParameters.size(); ++i) {
            if (i > 0) result += ", ";
            result += genericParameters[i].name;
        }
        result += ">";
        return result;
    }

    bool ClassDefinition::hasGenericParameter(const std::string& paramName) const
    {
        for (const auto& param : genericParameters) {
            if (param.name == paramName) {
                return true;
            }
        }
        return false;
    }

    bool ClassDefinition::implementsInterface(const std::string& interfaceName) const
    {
        // Direct interface match only; transitive checks require the registry overload.
        for (const auto& implementedInterface : implementedInterfaces) {
            std::string baseImplementedName = extractBaseTypeName(implementedInterface);

            if (baseImplementedName == interfaceName) {
                return true;
            }
        }

        return false;
    }

    bool ClassDefinition::implementsInterface(const std::string& interfaceName, std::shared_ptr<InterfaceRegistry> registry) const
    {
        // A subclass implements everything its ancestors implement. The static
        // type checker already resolves interface assignability across the
        // parent chain (SupertypeProjector);
        // walking here keeps the runtime/host answer consistent with it.
        if (implementsInterfaceOwnLevel(interfaceName, registry)) {
            return true;
        }

        auto current = parentClass.lock();
        size_t depth = 0;
        while (current && depth < MAX_INHERITANCE_DEPTH) {
            if (current->implementsInterfaceOwnLevel(interfaceName, registry)) {
                return true;
            }
            current = current->parentClass.lock();
            depth++;
        }

        return false;
    }

    bool ClassDefinition::implementsInterfaceOwnLevel(const std::string& interfaceName, std::shared_ptr<InterfaceRegistry> registry) const
    {
        std::string normalizedExpected = normalizeGenericTypeName(interfaceName);

        for (const auto& implementedInterface : implementedInterfaces) {
            std::string normalizedImplemented = normalizeGenericTypeName(implementedInterface);

            if (normalizedImplemented == normalizedExpected) {
                return true;
            }

            // Base-name fallback so non-generic queries match generic implementations.
            std::string baseImplementedName = extractBaseTypeName(implementedInterface);
            std::string baseExpectedName = extractBaseTypeName(interfaceName);
            if (baseImplementedName == baseExpectedName) {
                return true;
            }
        }

        return registry && extendsThroughInterfaces(interfaceName, *registry);
    }

    std::string ClassDefinition::extractBaseTypeName(const std::string& typeName)
    {
        size_t anglePos = typeName.find('<');
        return (anglePos != std::string::npos) ? typeName.substr(0, anglePos) : typeName;
    }

    std::string ClassDefinition::normalizeGenericTypeName(const std::string& typeName)
    {
        // "Function<Int, String>" -> "Function<Int,String>"
        std::string normalized;
        normalized.reserve(typeName.size());

        for (size_t i = 0; i < typeName.size(); ++i) {
            char c = typeName[i];

            if (c == ' ' && i > 0 && typeName[i - 1] == ',') {
                continue;
            }

            normalized += c;
        }

        return normalized;
    }

    bool ClassDefinition::extendsThroughInterfaces(const std::string& interfaceName,
                                                   const InterfaceRegistry& registry) const
    {
        std::vector<std::string> pending(implementedInterfaces);
        std::unordered_set<std::string> visited;
        while (!pending.empty())
        {
            const std::string name = extractBaseTypeName(pending.back());
            pending.pop_back();
            const auto definition = visited.insert(name).second ? registry.findInterface(name) : nullptr;
            if (!definition) continue;
            for (const auto& extended : definition->getExtendedInterfaces())
            {
                if (extractBaseTypeName(extended) == interfaceName) return true;
                pending.push_back(extended);
            }
        }
        return false;
    }

    bool ClassDefinition::hasAnnotation(const std::string& annotationName) const
    {
        for (const auto& annotation : annotations)
        {
            if (annotation->getName() == annotationName)
            {
                return true;
            }
        }
        return false;
    }

    std::shared_ptr<ast::nodes::annotations::AnnotationNode> ClassDefinition::getAnnotation(const std::string& annotationName) const
    {
        for (const auto& annotation : annotations)
        {
            if (annotation->getName() == annotationName)
            {
                return annotation;
            }
        }
        return nullptr;
    }

    ::types::UnifiedTypePtr ClassDefinition::resolveTypeInContext(const ::types::UnifiedTypePtr& type) const
    {
        if (!type)
        {
            return nullptr;
        }

        if (inheritanceSubstitutionChain.empty())
        {
            if (parentTypeSubstitutionMap.empty())
            {
                return type;
            }

            // String-based substitution map → UnifiedType map for legacy callers.
            ::types::TypeSubstitutionMap legacyMap;
            for (const auto& [param, concrete] : parentTypeSubstitutionMap)
            {
                legacyMap[param] = ::types::UnifiedType::classType(concrete);
            }

            ::types::TypeSubstitutionService service;
            return service.substitute(type, legacyMap);
        }

        ::types::TypeSubstitutionService service;
        auto composedMap = service.composeChain(inheritanceSubstitutionChain);
        return service.substitute(type, composedMap);
    }
}
