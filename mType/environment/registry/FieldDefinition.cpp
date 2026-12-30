#include "FieldDefinition.hpp"
#include <cstdint>
#include <string>
#include "../../value/ValueShim.hpp"

namespace runtimeTypes::klass
{
    Value FieldDefinition::getInitialValue() const
    {
        if (!isVoid(value)) return value;
        switch (type)
        {
            case ValueType::INT: return static_cast<int64_t>(0);
            case ValueType::FLOAT: return 0.0;
            case ValueType::BOOL: return false;
            case ValueType::STRING: return std::string();
            default: return nullptr;
        }
    }
}
