#include "InterfaceCallSignature.hpp"

#include <cstddef>
#include <vector>
#include "ClassDefinition.hpp"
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

    std::optional<std::string> InterfaceCallSignature::seenBy(
        const ClassDefinition& receiver, const std::string& interfaceName, const std::string& methodName,
        const std::string& typeSignature, const environment::Environment& environment)
    {
        const auto declaring = environment.findInterface(interfaceName);
        if (!declaring)
        {
            return std::nullopt;
        }
        for (const auto& method : declaring->getMethodSignatures())
        {
            if (method.name == methodName &&
                ::types::TypeConversionUtils::canonicalTypeName(declared(method)) == typeSignature)
            {
                const auto bindings = vm::compiler::types::SupertypeProjector(environment).ownerBindings(
                    receiver.selfType(), interfaceName);
                return bound(method, bindings.value_or(std::unordered_map<std::string, std::string>{}));
            }
        }
        return std::nullopt;
    }
}
