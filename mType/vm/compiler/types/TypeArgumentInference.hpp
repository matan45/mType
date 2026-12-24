#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include "../../bytecode/BytecodeProgram.hpp"
#include "../../../errors/SourceLocation.hpp"

namespace vm::compiler::types
{
    /**
     * The type arguments that a call without explicit ones gets from its
     * arguments: `id(new Int(5))` of `function <T> id(T v): T` is `id<Int>`.
     */
    class TypeArgumentInference
    {
    public:
        using Bindings = std::unordered_map<std::string, std::string>;

        // `argumentTypes` as the caller sees them, "" for one that is not
        // known. A type parameter that no argument binds is left out. Throws a
        // TypeException when two arguments give one type parameter two types.
        static Bindings fromArguments(const bytecode::BytecodeProgram::FunctionMetadata& function,
                                      const std::vector<std::string>& argumentTypes,
                                      const errors::SourceLocation& location);
    };
}
