#include "OverloadResolver.hpp"

#include <optional>
#include "../types/SupertypeProjector.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

// How the parameter types of the overloads read where a call is.
namespace vm::compiler::overload
{
    OverloadResolver::CallSite OverloadResolver::callSite(
        const std::vector<std::shared_ptr<runtimeTypes::klass::MethodDefinition>>& candidates,
        const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
        const std::string& receiverType,
        const environment::Environment& environment)
    {
        CallSite result;
        const auto leaveOpen = [&result](const runtimeTypes::klass::ClassDefinition& owner) {
            TypeBindings bindings;
            for (const auto& parameter : owner.getGenericParameters()) {
                bindings[parameter.name] = openName(parameter.name);
                result.open.insert(openName(parameter.name));
            }
            return bindings;
        };
        const bool isStatic = receiverType.empty();
        const vm::compiler::types::SupertypeProjector projector(environment);
        const std::string type = ::types::TypeConversionUtils::stripNullable(receiverType);
        for (auto owner = classDef; owner && !candidates.empty(); owner = owner->getParentClass()) {
            if (owner->getGenericParameters().empty()) continue;
            const std::string& name = candidates.front()->getName();
            const auto ofReceiver = isStatic ? std::nullopt : projector.ownerBindings(type, owner->getName());
            const TypeBindings bindings = ofReceiver ? *ofReceiver : leaveOpen(*owner);
            for (const auto& method : isStatic ? owner->getAllStaticMethodOverloads(name)
                                               : owner->getAllInstanceMethodOverloads(name)) {
                result.bindings[method.get()] = bindings;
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
