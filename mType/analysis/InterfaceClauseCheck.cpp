#include "InterfaceClauseCheck.hpp"

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>
#include "../environment/Environment.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../environment/registry/InterfaceAncestor.hpp"
#include "../environment/registry/InterfaceCallSignature.hpp"
#include "../types/TypeSubstitutionService.hpp"

namespace analysis
{
    namespace
    {
        using runtimeTypes::klass::InterfaceAncestor;
        using runtimeTypes::klass::MethodSignature;
        using runtimeTypes::klass::OverrideSignature;

        struct InheritedMethod
        {
            const InterfaceAncestor& ancestor;
            const MethodSignature& method;
            std::string parameters;  // as the inheriting interface binds them

            std::string text() const { return "'" + method.name + "(" + parameters + ")' from '" + ancestor.type + "'"; }

            bool clashesWith(const InheritedMethod& other) const
            {
                return method.name == other.method.name && parameters != other.parameters &&
                       method.parameters.size() == other.method.parameters.size();
            }
        };
    }

    std::optional<errors::TypeException> InterfaceClauseCheck::implementsOnce(
        const environment::Environment& environment, const AbstractMethodCheck::ClassChain& chain,
        const errors::SourceLocation& location)
    {
        const ::types::TypeSubstitutionService substitution;
        std::vector<std::string> clause;
        for (const auto& level : chain)
        {
            for (const auto& entry : level.cls->getImplementedInterfaces())
            {
                clause.push_back(substitution.resolveGenericType(entry, level.bindings));
            }
        }
        std::unordered_map<std::string, std::string> known;  // interface -> its type here
        for (const auto& ancestor : InterfaceAncestor::ofClause(environment, clause))
        {
            const auto [first, isNew] = known.emplace(ancestor.definition->getName(), ancestor.type);
            if (!isNew && OverrideSignature::ignoringNullability(first->second) !=
                              OverrideSignature::ignoringNullability(ancestor.type))
            {
                return errors::TypeException("Class '" + chain.front().cls->getName() + "' implements interface '" +
                                                 ancestor.definition->getName() + "' twice: as '" + first->second +
                                                 "' and as '" + ancestor.type + "'",
                                             location);
            }
        }
        return std::nullopt;
    }

    std::optional<errors::TypeException> InterfaceClauseCheck::oneMethodPerCount(
        const environment::Environment& environment, const runtimeTypes::klass::InterfaceDefinition& definition,
        const errors::SourceLocation& location)
    {
        const auto ancestors = InterfaceAncestor::of(environment, definition.getName());
        std::vector<InheritedMethod> known;
        for (const auto& ancestor : ancestors)
        {
            for (const auto& method : ancestor.definition->getMethodSignatures())
            {
                // One declared again is compared with that (InterfaceRedeclarationValidator).
                if (definition.findMethod(method.name, method.parameters.size())) continue;
                InheritedMethod here{ancestor, method, OverrideSignature::ignoringNullability(
                    runtimeTypes::klass::InterfaceCallSignature::bound(method, ancestor.bindings))};
                for (const auto& other : known)
                {
                    if (!here.clashesWith(other)) continue;
                    return errors::TypeException("Interface '" + definition.getName() + "' inherits " + other.text() +
                                                     " and " + here.text() +
                                                     "; overloads of an interface method must differ in parameter count",
                                                 location);
                }
                known.push_back(std::move(here));
            }
        }
        return std::nullopt;
    }
}
