#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include "../../bytecode/BytecodeProgram.hpp"

namespace runtimeTypes::klass { class MethodDefinition; }

namespace vm::runtime::utils
{
    /**
     * @brief MYT-549: a method or constructor already resolved to its body
     *
     * What VirtualMachine::invokeResolved needs to run a call without looking
     * anything up by name: the program that holds the compiled body (and its
     * index in the VM's loaded programs, which the call frame carries so the
     * caller's program is restored on return), the body itself, and the frame
     * name interned on that program.
     *
     * A target is valid for the VM program tag it was resolved under
     * (VirtualMachine::isCurrent): loading or unloading a library, swapping
     * the main program or resetting the VM for a rebuild makes it stale, and
     * invokeResolved rejects it. Shared with the host's resolved method
     * handles (MYT-408).
     */
    struct ResolvedCallTarget
    {
        enum class Kind : uint8_t
        {
            Bytecode,            // run `function` in `program`
            NativeObjectMethod,  // Object's toString/equals/hashCode/getClass with no body
        };

        Kind kind = Kind::Bytecode;
        const bytecode::BytecodeProgram* program = nullptr;
        size_t programIndex = 0;
        const bytecode::BytecodeProgram::FunctionMetadata* function = nullptr;
        bytecode::FunctionNameHandle frameName{ bytecode::INVALID_FN_HANDLE };
        uint64_t programTag = 0;
        std::string definingClassName;
        std::string methodName;  // simple name; empty for a constructor
        bool isStatic = false;
        bool isAsync = false;
        // The `equals(Point)` that answers for Object's equals: it runs for an
        // argument that fits it only (EqualsOverload). Null for any other target.
        std::shared_ptr<runtimeTypes::klass::MethodDefinition> equalsOverload;
    };
}
