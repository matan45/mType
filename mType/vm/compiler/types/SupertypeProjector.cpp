#include "SupertypeProjector.hpp"
#include <cstddef>
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/InterfaceDefinition.hpp"

namespace vm::compiler::types
{
    SupertypeProjector::SupertypeProjector(const environment::Environment& environment)
        : environment(environment)
    {
    }

    std::optional<std::string> SupertypeProjector::project(
        const std::string& sourceType,
        const std::string& targetBase) const
    {
        std::unordered_set<std::string> visited;
        return projectFrom(sourceType, targetBase, visited, 0);
    }

    std::optional<std::unordered_map<std::string, std::string>> SupertypeProjector::ownerBindings(
        const std::string& receiverType,
        const std::string& ownerBase) const
    {
        auto projected = project(receiverType, ownerBase);
        if (!projected)
        {
            return std::nullopt;
        }
        return bindParameters(ownerBase, substitution.extractTypeArguments(*projected));
    }

    std::optional<std::string> SupertypeProjector::projectFrom(
        const std::string& sourceType,
        const std::string& targetBase,
        std::unordered_set<std::string>& visited,
        size_t depth) const
    {
        const std::string baseName = substitution.extractBaseTypeName(sourceType);
        if (baseName == targetBase)
        {
            return sourceType;
        }
        if (depth >= MAX_DEPTH || !visited.insert(baseName).second)
        {
            return std::nullopt;
        }

        auto bindings = bindParameters(baseName, substitution.extractTypeArguments(sourceType));
        if (!bindings)
        {
            return std::nullopt;
        }

        for (const auto& supertype : substitutedSupertypes(baseName, *bindings))
        {
            if (auto projected = projectFrom(supertype, targetBase, visited, depth + 1))
            {
                return projected;
            }
        }
        return std::nullopt;
    }

    std::optional<SupertypeProjector::Supertype> SupertypeProjector::farthest(
        const std::string& sourceType,
        const std::string& targetBase) const
    {
        std::unordered_map<std::string, std::optional<Supertype>> known;
        return farthestFrom(sourceType, targetBase, known, 0);
    }

    std::optional<SupertypeProjector::Supertype> SupertypeProjector::farthestFrom(
        const std::string& sourceType,
        const std::string& targetBase,
        std::unordered_map<std::string, std::optional<Supertype>>& known,
        size_t depth) const
    {
        const std::string baseName = substitution.extractBaseTypeName(sourceType);
        if (baseName == targetBase)
        {
            return Supertype{sourceType, 0};
        }
        // A type reached on several ways is looked at once: interfaces that
        // extend two others at every level have 2^levels ways up.
        const auto [seen, isNew] = known.try_emplace(sourceType);
        if (!isNew || depth >= MAX_DEPTH)
        {
            return seen->second;
        }

        const auto bindings = bindParameters(baseName, substitution.extractTypeArguments(sourceType));
        std::optional<Supertype> result;
        for (const auto& supertype : substitutedSupertypes(baseName, bindings.value_or(
                 std::unordered_map<std::string, std::string>{})))
        {
            auto found = farthestFrom(supertype, targetBase, known, depth + 1);
            if (found && (!result || found->steps + 1 > result->steps))
            {
                result = Supertype{found->type, found->steps + 1};
            }
        }
        known[sourceType] = result;
        return result;
    }

    std::vector<std::string> SupertypeProjector::substitutedSupertypes(
        const std::string& baseName,
        const std::unordered_map<std::string, std::string>& bindings) const
    {
        std::vector<std::string> supertypes = directSupertypes(baseName);
        if (!bindings.empty())
        {
            for (auto& supertype : supertypes)
            {
                supertype = substitution.resolveGenericType(supertype, bindings);
            }
        }
        return supertypes;
    }

    std::optional<std::unordered_map<std::string, std::string>> SupertypeProjector::bindParameters(
        const std::string& baseName,
        const std::vector<std::string>& arguments) const
    {
        const std::vector<ast::GenericTypeParameter>* parameters = nullptr;
        if (auto classDef = environment.findClass(baseName))
        {
            parameters = &classDef->getGenericParameters();
        }
        else if (auto interfaceDef = environment.findInterface(baseName))
        {
            parameters = &interfaceDef->getGenericParameters();
        }
        else
        {
            return std::nullopt; // unknown type
        }

        if (parameters->size() != arguments.size())
        {
            return std::nullopt; // raw use, diamond, or an arity error reported elsewhere
        }

        std::unordered_map<std::string, std::string> bindings;
        for (size_t i = 0; i < arguments.size(); ++i)
        {
            bindings[(*parameters)[i].name] = arguments[i];
        }
        return bindings;
    }

    std::vector<std::string> SupertypeProjector::directSupertypes(const std::string& baseName) const
    {
        std::vector<std::string> supertypes;
        if (auto classDef = environment.findClass(baseName))
        {
            if (!classDef->getParentClassName().empty())
            {
                supertypes.push_back(classDef->getParentClassName());
            }
            const auto& interfaces = classDef->getImplementedInterfaces();
            supertypes.insert(supertypes.end(), interfaces.begin(), interfaces.end());
        }
        else if (auto interfaceDef = environment.findInterface(baseName))
        {
            const auto& extended = interfaceDef->getExtendedInterfaces();
            supertypes.insert(supertypes.end(), extended.begin(), extended.end());
        }
        return supertypes;
    }
}
