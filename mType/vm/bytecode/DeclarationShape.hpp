#pragma once
#include <cstdint>
#include "BytecodeProgram.hpp"

namespace vm::bytecode
{
    /**
     * MYT-718: what a class or interface declaration says, as a number: its
     * type parameters, parents and modifiers, and its members with their types,
     * modifiers and nullability. Two declarations of one name are taken for the
     * same one only when their shapes are equal. Type parameters count by
     * position; parameter names, annotations and code do not count, nor does
     * the order of an interface's methods (as in ast::utils::InterfaceShape).
     *
     * It is computed from the metadata a compiled program carries, which is the
     * same whether the class is being compiled or was loaded. Never 0.
     */
    class DeclarationShape
    {
    public:
        static uint64_t of(const BytecodeProgram::ClassMetadata& metadata);
        static uint64_t of(const BytecodeProgram::InterfaceMetadata& metadata);
    };
}
