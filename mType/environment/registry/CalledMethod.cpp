#include "CalledMethod.hpp"

#include <algorithm>
#include <cstddef>
#include <unordered_set>
#include "OverrideSignature.hpp"
#include "SignatureUtils.hpp"
#include "../Environment.hpp"
#include "../../types/TypeConversionUtils.hpp"
#include "../../vm/compiler/types/ConditionalType.hpp"

namespace runtimeTypes::klass
{
    using ::types::TypeConversionUtils;

    CalledMethod::CalledMethod(const std::string& callName)
    {
        if (!SignatureUtils::parseQualifiedName(callName, declaringType, name, signature))
        {
            declaringType.clear();
            SignatureUtils::parseFunctionName(callName, name, signature);
        }
        // A host may write the `?` of a parameter.
        signature = SignatureUtils::signatureType(TypeConversionUtils::canonicalTypeName(signature));
    }

    bool CalledMethod::spells(const std::string& declared) const
    {
        return OverrideSignature::ignoringNullability(declared) == OverrideSignature::ignoringNullability(signature);
    }

    std::string CalledMethod::renamed(const std::string& declared,
                                      const std::vector<ast::GenericTypeParameter>& typeParameters,
                                      const environment::Environment& environment) const
    {
        const std::string spelled = TypeConversionUtils::canonicalTypeName(declared);
        const auto names = TypeConversionUtils::typeIdentifiers(spelled);
        const auto called = TypeConversionUtils::typeIdentifiers(signature);
        if (names.size() != called.size()) return "";
        OverrideSignature::Bindings renamed;
        std::unordered_set<std::string> used;
        for (std::size_t i = 0; i < names.size(); ++i)
        {
            const bool isParameter = std::any_of(typeParameters.begin(), typeParameters.end(),
                                                 [&](const auto& parameter) { return parameter.name == names[i]; });
            if (!isParameter || !renamed.try_emplace(names[i], called[i]).second) continue;
            // f(Apple) is another method than f(T), whatever T is.
            if (!used.insert(called[i]).second || environment.findClass(called[i]) ||
                environment.findInterface(called[i]) || vm::compiler::types::ConditionalType::isPrimitive(called[i]))
            {
                return "";
            }
        }
        const std::string result = OverrideSignature::bind(spelled, renamed);
        return !renamed.empty() && spells(result) ? result : "";
    }
}
