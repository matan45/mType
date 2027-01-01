#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>
#include "../../gc/GC.hpp"

namespace tests::testSuite
{
    inline void requireCount(int64_t got, int64_t expected, const std::string& what)
    {
        if (got != expected)
            throw std::runtime_error(what + ": expected " + std::to_string(expected) + ", got " + std::to_string(got));
    }

    // What the collector has come to know and has collected since it was made.
    class CollectorCounts
    {
    public:
        CollectorCounts()
        {
            collect();
            before = now();
        }

        void requireMade(int64_t expected) const
        {
            requireCount(now().made - before.made, expected, "objects the collector was told of");
        }
        void requireCollected(int64_t expected) const
        {
            collect();
            requireCount(now().collected - before.collected, expected, "objects collected");
        }

        // Every collection checks that no owner is reported to it twice: that
        // would free an object in use.
        static void collect()
        {
            if (!gc::GC::forceCollect()) throw std::runtime_error("the collection should have run");
            requireCount(static_cast<int64_t>(gc::GC::getStats()->overcounted.load()), 0, "objects with too many owners");
        }

    private:
        struct Counts { int64_t made = 0; int64_t collected = 0; };

        static Counts now()
        {
            const auto* stats = gc::GC::getStats();
            return {static_cast<int64_t>(stats->totalAllocations.load()),
                    static_cast<int64_t>(stats->objectsCollected.load())};
        }

        Counts before;
    };
}
