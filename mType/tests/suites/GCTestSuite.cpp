#include "GCTestSuite.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>
#include "../../gc/CycleDetector.hpp"
#include "../../gc/GC.hpp"
#include "../../services/ScriptAPI.hpp"
#include "../../value/ValueShim.hpp"

namespace tests::testSuite
{
    using namespace testFramework;

    namespace
    {
        void require(bool condition, const std::string& message)
        {
            if (!condition) throw std::runtime_error(message);
        }

        // MYT-757: objects of its own and a detector for them, so that a test
        // decides what is a suspect and how much time there is.
        class ObjectGraph
        {
        public:
            struct Node
            {
                std::vector<std::shared_ptr<Node>> references;
            };

            ObjectGraph()
                : detector(gc::GCTracker::getInstance(), suspects)
            {
                detector.setReferenceVisitor([](void* object, std::function<void(const gc::CycleDetector::Edge&)> visit) {
                    for (const auto& child : static_cast<Node*>(object)->references) visit({child.get()});
                });
            }

            // The detector finds garbage here, but knows no fields to clear.
            ~ObjectGraph()
            {
                // The last ones first: a chain must not go down recursively.
                for (auto known = nodes.rbegin(); known != nodes.rend(); ++known)
                {
                    if (const auto node = known->lock()) node->references.clear();
                }
                gc::GCTracker::getInstance().cleanupDeadObjects();
            }

            std::shared_ptr<Node> add()
            {
                auto node = std::make_shared<Node>();
                nodes.push_back(node);
                gc::GCTracker::getInstance().registerObject(node, gc::config::GCObjectType::UNKNOWN);
                return node;
            }

            void suspect(const std::shared_ptr<Node>& node)
            {
                auto* header = gc::GCTracker::getInstance().getHeader(node.get());
                header->color = gc::config::ObjectColor::PURPLE;
                header->buffered = suspects.addSuspect(node.get());
            }

            gc::CollectionResult collect(std::optional<std::chrono::milliseconds> markingTime)
            {
                return detector.collectCycles(markingTime);
            }

        private:
            std::vector<std::weak_ptr<Node>> nodes;
            gc::SuspectBuffer suspects;
            gc::CycleDetector detector;
        };

        void dropPairs(ObjectGraph& graph, size_t count)
        {
            for (size_t i = 0; i < count; ++i)
            {
                const auto first = graph.add();
                const auto second = graph.add();
                first->references.push_back(second);
                second->references.push_back(first);
                graph.suspect(first);
            }
        }

        // It threw the suspects away, and what they stood for was never freed.
        void checkNoSuspectIsLostWhenTheTimeIsUp()
        {
            ObjectGraph graph;
            dropPairs(graph, 3);
            for (int left = 2; left >= 0; --left)
            {
                const auto result = graph.collect(std::chrono::milliseconds(0));
                require(result.objectsCollected == 2, "with no time, one pair at a time should be collected, not " +
                                                          std::to_string(result.objectsCollected) + " objects");
                require(result.completed == (left == 0), "completed is wrong with " + std::to_string(left) + " pairs left");
            }

            dropPairs(graph, 3);
            const auto rest = graph.collect(std::nullopt);
            require(rest.completed && rest.objectsCollected == 6, "without a limit all of them should be collected");
        }

        // A chain with something at every link: the walk along it has as many
        // objects waiting as there are links. It gave up at 10000.
        void checkLongChain(bool isLive)
        {
            constexpr size_t LINKS = 30000;
            ObjectGraph graph;
            auto held = graph.add();
            auto last = held;
            for (size_t i = 0; i < LINKS; ++i)
            {
                const auto payload = graph.add();
                const auto link = graph.add();
                last->references = {payload, link};
                graph.suspect(payload);
                last = link;
            }
            last->references.push_back(held);
            graph.suspect(held);

            // What holds the chain from outside.
            last.reset();
            if (!isLive) held.reset();
            const auto result = graph.collect(std::nullopt);
            const size_t expected = isLive ? 0 : 2 * LINKS + 1;
            require(result.objectsCollected == expected, "expected " + std::to_string(expected) +
                                                             " collected objects, got " +
                                                             std::to_string(result.objectsCollected));
        }
    }

