#pragma once
#include <string>
#include <vector>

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
        // The array whose elements may be null: "'Apple?[]'", "'Int?[]'" for `int`.
        static std::string ofArray(const std::string& elementTypeName);
        // MYT-749: an `Int[]` is an `Int?[]` that holds no null, not the other
        // way round, at any depth: whether an array of type `source`, taken
        // for a `target`, may hold null where a `target` does not.
        static bool addsNullElements(std::string target, std::string source);
        // MYT-752: type arguments that take a null where `typeArguments` do not:
        // {"P<A,B>"} gives {"P<A?,B>"}, {"P<A,B?>"}, {"P<A,B>?"}, {"P<A?,B?>"},
        // and {"A[]"} gives {"A?[]"}, {"A[]?"}.
        static std::vector<std::vector<std::string>> takingNull(const std::vector<std::string>& typeArguments);
    };
}
