#pragma once

#include <cstdint>

namespace reflection
{
    /**
     * @brief MYT-540: the layout of a reflection id (handle)
     *
     * id = epoch << 32 | serial. A ReflectionContext takes a fresh epoch from
     * the process-wide epoch source when it is created and on every reset, and
     * numbers its handles from serial 1 within the epoch. Epochs stay below
     * 2^31, so an id is always positive: never 0 (the .mt wrappers' "null")
     * and never -1 ("not found"). mType `int` is 64-bit, so ids pass through
     * scripts unchanged; C++ code must keep them in int64_t.
     */
    struct ReflectionId
    {
        static constexpr uint32_t MAX_EPOCH = 0x7FFFFFFFu;
        static constexpr uint32_t MAX_SERIAL = 0xFFFFFFFEu;

        static constexpr int64_t make(uint32_t epoch, uint32_t serial)
        {
            return static_cast<int64_t>((static_cast<uint64_t>(epoch) << 32) | serial);
        }

        static constexpr uint32_t epochOf(int64_t id)
        {
            return static_cast<uint32_t>(static_cast<uint64_t>(id) >> 32);
        }

        static constexpr uint32_t serialOf(int64_t id)
        {
            return static_cast<uint32_t>(static_cast<uint64_t>(id) & 0xFFFFFFFFu);
        }
    };

    static_assert(ReflectionId::make(1, 1) > 0, "ids are positive");
    static_assert(ReflectionId::make(ReflectionId::MAX_EPOCH, ReflectionId::MAX_SERIAL) > 0, "ids are positive");
    static_assert(ReflectionId::epochOf(ReflectionId::make(7, 9)) == 7, "epoch round trip");
    static_assert(ReflectionId::serialOf(ReflectionId::make(7, 9)) == 9, "serial round trip");
}
