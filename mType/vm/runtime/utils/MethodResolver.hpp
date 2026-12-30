#pragma once
#include <string>
#include <cstddef>
#include <vector>
#include "../../bytecode/BytecodeProgram.hpp"

namespace vm::runtime { class ExecutionContext; class VirtualMachine; }

namespace vm::runtime::utils
{
    /**
     * Result of resolving a method's bytecode across the main program
     * and any loaded library programs.
     *
     * program / programIndex identify which BytecodeProgram owns the
     * returned funcMetadata — callers that push a CallFrame for the
     * call must carry both so the frame restores context.program on
     * return (see ControlFlowExecutor return-handling).
     */
    struct MethodResolution
    {
        const bytecode::BytecodeProgram::FunctionMetadata* funcMetadata = nullptr;
        const bytecode::BytecodeProgram* program = nullptr;
        size_t programIndex = 0;
        // The name that was asked for.
        std::string qualifiedName;
    };

    /**
     * Finds the function of a method by its full name ("Bag::put/Apple"), in
     * the caller's program and then in each loaded library program.
     *
     * On success the result carries the owning program (pointer + index).
     * funcMetadata is nullptr when no program has the function: Object's own
     * methods are native. Another overload is never taken in its place.
     */
    class MethodResolver
    {
    public:
        // ExecutionContext-based overload used by interpreter paths. Preserves
        // the caller's current frame programIndex as the default when the
        // method is found in context.program. `vm` supplies the loaded-program
        // catalog for library dispatch.
        static MethodResolution resolve(
            const std::string& qualifiedName,
            const ExecutionContext& context,
            const VirtualMachine& vm);

        // Raw-pointer overload used by JIT runtime helpers that only hold
        // JitContext + the VM's loadedPrograms vector. currentProgramIndex
        // seeds the default result when the method is found in currentProgram.
        static MethodResolution resolve(
            const std::string& qualifiedName,
            const bytecode::BytecodeProgram* currentProgram,
            const std::vector<const bytecode::BytecodeProgram*>* loadedPrograms,
            size_t currentProgramIndex);
    };
}
