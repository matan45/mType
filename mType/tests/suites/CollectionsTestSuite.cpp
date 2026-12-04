#include "CollectionsTestSuite.hpp"

#include <cctype>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>

namespace tests::testSuite
{
    using namespace testFramework;

    namespace
    {
        // MYT-566: interface fixture ifaceX.mt and its class twin
        // ifaceXClassTwin.mt must produce the same output, so their .expected
        // files must stay identical.
        const char* const kInterfaceTwinBases[] = {
            "ifaceListArrayList",
            "ifaceListLinkedList",
            "ifaceCollectionAllSix",
            "ifaceIterableForEach",
            "ifaceSetHashSet",
            "ifaceMapHashMapNativeKey",
            "ifaceMapHashMapUserKey",
            "ifaceQueueArrayQueue",
            "ifaceDequeLinkedList",
            "ifaceDequeStack",
            "ifaceAsParameterAndReturn",
            "ifaceListHot",
            "ifaceMapHot",
        };

        // Same normalization as TestCase::verifyOutputAgainstExpected
        // (trailing whitespace and \r stripped per line); a BOM is an error
        // because the output comparison does not strip it either.
        std::string readNormalizedExpected(const std::string& path)
        {
            std::ifstream in(path, std::ios::binary);
            if (!in)
                throw std::runtime_error("cannot open " + path);
            std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            if (text.rfind("\xEF\xBB\xBF", 0) == 0)
                throw std::runtime_error("BOM in " + path);

            std::stringstream lines(text);
            std::string line;
            std::string out;
            while (std::getline(lines, line))
            {
                while (!line.empty() && std::isspace(static_cast<unsigned char>(line.back())))
                    line.pop_back();
                if (!out.empty())
                    out += "\n";
                out += line;
            }
            return out;
        }

        void checkInterfaceTwinsIdentical(const std::string& dir)
        {
            std::string diverged;
            for (const char* base : kInterfaceTwinBases)
            {
                const std::string iface = dir + base + ".expected";
                const std::string twin = dir + base + "ClassTwin.expected";
                if (readNormalizedExpected(iface) != readNormalizedExpected(twin))
                    diverged += std::string(" ") + base;
            }
            if (!diverged.empty())
                throw std::runtime_error("interface/class-twin .expected files differ:" + diverged);
        }
    }

