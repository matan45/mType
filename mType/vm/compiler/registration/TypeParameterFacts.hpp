#pragma once
#include <cstddef>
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

    // The type parameters that recordTypeParameters kept.
    inline std::vector<ast::GenericTypeParameter> recordedTypeParameters(
        const std::vector<std::string>& names, const std::vector<std::vector<std::string>>& bounds)
    {
        std::vector<ast::GenericTypeParameter> parameters;
        parameters.reserve(names.size());
        for (std::size_t i = 0; i < names.size(); ++i)
        {
            parameters.push_back(i < bounds.size() ? ast::GenericTypeParameter(names[i], bounds[i])
                                                   : ast::GenericTypeParameter(names[i]));
        }
        return parameters;
    }
}
