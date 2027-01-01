#pragma once

#include <memory>
#include <cstddef>
#include <cstdint>
#include <unordered_set>
#include <unordered_map>
#include <atomic>
#include <functional>
#include "GCConfig.hpp"

namespace runtimeTypes::klass
{
    class ObjectInstance;
}

namespace vm::runtime
{
    struct BytecodeLambda;
}

namespace value
{
    class NativeArray;
    class FlatMultiArray;
    class SparseMultiArray;
    class PromiseValue;
}

namespace gc
{
    /**
     * @brief Metadata header for GC-tracked objects
     *
     * Stored alongside each GC-managed object to track its state
     * during cycle detection.
     */
    struct GCObjectHeader
    {
        config::ObjectColor color = config::ObjectColor::BLACK;
        config::GCObjectType type = config::GCObjectType::UNKNOWN;
        bool buffered = false; // Is this object in the suspect buffer?
        int32_t actualRefCount = 1; // Actual shared_ptr refcount at registration
        int32_t virtualRefCount = 0; // Virtual refcount for cycle detection
        uint32_t cycleCount = 0; // Number of times this object was in a cycle

        void reset()
        {
            color = config::ObjectColor::BLACK;
            buffered = false;
            virtualRefCount = actualRefCount;
        }
    };

    /**
     * @brief Central registry for all GC-managed objects
     *
     * Tracks all heap-allocated objects that can participate in reference cycles.
     * Uses a header map for metadata storage with minimal per-object overhead.
     *
     * THREADING MODEL:
     * The GC runs synchronously on the VM execution thread. The mutex protects
     * against concurrent allocations (e.g., during object creation while GC is
     * iterating), but callers of getHeader() must be aware that the returned
     * pointer is only valid while no other thread modifies the tracker's maps
     * (e.g., via unregisterObject or cleanupDeadObjects). This is safe because
     * cycle detection and collection run on the same thread that triggers them.
     */
    class GCTracker
    {
    private:
        // Object headers indexed by raw pointer
        std::unordered_map<void*, GCObjectHeader> objectHeaders;

        // Weak references to tracked objects for safe iteration
        std::unordered_map<void*, std::weak_ptr<void>> weakReferences;

        std::atomic<size_t> allocationCount{0};
        std::atomic<size_t> totalTrackedObjects{0};

    public:
        static GCTracker& getInstance();
        static void destroyInstance();

        // Object registration
        template <typename T>
        void registerObject(std::shared_ptr<T> obj, config::GCObjectType type)
        {
            if (!obj) return;

            void* rawPtr = obj.get();
            const auto [entry, isNew] = objectHeaders.try_emplace(rawPtr);
            auto& watched = weakReferences[rawPtr];
            if (!isNew && !watched.expired()) return;

            // The entry of a dead object stays until the next collection, and
            // the object pool or the allocator gives its address to another
            // one before that. The entry is that one's now. Its color and
            // `buffered` stay: the suspects may still hold the address.
            entry->second.type = type;
            entry->second.actualRefCount = static_cast<int32_t>(obj.use_count());
            watched = obj;
            if (isNew)
            {
                totalTrackedObjects++;
                allocationCount++;
            }
        }

        void unregisterObject(void* rawPtr);

        // Header access
        GCObjectHeader* getHeader(void* rawPtr);
        const GCObjectHeader* getHeader(void* rawPtr) const;

        // Check if object is still alive (weak_ptr valid)
        bool isObjectAlive(void* rawPtr) const;

        // Statistics
        size_t getAllocationCount() const { return allocationCount.load(); }
        size_t getTotalTrackedObjects() const { return totalTrackedObjects.load(); }
        void resetAllocationCount() { allocationCount = 0; }

        // Iteration for cycle detection (callback receives ptr, header, and current refcount)
        template <typename Func>
        void forEachTrackedObject(Func&& callback)
        {
            for (auto& [ptr, header] : objectHeaders)
            {
                // Get current refcount while we hold the lock
                long refCount = 0;
                auto it = weakReferences.find(ptr);
                if (it != weakReferences.end())
                {
                    refCount = it->second.use_count();
                }
                callback(ptr, header, refCount);
            }
        }

        // Get shared_ptr for an object (to keep it alive during GC operations)
        std::shared_ptr<void> getSharedPtr(void* rawPtr)
        {
            auto it = weakReferences.find(rawPtr);
            if (it != weakReferences.end())
            {
                return it->second.lock();
            }
            return nullptr;
        }

        // Get all tracked object pointers (for root scanning)
        std::vector<void*> getAllTrackedPointers() const;

        // Cleanup dead objects (weak_ptr expired)
        size_t cleanupDeadObjects();

        // Reset all GC state (for test isolation)
        void reset();

    private:
        GCTracker() = default;
        ~GCTracker() = default;
        GCTracker(const GCTracker&) = delete;
        GCTracker& operator=(const GCTracker&) = delete;
    };
}
