#pragma once

#include <cstddef>

namespace value { class Value; }
namespace vm::bytecode { class BytecodeProgram; }

namespace vm::runtime
{
    class VirtualMachine;
}

namespace vm::runtime::utils
{
    /**
     * The THROW opcode's semantics, shared by the interpreter
     * (ExceptionExecutor::handleThrow) and function JIT (jit_throw_value,
     * MYT-625): checks that `exceptionValue` is an object whose class is or
     * extends Exception, writes its `stackTrace` field from the throw site
     * and the VM call stack, and throws errors::UserException located at
     * `instructionPointer` in `program`. An invalid value raises the same
     * RuntimeException the interpreter always raised.
     */
    [[noreturn]] void throwUserValue(const VirtualMachine& vm,
                                     const bytecode::BytecodeProgram* program,
                                     std::size_t instructionPointer,
                                     const value::Value& exceptionValue);

    /**
     * Throws an exception again that a finally block let wait (RETHROW). It
     * stays the one that was thrown: its `stackTrace` is not written again,
     * and its place is the first one there, or else `instructionPointer`'s.
     */
    [[noreturn]] void rethrowUserValue(const VirtualMachine& vm,
                                       const bytecode::BytecodeProgram* program,
                                       std::size_t instructionPointer,
                                       const value::Value& exceptionValue);
}
