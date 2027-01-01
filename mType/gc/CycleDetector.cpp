#include "CycleDetector.hpp"
#include <cstddef>
#include <cstdint>
#include "WriteBarrier.hpp"
#include <algorithm>
#include <cassert>
#include <stack>
#include <vector>

namespace gc
{
    CycleDetector::CycleDetector(GCTracker& tracker, SuspectBuffer& suspects)
        : tracker(tracker)
        , suspects(suspects)
    {
    }

    void CycleDetector::setReferenceVisitor(ReferenceVisitor visitor)
    {
        referenceVisitor = std::move(visitor);
    }

    void CycleDetector::setExternalRoots(const std::vector<void*>& roots)
    {
        externalRoots = roots;
    }

    CollectionResult CycleDetector::collectCycles(std::optional<std::chrono::milliseconds> markingTime)
    {
        CollectionResult result;
        const auto startTime = std::chrono::steady_clock::now();

        resetState();
        const auto resetTime = std::chrono::steady_clock::now() - startTime;
        const auto postponed = markRoots(takeSuspects(), markingTime);
        assert(overcounted == 0 && "an owner was reported twice to the cycle collector");
        if (overcounted == 0)  // otherwise what looks like garbage may be in use
        {
            scanRoots();
            collectRoots();
        }

        result.objectsScanned = visited.size();
        result.objectsCollected = toFree.size();
        result.overcounted = overcounted;
        result.cyclesFound = toFree.empty() ? 0 : 1;  // Simplified: count as 1 if any cycles found
        result.completed = postponed.empty();
        result.fixedTime = std::chrono::duration_cast<std::chrono::microseconds>(resetTime + longestWalk);
        result.duration = std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - startTime);

