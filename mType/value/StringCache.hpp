#pragma once

#include "../value/ObjectInstance.hpp"
#include "InternedString.hpp"
#include <cstddef>
#include <deque>
#include <memory>
#include <string>
#include <unordered_map>

namespace value
{
    // MYT-272: cache wrapper layer for `String` ObjectInstances. The
    // underlying string content is already deduplicated by StringPool;
    // this cache adds a per-id wrapper-instance layer on top, so
    // `new String("foo")` returns the same ObjectInstance across calls.
    //
    // Eligibility:
    //   - empty string ("") is cached as a singleton (StringPool excludes
    //     len < MIN_INTERN_LENGTH, so its id can't be used as a key).
    //   - non-empty strings cache iff StringPool agrees to intern them
    //     (in-range length); cache key is the interned poolId. MYT-629: the
    //     entry holds the InternedString, so the pool entry and its id live
    //     as long as the cache entry. The handle used to be a local of
    //     getString: a string nobody else held left the pool on return, the
    //     next call interned it under a new id and missed, and the cache
    //     filled with dead ids.
    //   - cap at kMaxEntries with FIFO eviction when full so unbounded
    //     workloads don't grow the wrapper cache without bound.
    //
    // String is a `value class`, so identity reuse is safe.
    //
    // Threading: assumes the single-threaded VM contract — `cache_`,
    // `insertOrder_`, and `emptyInstance_` are mutated without
    // synchronization. If async work is ever scheduled to a worker pool,
    // gate population behind a mutex.
    class StringCache
    {
    public:
        static std::shared_ptr<runtimeTypes::klass::ObjectInstance> getString(
            const std::string& value,
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> stringClassDef);

        static void initialize();
        static void clear();

        static constexpr size_t kMaxEntries = 256;

    private:
        StringCache() = default;
        static StringCache& getInstance();

        static std::shared_ptr<runtimeTypes::klass::ObjectInstance> createCachedString(
            const std::string& value,
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> stringClassDef);

        std::shared_ptr<runtimeTypes::klass::ObjectInstance> emptyInstance_;
        struct Entry
        {
            InternedString key;
            std::shared_ptr<runtimeTypes::klass::ObjectInstance> box;
        };
        std::unordered_map<size_t, Entry> cache_;
        std::deque<size_t> insertOrder_;
        bool initialized_ = false;
    };
}
