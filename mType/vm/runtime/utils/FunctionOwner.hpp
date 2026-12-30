#pragma once
#include <cstddef>
#include <memory>
#include <string>
#include <vector>
#include "../../bytecode/BytecodeProgram.hpp"

namespace environment { class Environment; }

namespace vm::runtime::utils
{
    // MYT-719: the program a called script function belongs to. metadata is
    // nullptr when no loaded program defines it, also for a native.
    struct FunctionOwner
    {
        const bytecode::BytecodeProgram* program = nullptr;
        size_t programIndex = 0;
        const bytecode::BytecodeProgram::FunctionMetadata* metadata = nullptr;
    };

    // The function `name` that a call in `caller` (loaded program number
    // `callerIndex`) reaches: the caller's own, else the first loaded
    // program's, where a library's caller looks in the main program last
    // (MYT-718). When no program has one of that very name, a `?` inside a type
    // argument does not count. Interpreted and compiled calls both resolve with it.
    FunctionOwner findFunctionOwner(const std::string& name,
                                    const bytecode::BytecodeProgram* caller, size_t callerIndex,
                                    const std::vector<const bytecode::BytecodeProgram*>& loadedPrograms);

    // The IllegalStateException of a call whose function is gone: its plugin or
    // its library was unloaded, or the host did not register it.
    [[noreturn]] void throwFunctionNotFound(const std::string& name,
                                            const std::shared_ptr<environment::Environment>& env);
}
