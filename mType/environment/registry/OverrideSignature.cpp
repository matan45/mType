#include "OverrideSignature.hpp"

#include <cstddef>
#include <vector>
#include "MethodDefinition.hpp"
#include "SignatureUtils.hpp"
#include "../../types/TypeConversionUtils.hpp"
#include "../../types/TypeSubstitutionService.hpp"

namespace runtimeTypes::klass
{
    std::string OverrideSignature::of(const MethodDefinition& method, const Bindings& bindings)
    {
        // The method's own parameters hide a class parameter of the same name.
        Bindings all = positions(method);
        all.insert(bindings.begin(), bindings.end());
        return canonical(bind(method.getTypeSignature(), all));
    }

    std::string OverrideSignature::bind(const std::string& typeSignature, const Bindings& bindings)
    {
        if (bindings.empty() || typeSignature.empty())
        {
            return typeSignature;
        }
        const ::types::TypeSubstitutionService substitution;
        std::vector<std::string> parts = SignatureUtils::parseTypeSignature(typeSignature);
        for (auto& part : parts)
        {
            part = substitution.resolveGenericType(part, bindings);
        }
        return SignatureUtils::generateTypeSignatureFromNames(parts);
    }

    std::string OverrideSignature::canonical(const std::string& typeSignature)
    {
        using ::types::TypeConversionUtils;
        return TypeConversionUtils::eraseNullableArguments(TypeConversionUtils::canonicalTypeName(typeSignature));
    }

    std::string OverrideSignature::ignoringNullability(const std::string& typeSignature)
    {
        return SignatureUtils::withoutNullability(::types::TypeConversionUtils::canonicalTypeName(typeSignature));
    }

    OverrideSignature::Bindings OverrideSignature::positions(const MethodDefinition& method)
    {
        Bindings positions;
        const auto& parameters = method.getGenericTypeParameters();
        for (std::size_t i = 0; i < parameters.size(); ++i)
        {
            // Not an identifier, so no type can be named so.
            positions[parameters[i].name] = "#" + std::to_string(i);
        }
        return positions;
    }
}
