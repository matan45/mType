#pragma once
#include <cstddef>
#include <cstdint>
#include "../../../value/ValueType.hpp"

namespace environment { class Environment; }
namespace vm::bytecode { class BytecodeProgram; }

namespace vm::runtime::utils
{
    /// DECLARE_VAR, shared by the interpreter and compiled code.
    class GlobalDeclaration
    {
    public:
        /// Declares the global named by the constant `nameIndex` with `value`.
        /// `typeIndex` is the constant that spells its declared type ("int",
        /// "Item?", "int[]"; "auto" when the compiler recorded none).
        static void declare(environment::Environment& env, const bytecode::BytecodeProgram& program,
                            size_t nameIndex, size_t typeIndex, bool isFinal, const value::Value& value);
    };
}
