#pragma once

#include <vector>
#include <cstddef>
#include <unordered_set>
#include <unordered_map>
#include <cstdint>
#include <functional>
#include <chrono>
#include <optional>
#include "GCConfig.hpp"
#include "GCEdge.hpp"
#include "GCTracker.hpp"
#include "SuspectBuffer.hpp"

namespace gc
{
    /**
     * @brief Result of a cycle collection operation
     */
    struct CollectionResult
    {
        size_t objectsScanned = 0;
        size_t cyclesFound = 0;
        size_t objectsCollected = 0;
        size_t overcounted = 0;  // see CycleDetector::overcounted
        std::chrono::microseconds duration{0};
        // The part that does not depend on the time it was given: a look at
        // every tracked object, and the longest walk from one suspect.
        std::chrono::microseconds fixedTime{0};
        bool completed = true;  // false if the time was up before every suspect was examined
    };

    /**
     * @brief Bacon-style synchronous cycle collector
     *
     * Implements a modified version of "Concurrent Cycle Collection in
     * Reference Counted Systems" by David F. Bacon and V.T. Rajan.
     *
     * Algorithm phases:
     * 1. MARK_ROOTS: Find potential cycle roots (purple objects)
     * 2. SCAN_ROOTS: Trace from roots, coloring white objects
     * 3. COLLECT_ROOTS: Identify and collect white (garbage) objects
     *
     * This implementation is synchronous. Its pause is bounded by the time it
     * takes suspects for: those it has taken are examined to the end, and the
     * others stay suspects for the next collection.
     */
    class CycleDetector
    {
    public:
        using Edge = GCEdge;

        // Function type for traversing object references
        using ReferenceVisitor = std::function<void(void* object, std::function<void(const Edge&)> callback)>;

    private:
        GCTracker& tracker;
        SuspectBuffer& suspects;

        // Reference traversal callback (set by coordinator)
        ReferenceVisitor referenceVisitor;

        // How many suspects at the front of the buffer are left from the last
        // collection.
        size_t leftSuspects = 0;
        std::chrono::steady_clock::duration longestWalk{0};

        // Working sets for collection
        std::vector<void*> roots;
        std::unordered_set<void*> toFree;
        std::unordered_set<void*> visited;
        // Per-bridge references not yet seen as internal edges (markGray
        // counts down, scanBlack counts back up). An object loses one unit of
        // its virtual count when a bridge reaches 0: only then are all of that
        // bridge's references internal to the candidate garbage.
        std::unordered_map<const void*, uint32_t> bridgeRemaining;
        // The lambdas and shared frames met by markGray, tracked until the
        // collection ends.
        std::vector<void*> met;
        // How often markGray was told of an owner when it had seen them all:
        // one was reported twice. It must not happen.
        size_t overcounted = 0;

    public:
        CycleDetector(GCTracker& tracker, SuspectBuffer& suspects);
        ~CycleDetector() = default;

        // Set the reference visitor callback
        void setReferenceVisitor(ReferenceVisitor visitor);

        // Takes suspects for `markingTime` and the longest walk from one of
        // them (all suspects without it), and collects the garbage found.
        CollectionResult collectCycles(std::optional<std::chrono::milliseconds> markingTime);

        // Root set for external reachability check
        void setExternalRoots(const std::vector<void*>& externalRoots);

    private:
        // Bacon algorithm phases
        std::vector<void*> takeSuspects();
        void walkFrom(void* suspect);
        // markRoots returns the suspects it had no time for
        std::vector<void*> markRoots(const std::vector<void*>& suspectList,
                                     std::optional<std::chrono::milliseconds> markingTime);
        void scanRoots();
        void collectRoots();

        void breakCollectedCycles();
        void keepSuspects(const std::vector<void*>& postponed);

        // Object operations
        void markGray(void* object);
        void scan(void* object);
        void scanBlack(void* object);
        void collectWhite(void* object);

        // Helpers
        // Where an edge leads; null for what the collector does not track.
        GCObjectHeader* headerOf(const Edge& edge);
        template <typename T>
        GCObjectHeader* meet(const std::shared_ptr<T>& object, config::GCObjectType type);
        void forgetMet();
        void forEachReference(void* object, std::function<void(const Edge&)> callback);
        bool releaseEdge(const Edge& edge);  // true when the child loses a unit
        bool retainEdge(const Edge& edge);   // true when the child regains one
        void resetState();

        // External roots (from VM stack, globals, etc.)
        std::vector<void*> externalRoots;

        CycleDetector(const CycleDetector&) = delete;
        CycleDetector& operator=(const CycleDetector&) = delete;
    };
}
