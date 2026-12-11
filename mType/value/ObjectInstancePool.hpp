#pragma once

#include <memory>
#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

namespace runtimeTypes::klass
{
    class ObjectInstance;
    class ClassDefinition;
}

namespace value
{
    struct ObjectPoolStats
    {
        size_t totalAllocations = 0;
        size_t poolHits = 0;
        size_t poolMisses = 0;
        size_t poolReturns = 0;
        size_t poolDiscards = 0;
        size_t currentPoolSize = 0;
        size_t maxPoolSize = 0;

        double getHitRate() const
        {
            return totalAllocations > 0
                ? static_cast<double>(poolHits) / static_cast<double>(totalAllocations)
                : 0.0;
        }
    };

    /**
     * Per-class freelist allocator for ObjectInstance (MYT-171).
     *
     * Threading: there is no mutex. The interpreter loop and JIT-emitted code
     * share one thread; a caller on another thread must not use the pool
     * (MYT-629). When multi-threading lands, consider sharding buckets by
     * thread-local cache with a global overflow tier.
     *
     * Buckets are keyed by class definition and live as long as it does
     * (MYT-629): ~ClassDefinition calls onClassDestroyed, which destroys the
     * bucket's pooled slots. A host that reloads scripts or runs interpreter
     * after interpreter used to keep a bucket of up to DEFAULT_BUCKET_CAP
     * instances per dead class.
     *
     * Lifecycle: the pool stores live ObjectInstance objects (not raw memory)
     * in per-class freelists. acquire() pops one and calls reinitForRecycle to
     * re-bind it to the requested classDefinition and generic bindings; on a
     * miss it ::operator new + placement-news a fresh ObjectInstance. Either
     * way the result is wrapped in a shared_ptr with a custom deleter that
     * runs resetForRecycle (clears field state, releases child references,
     * keeps the unordered_map bucket arrays) and pushes the object back. The
     * second-to-Nth acquire on the same per-class slot therefore avoids the
     * unordered_map bucket-array allocation entirely.
     *
     * Discarded slots (when a bucket is at cap) are torn down with
     * ~ObjectInstance + ::operator delete.
     *
     * GC interaction: GCTracker holds weak_ptrs that expire when strong_count
     * hits zero (deleter runs); they are lazily swept by the next cycle
     * detector pass. shared_from_this is correctly re-armed by each new
     * shared_ptr we return — the enable_shared_from_this base's _M_weak_this
     * is overwritten by the shared_ptr constructor.
     *
     * The singleton is intentionally leaked at process exit so the deleter
     * never dereferences a destroyed pool when long-lived shared_ptrs
     * (e.g. cached boxed primitives) outlive other static-local objects.
     *
     * Why skipping ~ObjectInstance on pooled slots at exit is safe:
     * ObjectInstance has no explicit destructor — the compiler-generated one
     * only runs member destructors. By the time a slot lives in the pool,
     * resetForRecycle has already torn down all owning state: classDefinition
     * (.reset()), fieldValues / methodCache / genericTypeBindings / fieldVector
     * (.clear()), plus the gcRegistered flag. The only memory still attached
     * to a pooled slot is the unordered_map bucket arrays we deliberately keep
     * for reuse; leaking those at process exit is reclaimed by the OS. There
     * are NO side effects (GC deregistration, logging, file I/O, cycle-detector
     * notifications, etc.) in ~ObjectInstance — audited MYT-171 post-review.
     * If a future change adds a side-effecting destructor to ObjectInstance,
     * reconsider the exit leak: either run `clear()` on an atexit handler or
     * add explicit teardown semantics to the pool.
     */
    class ObjectInstancePool
    {
    public:
        static ObjectInstancePool& getInstance();

        std::shared_ptr<runtimeTypes::klass::ObjectInstance> acquire(
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef);

        std::shared_ptr<runtimeTypes::klass::ObjectInstance> acquire(
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef,
            const std::unordered_map<std::string, std::string>& genericBindings);

        // MYT-134: borrowed-pointer path for escape-analysis-promoted allocations.
        // Returns the bare ObjectInstance* (no shared_ptr wrap, no SlotDeleter) so
        // we pay zero atomic refcount ops during the object's lifetime. Caller
        // (NEW_STACK handler) must track the pointer in CallFrame::stackObjects
        // and call releaseRaw() at frame teardown. No GC registration — the
        // pointer cannot escape its enclosing frame by construction.
        runtimeTypes::klass::ObjectInstance* acquireRaw(
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef,
            const std::unordered_map<std::string, std::string>& genericBindings);

        void releaseRaw(runtimeTypes::klass::ObjectInstance* obj);

        ObjectPoolStats getGlobalStats() const;
        void clear();

        // MYT-629: called by ~ClassDefinition. Destroys the class's pooled
        // slots (reset objects that no longer reference it) and its bucket;
        // an instance released afterwards is destroyed, not pooled.
        static void onClassDestroyed(const runtimeTypes::klass::ClassDefinition* classDef) noexcept;
        void purgeClass(const runtimeTypes::klass::ClassDefinition* classDef) noexcept;
        size_t bucketCount() const noexcept { return pools.size(); }

        static constexpr size_t DEFAULT_BUCKET_CAP = 32;

    private:
        struct Bucket
        {
            std::vector<runtimeTypes::klass::ObjectInstance*> slots;
            ObjectPoolStats stats;
            size_t maxSize = DEFAULT_BUCKET_CAP;
        };

        struct SlotDeleter
        {
            ObjectInstancePool* pool;
            runtimeTypes::klass::ClassDefinition* classDef;
            void operator()(runtimeTypes::klass::ObjectInstance* p) const;
        };

        ObjectInstancePool() = default;
        ObjectInstancePool(const ObjectInstancePool&) = delete;
        ObjectInstancePool& operator=(const ObjectInstancePool&) = delete;

        runtimeTypes::klass::ObjectInstance* popOrNull(
            runtimeTypes::klass::ClassDefinition* classDef);
        void pushOrDestroy(runtimeTypes::klass::ClassDefinition* classDef,
                           runtimeTypes::klass::ObjectInstance* obj);

        std::unordered_map<runtimeTypes::klass::ClassDefinition*, Bucket> pools;
        ObjectPoolStats globalStats;
    };
}
