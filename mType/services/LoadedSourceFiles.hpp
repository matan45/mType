#pragma once

#include <string>
#include "../vm/bytecode/BytecodeProgram.hpp"

namespace services
{
    /**
     * @brief MYT-556: the source file of a class loaded from a .mtc or
     * .mtcLib (Class.getSourceFile())
     *
     * No format records the file a class was declared in (MYT-58 owns that);
     * the debug locations of its code do: the first located instruction of
     * its first constructor or method with code (the function its link name
     * names, else a short window from its start offset), else the location
     * of one of its annotations. Empty when nothing records one. Paths use
     * '/'. An interface has no code: its metadata names the file.
     */
    class LoadedSourceFiles
    {
    public:
        using Program = vm::bytecode::BytecodeProgram;

        static std::string ofClass(const Program& program, const Program::ClassMetadata& metadata);
    };
}
