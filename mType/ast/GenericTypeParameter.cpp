#include "GenericTypeParameter.hpp"
#include <cstddef>

namespace ast
{
    std::string GenericTypeParameter::toString() const
    {
        if (!hasConstraints())
        {
            return name;
        }
        std::string text;
        for (size_t i = 0; i < constraints.size(); ++i)
        {
            text += (i > 0 ? ", " : "") + name + " extends " + constraints[i];
        }
        return text;
    }
}
