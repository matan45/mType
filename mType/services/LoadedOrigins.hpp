#pragma once
#include <string>
#include "../environment/registry/DefinitionOrigin.hpp"
#include "../vm/bytecode/BytecodeProgram.hpp"

namespace services
{
    /**
     * MYT-718: the origin of a class or interface that a loaded program
     * declares. `library` is the program's library name, empty for the main
     * program.
     */
    class LoadedOrigins
    {
    public:
        using DefinitionOrigin = runtimeTypes::klass::DefinitionOrigin;
        using BytecodeProgram = vm::bytecode::BytecodeProgram;

        static DefinitionOrigin ofClass(const std::string& library, const BytecodeProgram& program,
                                        const BytecodeProgram::ClassMetadata& metadata);
        static DefinitionOrigin ofInterface(const std::string& library,
                                            const BytecodeProgram::InterfaceMetadata& metadata);
    };
}
