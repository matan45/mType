#pragma once
#include <cstdint>
#include <string>
#include "../../value/ValueType.hpp"

namespace runtimeTypes::klass
{
    // What a static field holds until something is assigned to it. The same for
    // a class from source, from a .mtc and from a library.
    inline value::Value staticFieldDefault(value::ValueType type)
    {
        switch (type)
        {
        case value::ValueType::INT:    return static_cast<int64_t>(0);
        case value::ValueType::FLOAT:  return 0.0;
        case value::ValueType::STRING: return std::string();
        case value::ValueType::BOOL:   return false;
        default:                       return nullptr;
        }
    }
}
