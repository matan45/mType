#pragma once
#include <string>

namespace vm::runtime::utils
{
    // MYT-752: the type argument nobody knows: code whose T nothing binds makes
    // a "Box<*>" with `new Box<T>()`. No type has the name, so it is not taken
    // for a class that is called T.
    inline constexpr const char* UNKNOWN_TYPE_ARGUMENT = "*";

    // "*", "Box<*>", "*[]".
    inline bool namesUnknownArgument(const std::string& typeName)
    {
        return typeName.find(UNKNOWN_TYPE_ARGUMENT) != std::string::npos;
    }
}