        breakCollectedCycles();
        forgetMet();
        keepSuspects(postponed);
        return result;
    }

    // What the last collection left comes first, so that nothing waits for
    // ever. Of the new ones the newest comes first: in a structure that grows
    // at its head, it reaches the others, and they need no walk of their own.
    std::vector<void*> CycleDetector::takeSuspects()
    {
        auto taken = suspects.extractSuspects();
        const auto left = static_cast<std::ptrdiff_t>(std::min(leftSuspects, taken.size()));
        std::reverse(taken.begin() + left, taken.end());
        return taken;
    }

    // Break reference cycles by clearing all fields in collected objects
    // IMPORTANT: We must keep all objects alive while clearing to avoid
    // destroying objects while still iterating. We do this by first collecting
    // shared_ptrs to all objects, then clearing fields.
    void CycleDetector::breakCollectedCycles()
    {
        // First, get shared_ptrs to keep all objects alive during clearing
        // Use a vector of pairs to track which objects we successfully locked
        std::vector<std::pair<void*, std::shared_ptr<void>>> liveRefs;
        liveRefs.reserve(toFree.size());
        for (void* obj : toFree)
        {
            auto sharedPtr = tracker.getSharedPtr(obj);
            if (sharedPtr)
            {
                liveRefs.push_back({obj, sharedPtr});
            }
            else
            {
                // Object already destroyed - just unregister it from tracker
                tracker.unregisterObject(obj);
            }
        }

        // Now clear all fields - ONLY on objects we successfully locked
        // This prevents use-after-free on already-destroyed objects
        for (const auto& [obj, sharedPtr] : liveRefs)
        {
            GCObjectHeader* header = tracker.getHeader(obj);
            if (header)
            {
                breakReferences(obj, header->type);
            }
        }

        // liveRefs goes out of scope here, allowing objects to be destroyed
        liveRefs.clear();

        // Unregister remaining objects (those we managed to lock above)
        // Note: Objects whose weak_ptrs expired were already unregistered above
        for (void* obj : toFree)
        {
            // Check if still registered (might have been unregistered above)
            if (tracker.getHeader(obj))
            {
                tracker.unregisterObject(obj);
            }
        }
    }

    void CycleDetector::keepSuspects(const std::vector<void*>& postponed)
    {
        for (void* obj : postponed)
        {
            // Without a header it was collected with the others.
            GCObjectHeader* header = tracker.getHeader(obj);
            if (!header) continue;

            header->color = config::ObjectColor::PURPLE;
            header->buffered = suspects.addSuspect(obj);
        }
        leftSuspects = suspects.size();
    }

    std::vector<void*> CycleDetector::markRoots(const std::vector<void*>& suspectList,
                                                std::optional<std::chrono::milliseconds> markingTime)
    {
        const auto startTime = std::chrono::steady_clock::now();
        longestWalk = {};
        const auto isTimeUp = [&]() {
            return markingTime && std::chrono::steady_clock::now() - startTime - longestWalk >= *markingTime;
        };

        std::vector<void*> postponed;
        for (void* obj : suspectList)
        {
            GCObjectHeader* header = tracker.getHeader(obj);
            if (!header) continue;

            header->buffered = false;
            // Only process purple (potential cycle root) objects
            if (header->color != config::ObjectColor::PURPLE) continue;

            // One is taken in any case, so that every collection gets on.
            if (!postponed.empty() || (!roots.empty() && isTimeUp()))
            {
                postponed.push_back(obj);
                continue;
            }
            walkFrom(obj);
            roots.push_back(obj);
        }

        // Mark external roots as black (definitely reachable)
        for (void* obj : externalRoots)
        {
            GCObjectHeader* header = tracker.getHeader(obj);
            if (header)
            {
                scanBlack(obj);
            }
        }

        return postponed;
    }

    void CycleDetector::walkFrom(void* suspect)
    {
        const auto startTime = std::chrono::steady_clock::now();
        markGray(suspect);
        longestWalk = std::max(longestWalk, std::chrono::steady_clock::now() - startTime);
    }

    void CycleDetector::scanRoots()
    {
        for (void* root : roots)
        {
            scan(root);
        }
    }

    void CycleDetector::collectRoots()
    {
        for (void* root : roots)
        {
            collectWhite(root);
        }
    }

    void CycleDetector::markGray(void* object)
    {
        if (!object) return;

        std::stack<void*> workStack;
        workStack.push(object);

        while (!workStack.empty())
        {
            void* current = workStack.top();
            workStack.pop();

            if (!current) continue;

            GCObjectHeader* header = tracker.getHeader(current);
            if (!header) continue;

            if (header->color != config::ObjectColor::GRAY)
            {
                header->color = config::ObjectColor::GRAY;
                visited.insert(current);

                // Release this object's references to its children (per
                // bridge, see releaseEdge) and queue them
                forEachReference(current, [this, &workStack](const Edge& edge) {
                    void* child = edge.object;
                    if (!child) return;

                    GCObjectHeader* childHeader = headerOf(edge);
                    if (childHeader)
                    {
                        if (releaseEdge(edge) && --childHeader->virtualRefCount < 0 && tracker.isObjectAlive(child))
                        {
                            overcounted++;
                        }
                        workStack.push(child);
                    }
                });
            }
        }
    }

    void CycleDetector::scan(void* object)
    {
        if (!object) return;

        std::stack<void*> workStack;
        workStack.push(object);

        while (!workStack.empty())
        {
            void* current = workStack.top();
            workStack.pop();

            if (!current) continue;

            GCObjectHeader* header = tracker.getHeader(current);
            if (!header) continue;

            if (header->color == config::ObjectColor::GRAY)
            {
                if (header->virtualRefCount > 0)
                {
                    // Object is reachable from outside the cycle
                    scanBlack(current);
                }
                else
                {
                    // Object is only reachable through the cycle - mark as garbage
                    header->color = config::ObjectColor::WHITE;

                    forEachReference(current, [&workStack](const Edge& edge) {
                        if (!edge.object) return;
                        workStack.push(edge.object);
                    });
                }
            }
        }
    }

    void CycleDetector::scanBlack(void* object)
    {
        if (!object) return;

        std::stack<void*> workStack;
        workStack.push(object);

        while (!workStack.empty())
        {
            void* current = workStack.top();
            workStack.pop();

            if (!current) continue;

            GCObjectHeader* header = tracker.getHeader(current);
            if (!header) continue;

            if (header->color != config::ObjectColor::BLACK)
            {
                header->color = config::ObjectColor::BLACK;

                forEachReference(current, [this, &workStack](const Edge& edge) {
                    void* child = edge.object;
                    if (!child) return;

                    GCObjectHeader* childHeader = tracker.getHeader(child);
                    if (childHeader)
                    {
                        if (retainEdge(edge))
                        {
                            childHeader->virtualRefCount++;
                        }

                        if (childHeader->color != config::ObjectColor::BLACK)
                        {
                            workStack.push(child);
                        }
                    }
                });
            }
        }
    }

    void CycleDetector::collectWhite(void* object)
    {
        if (!object) return;

        std::stack<void*> workStack;
        workStack.push(object);

        while (!workStack.empty())
        {
            void* current = workStack.top();
            workStack.pop();

            if (!current) continue;

            GCObjectHeader* header = tracker.getHeader(current);
            if (!header) continue;

            if (header->color == config::ObjectColor::WHITE && !header->buffered)
            {
                header->color = config::ObjectColor::BLACK;
                header->cycleCount++;

                forEachReference(current, [&workStack](const Edge& edge) {
                    if (!edge.object) return;
                    workStack.push(edge.object);
                });

                // Mark for collection
                toFree.insert(current);
            }
        }
    }

    GCObjectHeader* CycleDetector::headerOf(const Edge& edge)
    {
        if (edge.lambda) return meet(*edge.lambda, config::GCObjectType::BYTECODE_LAMBDA);
        if (edge.frame) return meet(*edge.frame, config::GCObjectType::SHARED_FRAME);
        return tracker.getHeader(edge.object);
    }

    template <typename T>
    GCObjectHeader* CycleDetector::meet(const std::shared_ptr<T>& object, config::GCObjectType type)
    {
        GCObjectHeader* known = tracker.getHeader(object.get());
        if (known && tracker.isObjectAlive(object.get())) return known;

        tracker.registerObject(object, type);
        met.push_back(object.get());
        GCObjectHeader* header = tracker.getHeader(object.get());
        header->color = config::ObjectColor::BLACK;
        header->virtualRefCount = static_cast<int32_t>(object.use_count());
        return header;
    }

    void CycleDetector::forgetMet()
    {
        for (void* object : met) tracker.unregisterObject(object);
        met.clear();
    }

    // A direct shared_ptr owner is one use_count unit. A Value bridge is one
    // unit too, however many Values share it, and is released only when every
    // one of its references has been seen from inside the candidate set.
    bool CycleDetector::releaseEdge(const Edge& edge)
    {
        if (!edge.bridge) return true;
        auto [it, inserted] = bridgeRemaining.try_emplace(edge.bridge, edge.bridgeRefs);
        if (it->second == 0)
        {
            overcounted++;
            return false;
        }
        return --it->second == 0;
    }

    bool CycleDetector::retainEdge(const Edge& edge)
    {
        if (!edge.bridge) return true;
        auto it = bridgeRemaining.find(edge.bridge);
        // Never released (an edge from an object markGray did not visit):
        // count it, as before, which only errs towards keeping the child.
        if (it == bridgeRemaining.end()) return true;
        return it->second++ == 0;
    }

    void CycleDetector::forEachReference(void* object, std::function<void(const Edge&)> callback)
    {
        if (referenceVisitor)
        {
            // CRITICAL: Only visit references if object is still alive
            // Otherwise we'd be accessing freed memory (use-after-free)
            if (tracker.isObjectAlive(object))
            {
                referenceVisitor(object, callback);
            }
        }
    }

    void CycleDetector::resetState()
    {
        roots.clear();
        toFree.clear();
        visited.clear();
        bridgeRemaining.clear();
        overcounted = 0;

        // Reset virtual refcounts to CURRENT refcounts for Bacon algorithm
        // The callback receives the current use_count() from weak_ptr
        tracker.forEachTrackedObject([](void* ptr, GCObjectHeader& header, long currentRefCount) {
            header.virtualRefCount = static_cast<int32_t>(currentRefCount);

            if (header.color == config::ObjectColor::WHITE ||
                header.color == config::ObjectColor::GRAY)
            {
                header.color = config::ObjectColor::BLACK;
            }
        });
    }
}
