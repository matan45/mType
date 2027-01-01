#pragma once

// Main GC header - includes all GC components
#include "GCConfig.hpp"
#include "GCStats.hpp"
#include "GCTracker.hpp"
#include "SuspectBuffer.hpp"
#include "CycleDetector.hpp"
#include "GCCoordinator.hpp"
#include "WriteBarrier.hpp"

namespace gc
{
    /**
     * @brief Global GC coordinator singleton
     *
     * Provides a single GC coordinator instance for the entire application.
     * This is used by write barriers and object allocation hooks.
     */
    class GC
    {
    private:
        static std::unique_ptr<GCCoordinator> coordinator;
        static bool initialized;

    public:
        /**
         * @brief Initialize the global GC coordinator
         *
         * Call this once at application startup (e.g., in VirtualMachine constructor).
         */
        static void initialize();

        /**
         * @brief Shutdown the global GC coordinator
         *
         * Call this at application shutdown only (MYT-629): the coordinator
         * and tracker are shared by every interpreter of the process. A live
         * VirtualMachine is no longer a root owner afterwards, and one built
         * later starts a new coordinator.
         */
        static void shutdown();

        /**
         * @brief Get the global GC coordinator
         *
         * Returns nullptr if not initialized.
         */
        static GCCoordinator* get();

        /**
         * @brief Check if GC is initialized
         */
        static bool isInitialized();

        /**
         * @brief Convenience: Register an object allocation
         */
        template<typename T>
        static void registerAllocation(std::shared_ptr<T> object, config::GCObjectType type)
        {
            if (coordinator)
            {
                coordinator->onAllocation(object, type);
            }
        }

        /**
         * @brief Convenience: Notify of reference count decrement
         */
        static void onRefCountDecrement(void* object);

        /**
         * @brief Convenience: a lambda, or the variables lambdas share, lost an owner
         */
        template<typename T>
        static void noteCandidate(const std::shared_ptr<T>& object, config::GCObjectType type)
        {
            if (auto* collector = get())
            {
                collector->noteCandidate(object, type);
            }
        }

        /**
         * @brief Convenience: Maybe trigger collection
         */
        static void maybeCollect();

        /**
         * @brief Convenience: Force collection
         * @return false when it did not run: the collector is not initialized,
         *         or a collection is in progress
         */
        static bool forceCollect();

        /**
         * @brief Print GC statistics to stdout
         */
        static void printStats();

        /**
         * @brief Get GC statistics
         */
        static const GCStats* getStats();

        /**
         * @brief Reset GC state between runs (for test isolation)
         *
         * The coordinator and the tracker are shared by every interpreter of
         * the process, so what is reset depends on who is alive (MYT-641):
         * - no interpreter alive: tracked objects, suspects, statistics and
         *   collection thresholds;
         * - an interpreter alive (a VirtualMachine is registered as a root
         *   owner): statistics and thresholds, and the entries of objects
         *   that are already dead. Its live tracked objects and suspects are
         *   kept, so its reference cycles stay collectable.
         */
        static void reset();
    };
}
