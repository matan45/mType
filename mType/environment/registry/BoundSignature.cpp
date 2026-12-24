#include "BoundSignature.hpp"
#include "OverrideSignature.hpp"
#include "../../types/TypeConversionUtils.hpp"
#include "../../types/TypeSubstitutionService.hpp"

namespace runtimeTypes::klass
{
    BoundSignature::BoundSignature(const MethodSignature& signature, Bindings bindings)
        : name(signature.name), typeParameterCount(signature.genericParameters.size())
    {
        for (size_t i = 0; i < typeParameterCount; ++i)
        {
            bindings[signature.genericParameters[i].name] = "#" + std::to_string(i);
        }
        result = typeOf(signature.returnType, signature.returnNullable, bindings);
        for (size_t i = 0; i < signature.parameters.size(); ++i)
        {
            parameters.push_back(typeOf(signature.parameters[i].second, signature.isParameterNullable(i), bindings));
        }
    }

    BoundSignature::Type BoundSignature::typeOf(const ::types::UnifiedTypePtr& type, bool isNullable,
                                                const Bindings& bindings)
    {
        const std::string bound = ::types::TypeSubstitutionService().resolveGenericType(
            type ? type->toString() : "void", bindings);
        return {OverrideSignature::ignoringNullability(bound),
                isNullable || ::types::TypeConversionUtils::isNullableType(bound)};
    }

    bool BoundSignature::answersFor(const BoundSignature& other) const
    {
        if (name != other.name || typeParameterCount != other.typeParameterCount ||
            parameters.size() != other.parameters.size() || result.name != other.result.name ||
            (result.isNullable && !other.result.isNullable))
        {
            return false;
        }
        for (size_t i = 0; i < parameters.size(); ++i)
        {
            if (parameters[i].name != other.parameters[i].name ||
                (other.parameters[i].isNullable && !parameters[i].isNullable))
            {
                return false;
            }
        }
        return true;
    }
}
