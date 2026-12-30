#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>

namespace vm::jit
{
    // MYT-719: a function of one program (BytecodeProgram::id). Two loaded
    // programs can define functions of the same name, each compiled against
    // its own constant pool. The view form looks a key up without a copy of
    // the name.
    struct ProgramFunctionView
    {
        uint32_t programId;
        std::string_view name;
    };

    struct ProgramFunctionKey
    {
        uint32_t programId;
        std::string name;

        operator ProgramFunctionView() const { return {programId, name}; }
    };

    struct ProgramFunctionHash
    {
        using is_transparent = void;
        size_t operator()(const ProgramFunctionView& key) const
        {
            return std::hash<std::string_view>{}(key.name) ^ (static_cast<size_t>(key.programId) * 0x9E3779B1u);
        }
    };

    struct ProgramFunctionEqual
    {
        using is_transparent = void;
        bool operator()(const ProgramFunctionView& a, const ProgramFunctionView& b) const
        {
            return a.programId == b.programId && a.name == b.name;
        }
    };
}
