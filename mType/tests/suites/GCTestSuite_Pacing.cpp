#include "GCTestSuite.hpp"
#include <chrono>
#include <cstddef>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
#include "../../gc/GCCoordinator.hpp"

// Follow-up of MYT-746: when a collection begins, and what it looks at first.
// A program that kept a growing list spent its time in collections that began
// again and again, each with the same walk along the whole list.
namespace tests::testSuite
{
    using namespace testFramework;

    namespace
    {
        using Edge = gc::CycleDetector::Edge;
        constexpr auto UNKNOWN = gc::config::GCObjectType::UNKNOWN;

        struct Node
        {
            std::shared_ptr<Node> next;
        };

        void visitNext(void* object, const std::function<void(const Edge&)>& visit)
        {
            if (const auto* next = static_cast<Node*>(object)->next.get()) visit({const_cast<Node*>(next)});
        }

        void require(bool condition, const std::string& message)
        {
            if (!condition) throw std::runtime_error(message);
        }

        // A list that grows at its head: each node was a suspect, as the
        // variable with the head went on to the next one.
        struct GrowingList
        {
            std::vector<std::shared_ptr<Node>> nodes;

            std::shared_ptr<Node> grow()
            {
                auto node = std::make_shared<Node>();
                if (!nodes.empty()) node->next = nodes.back();
                nodes.push_back(node);
                return node;
            }
            // Not one in the destructor of the other.
            ~GrowingList()
            {
                while (!nodes.empty())
                {
                    nodes.back()->next = nullptr;
                    nodes.pop_back();
                }
            }
        };

        void checkNewestSuspectComesFirst()
        {
            GrowingList list;
            gc::SuspectBuffer suspects;
            gc::CycleDetector detector(gc::GCTracker::getInstance(), suspects);
            detector.setReferenceVisitor(visitNext);
            for (int round = 0; round < 2; ++round)
            {
                for (int i = 0; i < 100; ++i)
                {
                    const auto node = list.grow();
                    gc::GCTracker::getInstance().registerObject(node, UNKNOWN);
                    auto* header = gc::GCTracker::getInstance().getHeader(node.get());
                    header->color = gc::config::ObjectColor::PURPLE;
                    header->buffered = suspects.addSuspect(node.get());
                }
                const auto result = detector.collectCycles(std::chrono::milliseconds(0));
                require(result.completed, "the walk from the head of the list should have reached every suspect");
                require(result.objectsCollected == 0, "the list is in use");
            }
        }

        void checkCollectionsOfAGrowingList()
        {
            constexpr size_t COUNT = 200000;
            GrowingList list;
            gc::GCCoordinator coordinator;
            coordinator.setReferenceVisitor(visitNext);
            for (size_t i = 0; i < COUNT; ++i)
            {
                const auto node = list.grow();
                coordinator.onAllocation(node, UNKNOWN);
                coordinator.onRefCountDecrement(node.get());
                if (i % 10 == 0) coordinator.maybeCollect();
            }
            const auto& stats = coordinator.getStats();
            require(stats.totalCollections >= 3, "the list should have been looked at while it grew");
            require(stats.totalCollections <= 20,
                    std::to_string(stats.totalCollections) + " collections of a list that only grows");
        }

        // The suspects a collection had no time for are looked at, also when
        // the program makes no new ones.
        void checkLeftSuspectsGetTheirTurn()
        {
            constexpr size_t PAIRS = 2000;
            bool isSlow = true;
            gc::GCCoordinator coordinator;
            coordinator.setReferenceVisitor([&isSlow](void* object, const std::function<void(const Edge&)>& visit) {
                if (isSlow) std::this_thread::sleep_for(std::chrono::milliseconds(30));
                visitNext(object, visit);
            });
            std::vector<std::weak_ptr<Node>> dropped;
            for (size_t i = 0; i < PAIRS; ++i)
            {
                const auto first = std::make_shared<Node>();
                first->next = std::make_shared<Node>();
                first->next->next = first;
                coordinator.onAllocation(first, UNKNOWN);
                coordinator.onAllocation(first->next, UNKNOWN);
                coordinator.onRefCountDecrement(first.get());
                dropped.push_back(first);
            }
            coordinator.maybeCollect();
            const auto& stats = coordinator.getStats();
            const bool wasUnfinished = stats.unfinishedCollections == 1 && stats.objectsCollected < 2 * PAIRS;
            isSlow = false;
            const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(20);
            while (stats.objectsCollected < 2 * PAIRS && std::chrono::steady_clock::now() < end) coordinator.maybeCollect();
            const size_t collected = stats.objectsCollected;
            for (const auto& pair : dropped)
            {
                if (const auto first = pair.lock()) first->next = nullptr;  // the collector knows no fields here
            }
            require(wasUnfinished, "the first collection should have run out of time");
            require(collected == 2 * PAIRS, std::to_string(collected) + " of the objects were collected");
        }

        // Beyond 100000 they were dropped, and with them the garbage they stood for.
        void checkEverySuspectIsKept()
        {
            constexpr size_t COUNT = 150000;
            std::vector<char> objects(COUNT);
            gc::SuspectBuffer suspects;
            for (auto& object : objects) require(suspects.addSuspect(&object), "a suspect was turned away");
            require(suspects.extractSuspects().size() == COUNT, "a suspect was lost");
        }
    }

    void GCTestSuite::addPacingTests()
    {
        addCallbackTest("The Newest Suspect Is Looked At First", "",
                        [](services::ScriptAPI&) { checkNewestSuspectComesFirst(); });
        addCallbackTest("A Growing List Needs Few Collections", "",
                        [](services::ScriptAPI&) { checkCollectionsOfAGrowingList(); });
        addCallbackTest("Suspects Without Time Get Their Turn", "",
                        [](services::ScriptAPI&) { checkLeftSuspectsGetTheirTurn(); });
        addCallbackTest("No Suspect Is Turned Away", "", [](services::ScriptAPI&) { checkEverySuspectIsKept(); });
        // Was 40 seconds, and more than two minutes with --no-jit.
        addOutputVerificationTest("A Long List Is Built In Time", passPath + "longListIsBuiltInTime.mt");
    }
}
