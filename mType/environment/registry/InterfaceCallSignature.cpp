#include "InterfaceCallSignature.hpp"

#include <cstddef>
#include <vector>
#include "CalledMethod.hpp"
#include "ClassDefinition.hpp"
#include "InterfaceAncestor.hpp"
#include "InterfaceDefinition.hpp"
#include "OverrideSignature.hpp"
#include "SignatureUtils.hpp"
#include "../Environment.hpp"
#include "../../types/TypeConversionUtils.hpp"
#include "../../vm/compiler/types/SupertypeProjector.hpp"

namespace runtimeTypes::klass
{
    std::string InterfaceCallSignature::declared(const MethodSignature& method)
    {
        std::vector<std::string> types;
        types.reserve(method.parameters.size());
        for (const auto& [name, type] : method.parameters)
        {
            types.push_back(SignatureUtils::signatureType(type ? type->toString() : "void"));
        }
        return SignatureUtils::generateTypeSignatureFromNames(types);
    }

    std::string InterfaceCallSignature::bound(const MethodSignature& method,
                                              std::unordered_map<std::string, std::string> bindings)
    {
        for (std::size_t i = 0; i < method.genericParameters.size(); ++i)
        {
            bindings[method.genericParameters[i].name] = "#" + std::to_string(i);
        }
        return ::types::TypeConversionUtils::canonicalTypeName(OverrideSignature::bind(declared(method), bindings));
    }

    std::optional<std::string> InterfaceCallSignature::seenBy(const ClassDefinition& receiver,
                                                              const CalledMethod& called,
                                                              const environment::Environment& environment)
    {
        const auto named = environment.findInterface(called.declaringType);
        if (!named)
        {
            return std::nullopt;
        }
        auto interfaces = InterfaceAncestor::of(environment, called.declaringType);
        interfaces.insert(interfaces.begin(), InterfaceAncestor{called.declaringType, named, {}});
        for (const auto& ancestor : interfaces)
        {
            for (const auto& method : ancestor.definition->getMethodSignatures())
            {
                if (method.name != called.name) continue;
                const std::string spelled = OverrideSignature::bind(declared(method), ancestor.bindings);
                auto typeParameters = named->getGenericParameters();
                typeParameters.insert(typeParameters.end(), method.genericParameters.begin(),
                                      method.genericParameters.end());
                if (!called.spells(spelled) && called.renamed(spelled, typeParameters, environment).empty()) continue;
                const auto bindings = vm::compiler::types::SupertypeProjector(environment).ownerBindings(
                    receiver.selfType(), ancestor.definition->getName());
                return bound(method, bindings.value_or(std::unordered_map<std::string, std::string>{}));
            }
        }
        return std::nullopt;
    }
}
