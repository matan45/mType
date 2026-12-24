#include "TypeParameterSpelling.hpp"
#include <algorithm>
#include <cctype>
#include "../../../environment/Environment.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::types
{
    bool TypeParameterSpelling::matches(const environment::Environment& environment, const std::string& name)
    {
        return name.length() == 1 && std::isupper(static_cast<unsigned char>(name[0])) &&
               !environment.findClass(name) && !environment.findInterface(name);
    }

    bool TypeParameterSpelling::isIn(const environment::Environment& environment, const std::string& typeName)
    {
        const auto names = ::types::TypeConversionUtils::typeIdentifiers(typeName);
        return std::any_of(names.begin(), names.end(),
                           [&environment](const std::string& name) { return matches(environment, name); });
    }
}
