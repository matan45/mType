#include "TypeParameterNullability.hpp"

#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::types
{
    int typeParamNullability(const std::vector<ast::GenericTypeParameter>& params, const std::string& name)
    {
        for (const auto& p : params)
        {
            if (p.name != name) continue;
            if (p.constraints.empty()) return 1;
            for (const auto& c : p.constraints)
            {
                if (::types::TypeConversionUtils::isNullableType(c)) return 1;
            }
            return 0;
        }
        return -1;
    }
}
