#include "LibraryFunctionSignatures.hpp"
#include <unordered_set>
#include "GenericPatternAnalyzer.hpp"
#include "../registration/TypeParameterFacts.hpp"
#include "../../../environment/registry/FunctionDefinition.hpp"
#include "../../../environment/registry/FunctionRegistry.hpp"
#include "../../../environment/registry/SignatureUtils.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::types
{
    namespace
    {
        using runtimeTypes::global::FunctionDefinition;
        using FunctionMetadata = LibraryFunctionSignatures::FunctionMetadata;

        std::unique_ptr<FunctionMetadata> signatureOf(const FunctionDefinition& function)
        {
            auto signature = std::make_unique<FunctionMetadata>();
            signature->name = function.getName();
            registration::recordTypeParameters(function.getGenericTypeParameters(), signature->genericTypeParameters,
                                               signature->genericTypeParameterBounds);
            const std::unordered_set<std::string> typeParameters(signature->genericTypeParameters.begin(),
                                                                 signature->genericTypeParameters.end());
            for (const auto& [name, declared] : function.getParameters())
            {
                const std::string type = ::types::TypeConversionUtils::getTypeDisplayName(declared);
                signature->parameterNames.push_back(name);
                signature->parameterNullable.push_back(declared.nullable);
                signature->parameterTypeParameterUsage.push_back(
                    GenericPatternAnalyzer::nestedTypeParameters(type, typeParameters));
                signature->parameterTypes.push_back(type);
            }
            signature->parameterCount = signature->parameterTypes.size();
            signature->returnType = function.getReturnClassName();
            signature->isAsync = function.getIsAsync();
            return signature;
        }
    }

    const FunctionMetadata* LibraryFunctionSignatures::find(
        const environment::registry::FunctionRegistry& functions, const std::string& resolvedName)
    {
        const size_t slash = resolvedName.find('/');
        const std::string parameters = slash == std::string::npos ? "" : resolvedName.substr(slash + 1);
        const auto overloads = functions.getAllFunctionOverloads(resolvedName.substr(0, slash));
        for (const auto& function : overloads)
        {
            if (!function || !function->isFromLibrary())
            {
                continue;
            }
            const bool named = slash == std::string::npos && overloads.size() == 1;
            if (named || runtimeTypes::klass::SignatureUtils::generateTypeSignature(function->getParameters()) ==
                             parameters)
            {
                auto& signature = signatures[function.get()];
                if (!signature)
                {
                    signature = signatureOf(*function);
                }
                return signature.get();
            }
        }
        return nullptr;
    }
}
