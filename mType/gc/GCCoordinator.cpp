#include "GCCoordinator.hpp"
#include <chrono>
#include <cstddef>
#include <algorithm>
#include <limits>

namespace gc
{
    GCCoordinator::GCCoordinator()
        : suspects(std::make_unique<SuspectBuffer>())
        , detector(std::make_unique<CycleDetector>(GCTracker::getInstance(), *suspects))
    {
    }

    GCCoordinator::~GCCoordinator()
    {
        // Ensure no collection is in progress
        while (collectionInProgress.load())
        {
            // Spin wait - should be rare
        }
    }

    void GCCoordinator::addRootCollector(const void* owner, RootCollector collector)
    {
        removeRootCollector(owner);
        rootCollectors.emplace_back(owner, std::move(collector));
    }

    void GCCoordinator::removeRootCollector(const void* owner)
    {
        std::erase_if(rootCollectors, [owner](const auto& entry) { return entry.first == owner; });
    }

    std::vector<void*> GCCoordinator::collectRoots() const
    {
        std::vector<void*> roots;
        for (const auto& entry : rootCollectors)
        {
            if (!entry.second)
            {
                continue;
            }
            const std::vector<void*> ownerRoots = entry.second();
            roots.insert(roots.end(), ownerRoots.begin(), ownerRoots.end());
        }
        return roots;
    }

    void GCCoordinator::setReferenceVisitor(ReferenceVisitor visitor)
    {
        detector->setReferenceVisitor(std::move(visitor));
    }

    void GCCoordinator::onDeallocation(void* object)
    {
        if (!object) return;

        // Remove from suspect buffer if present
        suspects->removeSuspect(object);

        // Unregister from tracker
        GCTracker::getInstance().unregisterObject(object);

        stats.recordDeallocation();
    }

    void GCCoordinator::onRefCountDecrement(void* object)
    {
        if (!object || !enabled.load()) return;

        // Mark object as potential cycle root (purple)
        GCObjectHeader* header = GCTracker::getInstance().getHeader(object);
        if (header)
        {
            // Only add to suspects if not already buffered
            if (!header->buffered)
            {
                header->color = config::ObjectColor::PURPLE;
                header->buffered = suspects->addSuspect(object);
                newSuspects++;
                stats.suspectsAdded++;
            }
        }
    }

    void GCCoordinator::maybeCollect()
    {
        if (!enabled.load()) return;
        if (collectionInProgress.load()) return;

        if (shouldCollect())
        {
            performCollection(markingTime());
        }
    }

    std::chrono::milliseconds GCCoordinator::markingTime() const
    {
        return std::max(std::chrono::milliseconds(config::SUSPECT_MARKING_TIME_MS),
                        std::chrono::duration_cast<std::chrono::milliseconds>(lastFixedTime));
    }

    bool GCCoordinator::forceCollect()
    {
        return performCollection(std::nullopt);
    }

    bool GCCoordinator::shouldCollect() const
    {
        // Check allocation threshold (adaptive — scales with heap size and backoff)
        if (GCTracker::getInstance().getAllocationCount() >= currentAllocationThreshold)
        {
            return true;
        }

        // Check suspect buffer threshold (adaptive)
        if (newSuspects >= currentSuspectThreshold)
        {
            return true;
        }

        return lastLeftSuspects && isTurnOfLeftSuspects();
    }

    bool GCCoordinator::isTurnOfLeftSuspects() const
    {
        return lastWasWorthwhile ||
               std::chrono::steady_clock::now() - lastCollectionEnd >=
               lastCollectionTime * config::RUN_TIME_PER_UNFINISHED_COLLECTION;
    }

    bool GCCoordinator::performCollection(std::optional<std::chrono::milliseconds> markingTime)
    {
        // Set collection in progress flag
        bool expected = false;
        if (!collectionInProgress.compare_exchange_strong(expected, true))
        {
            return false;  // Another collection already in progress
        }

        // RAII guard ensures flag is always reset, even during stack unwinding
        struct CollectionGuard {
            std::atomic<bool>& flag;
            CollectionGuard(std::atomic<bool>& f) : flag(f) {}
            ~CollectionGuard() { flag = false; }
        } guard(collectionInProgress);

        // Collect roots from every live VM
        const std::vector<void*> roots = collectRoots();
        detector->setExternalRoots(roots);

        // Run cycle detection
        auto result = detector->collectCycles(markingTime);
        for (void* object : offered)
        {
            suspects->removeSuspect(object);
            GCTracker::getInstance().unregisterObject(object);
        }
        offered.clear();

        // Record statistics
        stats.recordCollection(
            result.cyclesFound,
            result.objectsCollected,
            static_cast<size_t>(result.duration.count()),
            result.completed
        );
        stats.overcounted += result.overcounted;

        // Cleanup dead objects (shared_ptr expired)
        GCTracker::getInstance().cleanupDeadObjects();

        noteEnd(result);
        return true;
    }

