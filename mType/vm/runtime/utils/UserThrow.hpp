#pragma once

namespace value { class Value; }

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
     * extends Exception, writes its `stackTrace` field and throws
     * errors::UserException located at the instruction that runs. An invalid
     * value raises the same RuntimeException the interpreter always raised.
     */
    [[noreturn]] void throwUserValue(const VirtualMachine& vm, const value::Value& exceptionValue);

    /**
     * Throws an exception again that a finally block let wait (RETHROW). It
     * stays the one that was thrown: its `stackTrace` is not written again,
     * and its place is the first one there, or else the one of the
     * instruction that runs.
     */
    [[noreturn]] void rethrowUserValue(const VirtualMachine& vm, const value::Value& exceptionValue);
}
