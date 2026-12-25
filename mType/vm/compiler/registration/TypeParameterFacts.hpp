#pragma once
#include <string>
#include <vector>
#include "../../../ast/GenericTypeParameter.hpp"

namespace vm::compiler::registration
{
    // MYT-545 (.mtc v19), MYT-752 (v23, functions): what a compiled declaration
    // keeps of its type parameters: their names and, parallel, their bounds.
    inline void recordTypeParameters(const std::vector<ast::GenericTypeParameter>& parameters,
                                     std::vector<std::string>& names, std::vector<std::vector<std::string>>& bounds)
    {
        for (const auto& parameter : parameters)
        {
            names.push_back(parameter.name);
            bounds.push_back(parameter.constraints);
        }
    }
}
