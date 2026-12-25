#include "OverrideClaimCheck.hpp"

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>
#include "../environment/Environment.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../environment/registry/InterfaceAncestor.hpp"
#include "../environment/registry/InterfaceCallSignature.hpp"
#include "../environment/registry/MethodDefinition.hpp"

namespace analysis
{
    namespace
    {
        using runtimeTypes::klass::InterfaceAncestor;
        using runtimeTypes::klass::InterfaceCallSignature;
        using runtimeTypes::klass::MethodDefinition;
        using runtimeTypes::klass::OverrideSignature;

        // Whether an interface of the clause, or one above it, declares the method.
        bool isDeclaredByInterface(const environment::Environment& environment, const std::vector<std::string>& clause,
                                   const std::string& name, const std::string& typeSignature)
        {
            const std::string wanted = OverrideSignature::ignoringNullability(typeSignature);
            const auto ancestors = InterfaceAncestor::ofClause(environment, clause);
            return std::any_of(ancestors.begin(), ancestors.end(), [&](const InterfaceAncestor& ancestor) {
                const auto& methods = ancestor.definition->getMethodSignatures();
                return std::any_of(methods.begin(), methods.end(), [&](const auto& method) {
                    return method.name == name && wanted == OverrideSignature::ignoringNullability(
                                                                InterfaceCallSignature::bound(method, ancestor.bindings));
                });
            });
        }

        bool overridesAncestor(const AbstractMethodCheck::ClassChain& chain, const MethodDefinition& method)
        {
            for (std::size_t i = 1; i < chain.size(); ++i)
            {
                for (const auto& inherited : chain[i].cls->getAllInstanceMethodOverloads(method.getName()))
                {
                    if (inherited && OverrideSignature::isInherited(*inherited) &&
                        OverrideSignature::overrides(method, *inherited, chain[i].bindings))
                    {
                        return true;
                    }
                }
            }
            return false;
        }

        // The class above whose private method has the parameter types of `method`; "" when none has.
        std::string ownerOfPrivate(const AbstractMethodCheck::ClassChain& chain, const MethodDefinition& method)
        {
            for (std::size_t i = 1; i < chain.size(); ++i)
            {
                for (const auto& above : chain[i].cls->getAllInstanceMethodOverloads(method.getName()))
                {
                    if (above && OverrideSignature::overrides(method, *above, chain[i].bindings))
                    {
                        return chain[i].cls->getName();
                    }
                }
            }
            return "";
        }
    }

    std::optional<errors::InheritanceException> OverrideClaimCheck::ofMethod(
        const environment::Environment& environment, const AbstractMethodCheck::ClassChain& chain,
        const MethodDefinition& method, const errors::SourceLocation& location)
    {
        const auto& declaring = *chain.front().cls;
        if (overridesAncestor(chain, method) ||
            isDeclaredByInterface(environment, declaring.getImplementedInterfaces(), method.getName(),
                                  OverrideSignature::of(method)))
        {
            return std::nullopt;
        }
        if (const std::string owner = ownerOfPrivate(chain, method); !owner.empty())
        {
            return errors::InheritanceException(
                "Method '" + method.getName() + "' in class '" + declaring.getName() +
                    "' is marked with @Override, but '" + method.getName() + "' of '" + owner +
                    "' is private; declare it public or protected",
                location);
        }
        return errors::InheritanceException(
            "Method '" + method.getName() + "' in class '" + declaring.getName() +
                "' is marked with @Override but does not override any method from a parent class or interface.\n\n"
                "Possible causes:\n"
                "  - The method name may be misspelled\n"
                "  - The parameter types may not match the parent method\n"
                "  - The parent class does not have this method\n"
                "  - The class does not implement an interface with this method\n\n"
                "Please verify the method signature matches exactly with the parent method or interface.",
            location);
    }

    std::optional<errors::InheritanceException> OverrideClaimCheck::ofSignature(
        const environment::Environment& environment, const runtimeTypes::klass::InterfaceDefinition& definition,
        const runtimeTypes::klass::MethodSignature& signature, const errors::SourceLocation& location)
    {
        if (isDeclaredByInterface(environment, definition.getExtendedInterfaces(), signature.name,
                                  InterfaceCallSignature::bound(signature, {})))
        {
            return std::nullopt;
        }
        return errors::InheritanceException(
            "Method '" + signature.name + "' in interface '" + definition.getName() +
                "' is marked with @Override but no interface it extends declares '" + signature.name + "' with " +
                std::to_string(signature.parameters.size()) + " parameter(s).",
            location);
    }
}
