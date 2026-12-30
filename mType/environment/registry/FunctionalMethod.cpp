#include "FunctionalMethod.hpp"
#include <algorithm>
#include <cstddef>
#include <utility>
#include "BoundSignature.hpp"
#include "InterfaceAncestor.hpp"
#include "../Environment.hpp"
#include "../../types/TypeSubstitutionService.hpp"

namespace runtimeTypes::klass
{
    namespace
    {
        using Bindings = std::unordered_map<std::string, std::string>;

        // toString(), hashCode() and equals(Object), as lib/Object.mt declares them.
        bool isObjectMethod(const MethodSignature& signature)
        {
            if (!signature.genericParameters.empty())
            {
                return false;
            }
            const auto& parameters = signature.parameters;
            if (signature.name == "equals")
            {
                return parameters.size() == 1 && parameters[0].second &&
                       parameters[0].second->toString() == "Object";
            }
            return parameters.empty() && (signature.name == "toString" || signature.name == "hashCode");
        }
    }

    std::vector<FunctionalMethod> FunctionalMethod::methodsOf(const environment::Environment& environment,
                                                              const InterfaceDefinition& interfaceDef)
    {
        std::vector<FunctionalMethod> methods;
        std::vector<BoundSignature> bound;
        const auto add = [&](const InterfaceDefinition& declaring, bool isInherited, const Bindings& bindings) {
            for (const auto& signature : declaring.getMethodSignatures())
            {
                const BoundSignature candidate(signature, bindings);
                size_t same = 0;
                while (same < bound.size() && !bound[same].answersFor(candidate) && !candidate.answersFor(bound[same]))
                {
                    ++same;
                }
                if (same == bound.size())
                {
                    bound.push_back(candidate);
                    methods.push_back({&signature, isInherited, bindings});
                }
                else if (!bound[same].answersFor(candidate))
                {
                    bound[same] = candidate;
                    methods[same] = {&signature, isInherited, bindings};
                }
            }
        };
        add(interfaceDef, false, {});
        if (!interfaceDef.getExtendedInterfaces().empty())
        {
            for (const auto& ancestor : InterfaceAncestor::of(environment, interfaceDef.getName()))
            {
                add(*ancestor.definition, true, ancestor.bindings);
            }
        }
        return methods;
    }

    std::optional<FunctionalMethod> FunctionalMethod::of(const environment::Environment& environment,
                                                         const InterfaceDefinition& interfaceDef)
    {
        std::vector<FunctionalMethod> methods = methodsOf(environment, interfaceDef);
        if (methods.size() > 1)
        {
            std::erase_if(methods, [](const FunctionalMethod& method) { return isObjectMethod(*method.signature); });
        }
        return methods.size() == 1 ? std::optional(std::move(methods.front())) : std::nullopt;
    }

    std::unordered_map<std::string, std::string> FunctionalMethod::bindingsFor(
        const std::unordered_map<std::string, std::string>& arguments) const
    {
        const ::types::TypeSubstitutionService substitution;
        std::unordered_map<std::string, std::string> bound;
        for (const auto& [name, type] : bindings)
        {
            bound[name] = substitution.resolveGenericType(type, arguments);
        }
        return bound;
    }

    bool FunctionalMethod::redeclaresObjectMethod(const environment::Environment& environment,
                                                  const InterfaceDefinition& interfaceDef,
                                                  const MethodSignature& method)
    {
        if (!isObjectMethod(method))
        {
            return false;
        }
        const auto functional = of(environment, interfaceDef);
        return !functional || functional->signature->name != method.name ||
            functional->signature->parameters.size() != method.parameters.size();
    }
}
