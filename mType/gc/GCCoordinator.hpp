#pragma once

#include <memory>
#include <cstddef>
#include <atomic>
#include <chrono>
#include <functional>
#include <optional>
#include <utility>
#include <vector>
#include "GCTracker.hpp"
#include "SuspectBuffer.hpp"
#include "CycleDetector.hpp"
#include "GCStats.hpp"

namespace gc
{
    /**
     * @brief Main garbage collection coordinator
     *
     * Integrates with VirtualMachine to:
     * - Track allocations of GC-managed objects
     * - Trigger collections at safe points
     * - Coordinate cycle detection
     * - Provide statistics and debugging
     *
     * Usage:
     *   1. Create coordinator instance
     *   2. Set reference visitor for object traversal
     *   3. Call onAllocation() when creating GC objects
     *   4. Call onRefCountDecrement() when refs decrease
     *   5. Call maybeCollect() periodically (e.g., every N instructions)
     */
    class GCCoordinator
    {
    public:
        // Function to collect root set from VM
        using RootCollector = std::function<std::vector<void*>()>;

        // Function to visit references from an object
        using ReferenceVisitor = CycleDetector::ReferenceVisitor;

    private:
        std::unique_ptr<SuspectBuffer> suspects;
        std::unique_ptr<CycleDetector> detector;

        std::atomic<bool> collectionInProgress{false};
        std::atomic<bool> enabled{true};

        GCStats stats;

        // What came since the last collection: those it left are old, and
        // would begin the next one at once.
        size_t newSuspects = 0;
        bool lastLeftSuspects = false;
        bool lastWasWorthwhile = false;
        std::chrono::steady_clock::time_point lastCollectionEnd;
        std::chrono::microseconds lastCollectionTime{0};
        std::chrono::microseconds lastFixedTime{0};

        // Adaptive backoff: when collections find nothing, back off exponentially
        size_t consecutiveEmptyCollections = 0;
        size_t currentAllocationThreshold = config::ALLOCATION_THRESHOLD;
        size_t currentSuspectThreshold = config::SUSPECT_THRESHOLD;

        // Callbacks for VM integration: one root collector per live owner.
        //
        // MYT-613: there was a single slot, taken by the most recently
        // constructed VirtualMachine and never released. With two
        // interpreters in a process, a collection used only the newer one's
        // roots (the older one's frame-owned raw objects were not roots), and
        // once the newer one was destroyed the slot held a dangling `this`.
        std::vector<std::pair<const void*, RootCollector>> rootCollectors;

        // What offerCandidate() was given for the collection that runs.
        std::vector<void*> offered;

    public:
        // For a root collector, when a collection begins: `object` may be part
        // of a garbage cycle. It is tracked for this collection only, so that
        // it costs nothing when it is made.
        template <typename T>
        void offerCandidate(const std::shared_ptr<T>& object, config::GCObjectType type)
        {
            GCTracker::getInstance().registerObject(object, type);
            onRefCountDecrement(object.get());
            offered.push_back(object.get());
        }

        // A lambda, or the variables lambdas share, lost an owner and has
        // others: it may be part of a garbage cycle. The collector knows it
        // from now on, until it dies. (Breaking a cycle drops owners too, but
        // of garbage.)
        template <typename T>
        void noteCandidate(const std::shared_ptr<T>& object, config::GCObjectType type)
        {
            if (!object || !enabled.load() || collectionInProgress.load()) return;
            GCTracker::getInstance().registerObject(object, type);
            onRefCountDecrement(object.get());
        }

        GCCoordinator();
        ~GCCoordinator();

        // Configuration
        // Registers `collector` for `owner` (replacing the owner's previous
        // one); every collection scans the roots of all registered owners.
        void addRootCollector(const void* owner, RootCollector collector);
        // Must be called before `owner` is destroyed.
        void removeRootCollector(const void* owner);
        size_t rootCollectorCount() const { return rootCollectors.size(); }
        // The roots of every registered owner.
        std::vector<void*> collectRoots() const;
        void setReferenceVisitor(ReferenceVisitor visitor);

        // Object lifecycle hooks
        template<typename T>
        void onAllocation(std::shared_ptr<T> object, config::GCObjectType type)
        {
            GCTracker::getInstance().registerObject(object, type);
            stats.recordAllocation();
        }

        void onDeallocation(void* object);
        void onRefCountDecrement(void* object);

        // Collection control
        void maybeCollect();           // Check if collection needed
        // Examines every suspect, however long that takes. False when nothing
        // was collected because a collection is in progress.
        bool forceCollect();
        void enable() { enabled = true; }
        void disable() { enabled = false; }
        bool isEnabled() const { return enabled.load(); }
        bool isCollecting() const { return collectionInProgress.load(); }

        // Statistics
        const GCStats& getStats() const { return stats; }
        GCStats& getStats() { return stats; }
        void resetStats() { stats.reset(); }

        // Tracker access
        GCTracker& getTracker() { return GCTracker::getInstance(); }

        // Reset GC state between runs (for test isolation). Statistics and
        // collection thresholds always; the tracked objects and suspects only
        // when no root owner is registered. While an interpreter is alive its
        // tracked objects are kept and only dead entries are dropped (MYT-641).
        void reset();

    private:
        bool performCollection(std::optional<std::chrono::milliseconds> markingTime);
        std::chrono::milliseconds markingTime() const;
        bool shouldCollect() const;
        bool isTurnOfLeftSuspects() const;
        void noteEnd(const CollectionResult& result);
        void updateAdaptiveBackoff(size_t objectsCollected);

        GCCoordinator(const GCCoordinator&) = delete;
        GCCoordinator& operator=(const GCCoordinator&) = delete;
    };
}
