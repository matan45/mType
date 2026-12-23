#include "NullableSpelling.hpp"

namespace vm::compiler::types
{
    namespace
    {
        // The box class of a primitive type name; "" for any other type.
        std::string boxName(const std::string& typeName)
        {
            if (typeName == "int") return "Int";
            if (typeName == "float") return "Float";
            if (typeName == "bool") return "Bool";
            if (typeName == "string") return "String";
            return "";
        }
    }

    bool NullableSpelling::isPrimitive(const std::string& typeName)
    {
        return !boxName(typeName).empty();
    }

    std::string NullableSpelling::of(const std::string& typeName)
    {
        const std::string box = boxName(typeName);
        return box.empty() ? "'" + typeName + "?'" : "the box type '" + box + "?'";
    }
}
