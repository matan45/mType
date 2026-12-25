#include "OverloadResolver.hpp"

#include "../types/SupertypeProjector.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

// How the parameter types of the overloads read where a call is.
namespace vm::compiler::overload
{
    OverloadResolver::TypeParameterNames OverloadResolver::classTypeParameters(
        const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef)
    {
        TypeParameterNames names;
        for (auto current = classDef; current; current = current->getParentClass()) {
            for (const auto& param : current->getGenericParameters()) {
                names.insert(param.name);
            }
        }
        return names;
    }

    OverloadResolver::CallSite OverloadResolver::callSite(
        const std::vector<std::shared_ptr<runtimeTypes::klass::MethodDefinition>>& candidates,
        const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
        const std::string& receiverType,
        const environment::Environment& environment)
    {
        CallSite result;
        if (receiverType.empty()) {
            result.open = classTypeParameters(classDef);
            return result;
        }
        const vm::compiler::types::SupertypeProjector projector(environment);
        const std::string type = ::types::TypeConversionUtils::stripNullable(receiverType);
        for (auto owner = classDef; owner && !candidates.empty(); owner = owner->getParentClass()) {
            if (owner->getGenericParameters().empty()) continue;
            const auto ofOwner = projector.ownerBindings(type, owner->getName());
            if (!ofOwner) {
                for (const auto& parameter : owner->getGenericParameters()) {
                    result.open.insert(parameter.name);
                }
                continue;
            }
            for (const auto& method : owner->getAllInstanceMethodOverloads(candidates.front()->getName())) {
                result.bindings[method.get()] = *ofOwner;
            }
        }
        return result;
    }

    value::ParameterType OverloadResolver::boundParameter(value::ParameterType parameter, const TypeBindings& bindings,
                                                          const MayBeNull& mayBeNull)
    {
        const ::types::TypeSubstitutionService substitution;
        for (auto* name : {&parameter.className, &parameter.interfaceName, &parameter.arrayElementTypeName}) {
            if (name->has_value() && !bindings.empty()) {
                *name = substitution.resolveGenericType(**name, bindings);
            }
        }
        if (parameter.className && ::types::TypeConversionUtils::hasArraySuffix(*parameter.className)) {
            auto array = value::ParameterType::forArray(*parameter.className);
            array.nullable = parameter.nullable;
            return array;
        }
        // `put(T)` called in the class itself takes the null its T may stand for (MYT-280).
        parameter.nullable = parameter.nullable || (parameter.className && mayBeNull && mayBeNull(*parameter.className));
        return parameter;
    }
}