    void GCCoordinator::noteEnd(const CollectionResult& result)
    {
        lastWasWorthwhile = result.objectsCollected >= result.objectsScanned / config::LOOKED_AT_PER_GARBAGE;
        lastFixedTime = result.fixedTime;
        updateAdaptiveBackoff(result.objectsCollected);
        GCTracker::getInstance().resetAllocationCount();
        newSuspects = 0;
        lastLeftSuspects = !result.completed;
        lastCollectionTime = result.duration;
        lastCollectionEnd = std::chrono::steady_clock::now();
    }

    void GCCoordinator::updateAdaptiveBackoff(size_t objectsCollected)
    {
        if (objectsCollected == 0)
        {
            consecutiveEmptyCollections++;

            size_t backoffMultiplier = static_cast<size_t>(1)
                << std::min(consecutiveEmptyCollections, config::MAX_BACKOFF_EXPONENT);

            size_t trackedObjects = GCTracker::getInstance().getTotalTrackedObjects();
            size_t heapScale = std::max(static_cast<size_t>(1), trackedObjects / config::ALLOCATION_THRESHOLD);

            constexpr size_t MAX_THRESHOLD = std::numeric_limits<size_t>::max() / 2;
            size_t threshold = config::ALLOCATION_THRESHOLD;
            if (backoffMultiplier > 0 && threshold <= MAX_THRESHOLD / backoffMultiplier)
                threshold *= backoffMultiplier;
            else
                threshold = MAX_THRESHOLD;
            if (heapScale > 0 && threshold <= MAX_THRESHOLD / heapScale)
                threshold *= heapScale;
            else
                threshold = MAX_THRESHOLD;

            currentAllocationThreshold = threshold;
            currentSuspectThreshold = config::SUSPECT_THRESHOLD * backoffMultiplier;
        }
        else
        {
            consecutiveEmptyCollections = 0;
            currentAllocationThreshold = config::ALLOCATION_THRESHOLD;
            currentSuspectThreshold = config::SUSPECT_THRESHOLD;
        }

        const size_t newOnes =
            GCTracker::getInstance().getTotalTrackedObjects() / config::OBJECTS_IN_USE_PER_NEW_ONE;
        currentAllocationThreshold = std::max(currentAllocationThreshold, newOnes);
        currentSuspectThreshold = std::max(currentSuspectThreshold, newOnes);
    }

    void GCCoordinator::reset()
    {
        // Wait for any in-progress collection to complete
        while (collectionInProgress.load())
        {
            // Spin wait
        }

        if (rootCollectors.empty())
        {
            // No interpreter is alive: nothing tracked can still be reached
            // by a collection that matters. Forget it all.
            suspects->clear();
            GCTracker::getInstance().reset();
        }
        else
        {
            // MYT-641: the tracker is shared by every interpreter of the
            // process, and one is alive (it is a root owner). Forgetting its
            // objects would leave its reference cycles uncollected for the
            // rest of its life, so only entries of dead objects go. The
            // suspects stay too: a kept header still says `buffered`.
            GCTracker::getInstance().cleanupDeadObjects();
            GCTracker::getInstance().resetAllocationCount();  // counts toward the next collection
        }

        // Reset stats
        stats.reset();

        // Reset flags
        collectionInProgress = false;
        enabled = true;

        // Reset adaptive backoff
        newSuspects = 0;
        lastLeftSuspects = false;
        lastWasWorthwhile = false;
        lastFixedTime = {};
        consecutiveEmptyCollections = 0;
        currentAllocationThreshold = config::ALLOCATION_THRESHOLD;
        currentSuspectThreshold = config::SUSPECT_THRESHOLD;
    }
}
