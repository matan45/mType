#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>

namespace vm::bytecode
{
    // MYT-719: an instruction of one program: the program's id
    // (BytecodeProgram::id, never reused) and the instruction's offset in it.
    // The VM's tables of inline caches, type feedback, loop profiles and OSR
    // code are keyed by it, because one VM runs the main program and its
    // libraries, whose offsets overlap. Made by BytecodeProgram::siteKey.
    struct SiteKey
    {
        uint64_t value;

        constexpr SiteKey(uint32_t programId, size_t offset)
            : value((static_cast<uint64_t>(programId) << 32) | static_cast<uint32_t>(offset))
        {
        }

        constexpr uint32_t programId() const { return static_cast<uint32_t>(value >> 32); }
        constexpr size_t offset() const { return static_cast<uint32_t>(value); }
        constexpr bool operator==(const SiteKey& other) const { return value == other.value; }
    };

    struct SiteKeyHash
    {
        size_t operator()(const SiteKey& key) const { return std::hash<uint64_t>{}(key.value); }
    };
}
