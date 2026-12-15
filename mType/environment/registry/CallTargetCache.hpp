#pragma once

#include <cstddef>
#include <cstdint>

namespace runtimeTypes::klass
{
    /**
     * @brief MYT-549: where a method's or constructor's compiled body was found
     *
     * One per MethodDefinition / ConstructorDefinition, filled by the VM the
     * first time an interop call (Method.invoke, ScriptAPI::callMethod,
     * createObject, plugins) resolves the definition to its bytecode, so the
     * next call skips the name lookups across the loaded programs.
     *
     * The types are opaque (void* / uint32_t) so mtype-core does not include
     * BytecodeProgram.hpp; VirtualMachine casts them back. `tag` is the VM's
     * program tag when the entry was filled: the VM changes its tag whenever
     * its set of programs changes (setProgram, a library loaded or unloaded,
     * reset for a rebuild), and an entry whose tag differs is never used. Tags
     * come from one process-wide counter, so an entry filled by another VM is
     * never taken for this one's. 0 = empty.
     */
    struct CallTargetCache
    {
        uint64_t tag = 0;
        const void* program = nullptr;   // const vm::bytecode::BytecodeProgram*
        const void* function = nullptr;  // const BytecodeProgram::FunctionMetadata*
        size_t programIndex = 0;         // index of `program` in the VM's loaded programs
        uint32_t frameName = UINT32_MAX; // FunctionNameHandle::id, interned on `program`
    };
}