    void GCTestSuite::setupTests()
    {
        // === BASIC CYCLE TESTS ===
        // Tests for fundamental circular reference patterns

        addOutputVerificationTest("Simple Cycle (A -> B -> A)",
                                  passPath + "simpleCycle.mt");

        addOutputVerificationTest("Self-Reference (A -> A)",
                                  passPath + "selfReference.mt");

        addOutputVerificationTest("Deep Cycle (A -> B -> C -> D -> A)",
                                  passPath + "deepCycle.mt");

        // === LAMBDA CAPTURE CYCLES ===
        // Tests for circular references involving lambda closures

        addOutputVerificationTest("Lambda Capture Cycle",
                                  passPath + "lambdaCycle.mt");

        // === COLLECTION CYCLES ===
        // Tests for circular references in collection structures

        addOutputVerificationTest("LinkedList Cycle",
                                  passPath + "linkedListCycle.mt");

        // === MIXED REACHABILITY ===
        // Tests with some objects reachable and some in cycles

        addOutputVerificationTest("Mixed Reachability",
                                  passPath + "mixedReachability.mt");

        // === STRESS TESTS ===
        // Tests with many objects and cycles

        addOutputVerificationTest("Stress Test (5000 nodes)",
                                  passPath + "stressTestAbort.mt");

        addOutputVerificationTest("Stress Test Large (20000 nodes)",
                                  passPath + "stressTestAbortLarge.mt");

        addOutputVerificationTest("Force Abort (50000 nodes)",
                                  passPath + "forceAbort.mt");

        // === SURVIVAL UNDER ALLOCATION PRESSURE ===
        // The existing tests prove garbage IS collected; these prove live
        // data is NOT — strings and collection-internal objects must survive
        // the GC cycles triggered by churning 40k cyclic garbage objects.
        addOutputVerificationTest("String Pool Survives GC Pressure",
                                  passPath + "gcStringPoolSurvives.mt");

        addOutputVerificationTest("Objects In Collections Survive GC Pressure",
                                  passPath + "gcObjectsInCollectionsSurvive.mt");

        // MYT-573: the cycle collector counts references per Value bridge
        // (gc::GCEdge). It counted per Value and freed live doubly linked nodes.
        addOutputVerificationTest("MYT-573 Live Doubly Linked List Survives Cycle Collection",
                                  passPath + "doublyLinkedListSurvivesCollection.mt");

        addOutputVerificationTest("Release Of A Long Chain",
                        passPath + "longChainRelease.mt");

        // === A COLLECTION GOES TO ITS END (MYT-757) ===

        addCallbackTest("A Collection Without Time Keeps Its Suspects", "",
                        [](services::ScriptAPI&) { checkNoSuspectIsLostWhenTheTimeIsUp(); });
        addCallbackTest("A Long Live Chain Survives A Collection", "",
                        [](services::ScriptAPI&) { checkLongChain(true); });
        addCallbackTest("A Long Dropped Chain Is Collected", "",
                        [](services::ScriptAPI&) { checkLongChain(false); });
        addCallbackTest("A Long List Keeps Its Values Through A Forced Collection",
                        passPath + "longListSurvivesCollection.mt", [](services::ScriptAPI& api) {
                            api.callFunction("keep", {value::Value(int64_t{30000})});
                            require(gc::GC::forceCollect(), "the collection should have run");
                            const auto lost = value::asInt(api.callFunction("lost", {}));
                            require(lost == 0, std::to_string(lost) + " values of a list in use were cleared");
                        });

        addCompiledCodeTests();
        addPacingTests();
        addNativeCallTests();
        addLambdaTests();
    }
}
