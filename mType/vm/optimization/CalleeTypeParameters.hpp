#pragma once
#include "../bytecode/BytecodeProgram.hpp"

namespace vm::optimization
{
    /**
     * MYT-621: whether a creation names a type parameter of the function it is
     * in: `new Box<T>()` or `new T[n][m]` in a method of Holder<T> or in a generic
     * method. The name is bound at run time against the top call frame. An
     * inlined body has no frame of its own (the MYT-601 hazard), so the
     * caller's bindings would be used and the object would record the caller's
     * T: `isClassOf Box<Int>` and casts on it answered for the wrong type.
     */
    class CalleeTypeParameters
    {
    public:
        // True also when the callee's class is not in `program`, where its
        // type parameters cannot be read, and the creation names a type that
        // could be one.
        static bool namedBy(const bytecode::BytecodeProgram& program,
                            const bytecode::BytecodeProgram::FunctionMetadata& callee,
                            const bytecode::BytecodeProgram::Instruction& creation);
    };
}
