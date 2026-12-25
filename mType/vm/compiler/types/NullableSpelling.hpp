#pragma once
#include <string>

namespace vm::compiler::types
{
    /**
     * MYT-720: how a message tells the user to spell the nullable form of a
     * type: "'Apple?'" for a class, "the box type 'String?'" for `string`,
     * which cannot take a `?` (MT-E0005). Messages used to suggest `string?`.
     */
    class NullableSpelling
    {
    public:
        static bool isPrimitive(const std::string& typeName);
        static std::string of(const std::string& typeName);
        // MYT-749: an `Int[]` is an `Int?[]` that holds no null, not the other
        // way round, at any depth: whether an array of type `source`, taken
        // for a `target`, may hold null where a `target` does not.
        static bool addsNullElements(std::string target, std::string source);
    };
}