    void CollectionsTestSuite::setupTests()
    {
        // ArrayList sorting tests
        addOutputVerificationTest("ArrayList Sort Ascending",
                                  passPath + "arrayListSort.mt");

        addOutputVerificationTest("ArrayList Sort Descending",
                                  passPath + "arrayListSortDescending.mt");

        addOutputVerificationTest("ArrayList Sort Strings by Length",
                                  passPath + "arrayListSortStrings.mt");

        // LinkedList sorting tests
        addOutputVerificationTest("LinkedList Sort Ascending",
                                  passPath + "linkedListSort.mt");

        addOutputVerificationTest("LinkedList Sort Descending",
                                  passPath + "linkedListSortDescending.mt");

        // === HASHMAP / HASHSET COLLISION & RESIZE EDGE CASES ===
        addOutputVerificationTest("HashMap Collision Remove BackShift",
                                  passPath + "hashMapCollisionRemoveBackShift.mt");

        addOutputVerificationTest("HashMap Collision Remove Middle",
                                  passPath + "hashMapCollisionRemoveMiddle.mt");

        addOutputVerificationTest("HashSet Collision Remove BackShift",
                                  passPath + "hashSetCollisionRemoveBackShift.mt");

        addOutputVerificationTest("HashMap Remove Then Put Same Key",
                                  passPath + "hashMapRemoveThenPutSameKey.mt");

        addOutputVerificationTest("HashMap Put Overwrite Same Key",
                                  passPath + "hashMapPutOverwriteSameKey.mt");

        addOutputVerificationTest("HashMap Wrap-Around Collision",
                                  passPath + "hashMapWrapAroundCollision.mt");

        addOutputVerificationTest("HashMap Resize Keeps All Keys",
                                  passPath + "hashMapResizeKeepsAllKeys.mt");

        addOutputVerificationTest("HashSet Resize Keeps All Elements",
                                  passPath + "hashSetResizeKeepsAllElements.mt");

        addOutputVerificationTest("HashMap Clear Then Reuse",
                                  passPath + "hashMapClearThenReuse.mt");

        // CANARY MYT-351: HashMap.containsValue calls v.equals(value) without
        // the hash-gate that put/get/remove use. For value classes the generic
        // dispatch returns reference equality instead of resolving to
        // Int.equals(Int). Keep failing per feedback_keep_failing_canary_tests.md.
        addOutputVerificationTest("CANARY HashMap Contains Value Value-Class Dispatch",
                                  passPath + "hashMapContainsValue.mt");

        addOutputVerificationTest("HashMap PutAll With Overlap",
                                  passPath + "hashMapPutAll.mt");

        addOutputVerificationTest("HashSet Add Duplicate",
                                  passPath + "hashSetAddDuplicate.mt");

        addOutputVerificationTest("HashSet Remove Absent",
                                  passPath + "hashSetRemoveAbsent.mt");

        // === QUEUE / STACK / ARRAYLIST EDGE CASES ===
        addOutputVerificationTest("ArrayQueue Wrap-Around",
                                  passPath + "arrayQueueWrapAround.mt");

        addOutputVerificationTest("ArrayQueue Resize Preserves Order",
                                  passPath + "arrayQueueResizePreservesOrder.mt");

        addOutputVerificationTest("Stack Mixed Push/Pop",
                                  passPath + "stackMixedPushPop.mt");

        addOutputVerificationTest("ArrayList Resize Many Adds",
                                  passPath + "arrayListResizeManyAdds.mt");

        addOutputVerificationTest("ArrayList Nested Resize During Substring Scan",
                                  passPath + "arrayListNestedResizeDuringSubstringScan.mt");

        addOutputVerificationTest("Stack Empty Ops Return Null",
                                  passPath + "stackEmptyOps.mt");

        addOutputVerificationTest("Stack Peek After Push/Pop",
                                  passPath + "stackPeekAfterPushPop.mt");

        addOutputVerificationTest("ArrayQueue Empty Ops Return Null",
                                  passPath + "arrayQueueEmptyOps.mt");

        addOutputVerificationTest("ArrayQueue Contains Across Wrap-Around",
                                  passPath + "arrayQueueContainsWrapAround.mt");

        // === LINKEDLIST REMOVE EDGE CASES ===
        addOutputVerificationTest("LinkedList Remove Middle",
                                  passPath + "linkedListRemoveMiddle.mt");

        addOutputVerificationTest("LinkedList Remove Head And Tail",
                                  passPath + "linkedListRemoveHeadAndTail.mt");

        addOutputVerificationTest("LinkedList Remove Single Element",
                                  passPath + "linkedListRemoveSingleElement.mt");

        addOutputVerificationTest("LinkedList Contains And Size",
                                  passPath + "linkedListContainsAndSize.mt");

        // === ERROR TESTS ===
        addTestFromFile("ArrayList Get Out of Bounds",
                        errorPath + "arrayListGetOutOfBounds.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("ArrayList Set Out of Bounds",
                        errorPath + "arrayListSetOutOfBounds.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("ArrayList Get Negative Index",
                        errorPath + "arrayListGetNegativeIndex.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("ArrayList Set Negative Index",
                        errorPath + "arrayListSetNegativeIndex.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("ArrayList Get Empty List",
                        errorPath + "arrayListGetEmptyList.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("HashMap Get Missing After Collision Remove",
                        errorPath + "hashMapGetMissingAfterCollisionRemove.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Stack Pop Empty Deref NPE",
                        errorPath + "stackPopEmptyDeref_error.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("ArrayQueue Dequeue Empty Deref NPE",
                        errorPath + "arrayQueueDequeueEmptyDeref_error.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("ArrayQueue Peek Empty Deref NPE",
                        errorPath + "arrayQueuePeekEmptyDeref_error.mt",
                        TestType::ERROR_EXPECTED);

        // === LIFECYCLE / STRESS EDGE CASES ===
        addOutputVerificationTest("LinkedList Drain And Reuse",
                                  passPath + "linkedListDrainAndReuse.mt");

        addOutputVerificationTest("HashMap 5000 Colliding Puts With Removes",
                                  passPath + "hashMapManyAddsAfterCollisions.mt");

        addOutputVerificationTest("ArrayQueue Multi-Cycle Churn",
                                  passPath + "arrayQueueMultiCycleChurn.mt");

        // === MYT-566 INTERFACE-TYPED RECEIVERS ===
        // ifaceX.mt drives a collection through interface-typed receivers
        // (List<Int> xs = new ArrayList<Int>()); ifaceXClassTwin.mt runs the
        // same sequence through class-typed receivers. The pair's .expected
        // files must be identical (checked by the last test of this section).
        addOutputVerificationTest("MYT-566 List Via ArrayList",
                                  passPath + "ifaceListArrayList.mt");

        addOutputVerificationTest("MYT-566 List Via ArrayList (Class Twin)",
                                  passPath + "ifaceListArrayListClassTwin.mt");

        addOutputVerificationTest("MYT-566 List Via LinkedList",
                                  passPath + "ifaceListLinkedList.mt");

        addOutputVerificationTest("MYT-566 List Via LinkedList (Class Twin)",
                                  passPath + "ifaceListLinkedListClassTwin.mt");

        addOutputVerificationTest("MYT-566 Collection And Iterable Over All Six",
                                  passPath + "ifaceCollectionAllSix.mt");

        addOutputVerificationTest("MYT-566 Collection And Iterable Over All Six (Class Twin)",
                                  passPath + "ifaceCollectionAllSixClassTwin.mt");

        // CANARY MYT-614 (item 1): for-each over an interface-typed source does
        // not compile - "Cannot use for-each loop on type 'Iterable<Int>' - class
        // definition not found" (TypeValidator::validateAndExtractIterableElementType,
        // TypeValidator_Operations.cpp:319, looks up classes only). The class twin
        // passes. Keep failing per feedback_keep_failing_canary_tests.md.
        addOutputVerificationTest("CANARY For-Each Over Interface-Typed Sources",
                                  passPath + "ifaceIterableForEach.mt");

        addOutputVerificationTest("MYT-566 For-Each Over Class-Typed Sources (Class Twin)",
                                  passPath + "ifaceIterableForEachClassTwin.mt");

        addOutputVerificationTest("MYT-566 Set Via HashSet",
                                  passPath + "ifaceSetHashSet.mt");

        addOutputVerificationTest("MYT-566 Set Via HashSet (Class Twin)",
                                  passPath + "ifaceSetHashSetClassTwin.mt");

        addOutputVerificationTest("MYT-566 Map Via HashMap Native Int Key",
                                  passPath + "ifaceMapHashMapNativeKey.mt");

        addOutputVerificationTest("MYT-566 Map Via HashMap Native Int Key (Class Twin)",
                                  passPath + "ifaceMapHashMapNativeKeyClassTwin.mt");

        addOutputVerificationTest("MYT-566 Map Via HashMap User Class Key",
                                  passPath + "ifaceMapHashMapUserKey.mt");

        addOutputVerificationTest("MYT-566 Map Via HashMap User Class Key (Class Twin)",
                                  passPath + "ifaceMapHashMapUserKeyClassTwin.mt");

        addOutputVerificationTest("MYT-566 Queue Via ArrayQueue",
                                  passPath + "ifaceQueueArrayQueue.mt");

        addOutputVerificationTest("MYT-566 Queue Via ArrayQueue (Class Twin)",
                                  passPath + "ifaceQueueArrayQueueClassTwin.mt");

        addOutputVerificationTest("MYT-566 Deque Via LinkedList",
                                  passPath + "ifaceDequeLinkedList.mt");

        addOutputVerificationTest("MYT-566 Deque Via LinkedList (Class Twin)",
                                  passPath + "ifaceDequeLinkedListClassTwin.mt");

        // Stack's Deque stubs (addLast, removeLast, remove; LIFO enqueue/dequeue)
        // are pinned as today's behaviour until MYT-571/MYT-584 replace them.
        addOutputVerificationTest("MYT-566 Deque Via Stack",
                                  passPath + "ifaceDequeStack.mt");

        addOutputVerificationTest("MYT-566 Deque Via Stack (Class Twin)",
                                  passPath + "ifaceDequeStackClassTwin.mt");

        addOutputVerificationTest("MYT-566 Interface Parameters And Returns",
                                  passPath + "ifaceAsParameterAndReturn.mt");

        addOutputVerificationTest("MYT-566 Interface Parameters And Returns (Class Twin)",
                                  passPath + "ifaceAsParameterAndReturnClassTwin.mt");

        // Passes under JIT only because List<Int>.add stores raw ints (MYT-614
        // item 2); if item 2 is fixed before item 6 (below), expect it to fail
        // under JIT like its class twin.
        addOutputVerificationTest("MYT-566 List Hot Via Interface",
                                  passPath + "ifaceListHot.mt");

        // CANARY MYT-614 (item 6), JIT only: in JIT/OSR-compiled code Int.equals on
        // an element of a T[] field returns true for every element, so the hot
        // ArrayList<Int>.indexOf(300) returns 200, then 1, then 0 (likely the
        // INVOKE_INT_EQUALS emitter, JitCompiler_ArithInvokeInt.cpp; unverified).
        // Passes with --no-jit. Keep failing per feedback_keep_failing_canary_tests.md.
        addOutputVerificationTest("CANARY List Hot Class Twin JIT Int.equals On T[] Element",
                                  passPath + "ifaceListHotClassTwin.mt");

        addOutputVerificationTest("MYT-566 Map Hot Via Interface",
                                  passPath + "ifaceMapHot.mt");

        addOutputVerificationTest("MYT-566 Map Hot (Class Twin)",
                                  passPath + "ifaceMapHotClassTwin.mt");

        // CANARY MYT-614 (item 2): an int literal passed to an inherited interface
        // method (List<Int>.add, declared on Collection) is not autoboxed
        // (ClassMethodCallCompiler_Instance.cpp:314 reads only the receiver
        // interface's own signatures); visible only through hashCode().
        addOutputVerificationTest("CANARY Inherited Interface Method Argument Not Autoboxed",
                                  passPath + "ifaceCanaryInheritedParamBoxing.mt");

        // CANARY MYT-614 (item 4): native hashCode(x) returns 0 for an Int reached
        // through T (BuiltinNatives.cpp hashCode_fn has no VALUE_OBJECT branch), so
        // ArrayList/LinkedList/ArrayQueue/Stack<Int>.hashCode() ignore contents.
        addOutputVerificationTest("CANARY Collection HashCode Ignores Int Elements",
                                  passPath + "ifaceCanaryHashCodeValueElements.mt");

        // CANARY MYT-614 (item 5): native-store HashMap/HashSet hashCode() is always
        // 0 (hashCode is not intercepted in SpecializedCollections.cpp:408 and the
        // .mt bodies read script arrays the store leaves empty).
        addOutputVerificationTest("CANARY Native-Store HashMap/HashSet HashCode Ignores Contents",
                                  passPath + "ifaceCanaryNativeStoreHashCode.mt");

        // CANARY MYT-614 (item 3): xs.add(1, 2) on a List<Int> compiles and fails
        // only at run time (CompileTimeValidator::hasMethodInInterfaceHierarchy
        // checks the name only). Pinned to the class-receiver compile error.
        addTestFromFile("CANARY Interface Method Arity Not Checked At Compile Time",
                        errorPath + "ifaceCanaryWrongArity.mt",
                        TestType::ERROR_EXPECTED,
                        "expects 1 parameter(s) but got 2");

        // CANARY MYT-617, JIT only (found by MYT-568 map_iteration_hot): after
        // tier-up, entryIterator() on a native-store HashMap<Int, Int> yields no
        // entries when a script-path HashMap<GridKey, Int> is iterated by keys
        // and by entries in the same loop. --no-jit matches the .expected.
        addOutputVerificationTest("CANARY Native-Store HashMap entryIterator Empty After JIT Tier-Up",
                                  passPath + "hashMapNativeStoreEntryIteratorJitCanary.mt");

        addCallbackTest("MYT-566 Interface And Class Twin Expected Files Identical",
                        "",
                        [](services::ScriptAPI&) { checkInterfaceTwinsIdentical(passPath); });
    }
}
