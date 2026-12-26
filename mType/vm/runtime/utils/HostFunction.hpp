#pragma once

#include <cstddef>
#include <string>
#include "../../bytecode/BytecodeProgram.hpp"

namespace vm::runtime::utils
{
    /**
     * The compiled function that a host, a plugin or a native names: "update",
     * or "update/float" where the program has several with as many parameters.
     * The name alone is an alias of the last of them, whatever it takes.
     */
    class HostFunction
    {
    public:
        // Null when the program has no function of that name (a native and a
        // method are none). Throws when the name means several, or when the
        // function takes another number of arguments.
        [[nodiscard]] static const bytecode::BytecodeProgram::FunctionMetadata* find(
            const bytecode::BytecodeProgram& program, const std::string& name, size_t argCount);
    };
}
