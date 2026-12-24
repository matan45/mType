#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>
#include "../../../errors/SourceLocation.hpp"

namespace errors
{
    class ScriptException;
    class UserException;
}
namespace value { class Value; }
namespace vm::bytecode { class BytecodeProgram; }
namespace vm::runtime { class VirtualMachine; }

namespace vm::runtime::utils
{
    /**
     * MYT-743: where a VM is, for a stack trace and a diagnostic. The one
     * place that formats a call: "  at <function> (<place it was called
     * from>)", innermost first. A function's name is read in its own program
     * and the place in its caller's: a library's frames and its user's have
     * different instructions.
     */
    class FrameTrace
    {
    public:
        // At the instruction the VM runs.
        explicit FrameTrace(const VirtualMachine& vm);
        // At another one: compiled code does not move the VM's.
        FrameTrace(const VirtualMachine& vm, const bytecode::BytecodeProgram* program, std::size_t instruction);

        std::optional<errors::SourceLocation> place() const;
        std::vector<std::string> calls() const;

        // Gives an error raised without a place (a native function, an
        // operator) the VM's, and the calls when it has none yet. Nothing
        // when no script code runs.
        void describe(errors::ScriptException& error) const;

        // The same for a script exception, whose `stackTrace` field scripts
        // read. One raised by native code has an empty field.
        void describe(errors::UserException& thrown) const;

        // The calls of an exception no script code catches, for its diagnostic.
        // The frames are gone: they are read from its `stackTrace` field.
        static void reportUncaught(errors::UserException& thrown);

        // A `stackTrace` field: the place, then the calls.
        std::string text(const errors::SourceLocation& at) const;

        // The place in the `stackTrace` field of `exception`.
        static std::optional<errors::SourceLocation> thrownAt(const value::Value& exception);

    private:
        std::string call(std::size_t frame) const;

        const VirtualMachine& vm;
        const bytecode::BytecodeProgram* program;
        std::size_t instruction;
    };
}
