#pragma once

#include <string>
#include <vector>
#include "../../../ast/GenericTypeParameter.hpp"

namespace vm::compiler::types
{
    // MYT-280: 1 when the type parameter `name` of the list may stand for a
    // nullable type (unbounded, or a nullable bound), 0 when it may not, -1
    // when the list does not declare it.
    int typeParamNullability(const std::vector<ast::GenericTypeParameter>& params, const std::string& name);
}
