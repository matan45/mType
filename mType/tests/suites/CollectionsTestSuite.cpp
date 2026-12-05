#include "CollectionsTestSuite.hpp"

#include <cctype>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "../../constants/StdlibContract.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/InterfaceDefinition.hpp"
#include "../../services/ScriptAPI.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/SpecializedCollections.hpp"
#include "../../value/ValueObject.hpp"
#include "../../value/ValueShim.hpp"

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

        // MYT-569: the runtime-to-stdlib name contract. Every name the C++
        // runtime reads from the standard library is listed in
        // constants/StdlibContract.hpp; these checks fail with a named message
        // when the loaded library no longer declares one of them.
        namespace contract = ::constants::stdlib;
        using Failures = std::vector<std::string>;

        std::string contractWhere(const contract::ContractType& type)
        {
            return std::string(type.name) + " (lib/" + type.libFile + ")";
        }

        void throwContractFailures(const Failures& failures)
        {
            if (failures.empty())
                return;
            std::string msg = "stdlib contract broken; the library no longer matches "
                              "mType/constants/StdlibContract.hpp:";
            for (const auto& failure : failures)
                msg += "\n  - " + failure;
            throw std::runtime_error(msg);
        }

        // Fields: own fields only, the same check the native-store detection
        // (ObjectInstanceHelper_New.cpp) uses. Methods: found on the class or
        // a parent, with the arity the runtime dispatches by.
        void checkContractClass(const environment::Environment& env,
                                const contract::ContractType& type, Failures& failures)
        {
            auto classDef = env.findClass(type.name);
            if (!classDef)
            {
                failures.push_back("class " + contractWhere(type) + " not found");
                return;
            }
            for (const char* field : type.fields)
                if (!classDef->hasField(field))
                    failures.push_back(contractWhere(type) + " has no field '" + field + "'");
            for (const char* param : type.typeParams)
                if (!classDef->hasGenericParameter(param))
                    failures.push_back(contractWhere(type) + " has no type parameter '" + param + "'");
            for (const auto& method : type.methods)
                if (!classDef->findMethodInHierarchy(method.name, method.arity))
                    failures.push_back(contractWhere(type) + " has no method " + method.name +
                                       "/" + std::to_string(method.arity));
        }

        void checkContractInterface(const environment::Environment& env,
                                    const contract::ContractType& type, Failures& failures)
        {
            auto iface = env.findInterface(type.name);
            if (!iface)
            {
                failures.push_back("interface " + contractWhere(type) + " not found");
                return;
            }
            for (const auto& method : type.methods)
                if (!iface->findMethod(method.name, method.arity))
                    failures.push_back(contractWhere(type) + " has no method " + method.name +
                                       "/" + std::to_string(method.arity));
        }

        // The runtime reads the box payload by name and also by index 0.
        void checkContractBoxClass(const environment::Environment& env,
                                   const contract::ContractType& type, Failures& failures)
        {
            checkContractClass(env, type, failures);
            auto classDef = env.findClass(type.name);
            if (classDef && classDef->hasField(contract::box::VALUE) &&
                classDef->getFieldIndex(contract::box::VALUE) != 0)
                failures.push_back(contractWhere(type) + ": field '" + contract::box::VALUE +
                                   "' must be field 0");
        }

        // Each bootstrap *Hot(calls) function runs one for-each `calls` times
        // over [1, 2, 3]; 300 calls take the loop past the JIT hot threshold.
        void checkForEachCompletes(services::ScriptAPI& api, const std::string& function,
                                   const std::string& source, Failures& failures)
        {
            constexpr int64_t kCalls = 300;
            try
            {
                value::Value result = api.callFunction(function, { value::Value(kCalls) });
                if (!value::isInt(result) || value::asInt(result) != kCalls * 6)
                    failures.push_back("for-each over " + source + " did not complete: " + function +
                                       " returned a wrong result");
            }
            catch (const std::exception& e)
            {
                failures.push_back("for-each over " + source + " did not complete: " + e.what());
            }
        }

        void checkStdlibContractNames(services::ScriptAPI& api)
        {
            const environment::Environment& env = *api.getEnvironment();
            Failures failures;
            for (const auto& type : contract::CLASSES)
                checkContractClass(env, type, failures);
            for (const auto& type : contract::INTERFACES)
                checkContractInterface(env, type, failures);
            for (const auto& type : contract::BOX_CLASSES)
                checkContractBoxClass(env, type, failures);

            // GET_ITERATOR builds an ArrayIteratorHelper from one argument.
            auto helper = env.findClass(contract::arrayIteratorHelper::NAME);
            if (helper && !helper->findConstructor(1))
                failures.push_back(std::string(contract::arrayIteratorHelper::NAME) +
                                   " (lib/stream/StreamImpl.mt) has no one-argument constructor");

            checkForEachCompletes(api, "forEachArrayListHot", "an ArrayList", failures);
            checkForEachCompletes(api, "forEachArrayHot", "a plain array", failures);
            checkForEachCompletes(api, "forEachLinkedListHot", "a LinkedList (iterator protocol)", failures);
            throwContractFailures(failures);
        }

        const value::SpecializedCollectionStorage* nativeStoreOf(const value::Value& v)
        {
            if (!value::isAnyObject(v))
                return nullptr;
            const auto* instance = value::asObjectInstanceRaw(v);
            return instance ? instance->getSpecializedCollection() : nullptr;
        }

        // A method the header lists must be intercepted at exactly its arity;
        // otherwise its .mt body would run against the store's empty fields.
        void checkInterceptedMethods(const value::SpecializedCollectionStorage& store,
                                     const contract::ContractType& type, Failures& failures)
        {
            for (const auto& method : type.methods)
            {
                const std::string name = std::string(type.name) + "." + method.name + "/" +
                                         std::to_string(method.arity);
                if (!store.isSpecializedMethod(method.name, method.arity))
                    failures.push_back(name + " is not intercepted by the native store");
                if (store.isSpecializedMethod(method.name, method.arity + 1))
                    failures.push_back(name + ": the native store also intercepts arity " +
                                       std::to_string(method.arity + 1));
            }
        }

        const contract::ContractType& contractClass(const char* name)
        {
            for (const auto& type : contract::CLASSES)
                if (std::string(type.name) == name)
                    return type;
            throw std::runtime_error(std::string("no contract entry for ") + name);
        }

        // `make` returns a fresh collection; it must carry the native store
        // of `kind` keyed by `tag` (detection: ObjectInstanceHelper_New.cpp).
        void checkNativeStoreAttached(services::ScriptAPI& api, const std::string& make,
                                      const std::string& what, const contract::ContractType& type,
                                      value::SpecializedCollectionStorage::Kind kind,
                                      value::PrimitiveTypeTag tag, Failures& failures)
        {
            value::Value collection = api.callFunction(make);
            const auto* store = nativeStoreOf(collection);
            if (!store)
            {
                failures.push_back(what + " has no native store: " + contractWhere(type) +
                                   " no longer matches the native-store detection");
                return;
            }
            if (store->getKind() != kind || store->getKeyTag() != tag)
                failures.push_back(what + " has a native store of the wrong kind or key type");
            checkInterceptedMethods(*store, type, failures);
        }

        void checkStdlibContractNativeStore(services::ScriptAPI& api)
        {
            using Kind = value::SpecializedCollectionStorage::Kind;
            Failures failures;
            checkNativeStoreAttached(api, "makeIntIntMap", "new HashMap<Int, Int>()",
                                     contractClass(contract::hashMap::NAME), Kind::MAP,
                                     value::PrimitiveTypeTag::INT, failures);
            checkNativeStoreAttached(api, "makeStringSet", "new HashSet<String>()",
                                     contractClass(contract::hashSet::NAME), Kind::SET,
                                     value::PrimitiveTypeTag::STRING, failures);

            // GridKey has hand-written equals/hashCode, so this map must stay
            // on the script HashMap.mt path.
            value::Value userKeyMap = api.callFunction("makeUserKeyMap");
            if (!value::isAnyObject(userKeyMap))
                failures.push_back("makeUserKeyMap did not return a HashMap");
            else if (nativeStoreOf(userKeyMap))
                failures.push_back("new HashMap<GridKey, Int>() got a native store; a key class "
                                   "with hand-written equals/hashCode must use the script path");
            throwContractFailures(failures);
        }

        // MYT-614 (item 2): `make` passes an int literal to a method and
        // returns the object that stored the argument in its field `last`
        // (collections/pass/ifaceArgBoxingBootstrap.mt). A call site that
        // does not box the argument leaves a raw int there.
        void checkRecordedArgumentIsBoxedInt(services::ScriptAPI& api, const std::string& make,
                                             int64_t expected, Failures& failures)
        {
            value::Value recorder = api.callFunction(make);
            if (!value::isAnyObject(recorder))
            {
                failures.push_back(make + " did not return an object");
                return;
            }
            const value::Value last = value::asObjectInstanceRaw(recorder)->getFieldValue("last");
            if (!value::isValueObject(last))
            {
                failures.push_back(make + ": the argument arrived as " +
                                   (value::isInt(last) ? "a raw int" : "something else") +
                                   ", not as a boxed Int");
                return;
            }
            const auto& box = value::asValueObject(last);
            const bool isExpectedInt = box && box->getClassName() == contract::box::INT &&
                                       value::isInt(box->getFieldByIndex(0)) &&
                                       value::asInt(box->getFieldByIndex(0)) == expected;
            if (!isExpectedInt)
                failures.push_back(make + ": the boxed argument is not Int(" + std::to_string(expected) + ")");
        }

        void checkInterfaceArgumentsBoxed(services::ScriptAPI& api)
        {
            Failures failures;
            // accept() is declared on the interface the receiver's interface extends.
            checkRecordedArgumentIsBoxedInt(api, "viaInheritedMethod", 3, failures);
            // indexOf() is declared on the receiver's interface and is also a native's name.
            checkRecordedArgumentIsBoxedInt(api, "viaOwnMethodNamedLikeNative", 4, failures);
            // IntSink is not generic; it extends Sink<Int>.
            checkRecordedArgumentIsBoxedInt(api, "viaNonGenericChildInterface", 5, failures);
            // KeyedSink<K, T> extends Sink<K>: Sink's T is the receiver's K (Int),
            // not the receiver's own T (String).
            checkRecordedArgumentIsBoxedInt(api, "viaParentParameterRenamedByChild", 7, failures);
            // Control: a class-typed receiver.
            checkRecordedArgumentIsBoxedInt(api, "viaClassReceiver", 6, failures);
            if (failures.empty())
                return;
            std::string msg = "arguments of calls through an interface-typed receiver must be boxed "
                              "like a class receiver's:";
            for (const auto& failure : failures)
                msg += "\n  - " + failure;
            throw std::runtime_error(msg);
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

        // Was "CANARY HashMap Contains Value Value-Class Dispatch" (MYT-351:
        // containsValue called v.equals(value) through V and got reference
        // equality for value classes). It has passed since the native store
        // took over HashMap<Int, Int>: containsValue is intercepted there, so
        // this fixture tests the store, not the script body (MYT-614 test
        // note). The script-path body is covered by `g.containsValue(12)` in
        // ifaceMapHashMapUserKey.mt and its class twin (GridKey keys), which
        // pass in both tiers.
        addOutputVerificationTest("HashMap Contains Value (Native Store)",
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

        // Fixed by MYT-614 (item 1); was a canary. For-each over an
        // interface-typed source did not compile: "Cannot use for-each loop on
        // type 'Iterable<Int>' - class definition not found".
        addOutputVerificationTest("MYT-566 For-Each Over Interface-Typed Sources",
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

        // Since MYT-614 (item 2) the elements are boxed Ints, as in the class
        // twin; it used to pass only because List<Int>.add stored raw ints.
        addOutputVerificationTest("MYT-566 List Hot Via Interface",
                                  passPath + "ifaceListHot.mt");

        // Fixed by MYT-614 (item 6); was a JIT-only canary. In compiled code
        // equals() on a boxed element of a T[] field was true for every
        // element, so the hot ArrayList<Int>.indexOf(300) returned 200, then
        // 1, then 0. Cause: the JIT's protocol fast path for a box receiver
        // (JitCompiler_ObjectCallProtocol.cpp) copied the bool result as a
        // whole word, of which a bool defines one byte.
        addOutputVerificationTest("MYT-566 List Hot (Class Twin)",
                                  passPath + "ifaceListHotClassTwin.mt");

        addOutputVerificationTest("MYT-566 Map Hot Via Interface",
                                  passPath + "ifaceMapHot.mt");

        addOutputVerificationTest("MYT-566 Map Hot (Class Twin)",
                                  passPath + "ifaceMapHotClassTwin.mt");

        // The four tests below were MYT-614 canaries (the fixture names keep
        // "Canary"); MYT-614 fixed them.

        // Item 2: an int literal passed to an inherited interface method
        // (List<Int>.add, declared on Collection) was not autoboxed. This
        // fixture sees it through hashCode(), so item 4 alone also turns it
        // green; the callback test below checks the stored value itself.
        addOutputVerificationTest("MYT-614 Inherited Interface Method Argument Hashes Like A Boxed One",
                                  passPath + "ifaceCanaryInheritedParamBoxing.mt");

        // Item 4: the native hashCode(x) returned 0 for an Int reached through
        // T, so ArrayList/LinkedList/ArrayQueue/Stack<Int>.hashCode() ignored
        // their contents.
        addOutputVerificationTest("MYT-614 List HashCode Depends On Int Elements",
                                  passPath + "ifaceCanaryHashCodeValueElements.mt");

        // Item 5: hashCode() of a native-store HashMap/HashSet was always 0
        // (the .mt bodies read script arrays the store leaves empty).
        addOutputVerificationTest("MYT-614 Native-Store HashMap/HashSet HashCode Depends On Contents",
                                  passPath + "ifaceCanaryNativeStoreHashCode.mt");

        // Item 3: xs.add(1, 2) on a List<Int> compiled and failed only at run
        // time. Pinned to the compile error a class receiver gets.
        addTestFromFile("MYT-614 Interface Method Called With Too Many Arguments",
                        errorPath + "ifaceCanaryWrongArity.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'add' expects 1 parameter(s) but got 2");

        addTestFromFile("MYT-614 Interface Method Called With Too Few Arguments",
                        errorPath + "ifaceWrongArityTooFew.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'set' expects 2 parameter(s) but got 1");

        addTestFromFile("MYT-614 Inherited Interface Method Called With No Arguments",
                        errorPath + "ifaceWrongArityInheritedNoArgs.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'add' expects 1 parameter(s) but got 0");

        // === MYT-614 ITEM 2: ARGUMENTS OF INTERFACE CALLS ARE BOXED ===
        // Output cannot tell a raw int from a boxed Int (the runtime re-boxes
        // a raw int wherever it is used, and since item 4 they hash alike), so
        // the callback reads what the callee stored.
        addCallbackTest("MYT-614 Interface Call Arguments Are Boxed",
                        passPath + "ifaceArgBoxingBootstrap.mt",
                        [](services::ScriptAPI& api) { checkInterfaceArgumentsBoxed(api); });

        addOutputVerificationTest("MYT-614 Inherited Interface Method Boxed Argument HotLoop",
                                  passPath + "ifaceInheritedArgBoxingHot.mt");

        addOutputVerificationTest("MYT-614 Interface Method Named Like A Top-Level Function",
                                  passPath + "ifaceMethodNamedLikeTopLevelFunction.mt");

        // === MYT-614 ITEM 4: NATIVE hashCode(x) ON BOXED VALUES ===
        addOutputVerificationTest("MYT-614 HashCode Of A Box Through A Type Parameter",
                                  passPath + "hashCodeBoxThroughTypeParameter.mt");

        addOutputVerificationTest("MYT-614 List HashCode Depends On String Elements",
                                  passPath + "listHashCodeStringElements.mt");

        addOutputVerificationTest("MYT-614 HashCode Of User Value Class Elements",
                                  passPath + "hashCodeUserValueClassElements.mt");

        // === MYT-614 ITEM 5: hashCode() OF NATIVE-STORE MAPS AND SETS ===
        addOutputVerificationTest("MYT-614 HashSet HashCode Follows Contents",
                                  passPath + "hashSetHashCodeContents.mt");

        addOutputVerificationTest("MYT-614 HashMap HashCode Follows Contents",
                                  passPath + "hashMapHashCodeContents.mt");

        addOutputVerificationTest("MYT-614 HashCode Through Interface Receivers Matches Class Receivers",
                                  passPath + "ifaceHashCodeMatchesClassReceiver.mt");

        addOutputVerificationTest("MYT-614 Native-Store HashCode HotLoop",
                                  passPath + "nativeStoreHashCodeHot.mt");

        // CANARY MYT-617, JIT only (hashCode variant, added by MYT-614): once
        // HashMap.hashCode() is compiled with its this.getKeys() /
        // this.getValues() call sites warmed by a script-path map, those calls
        // skip the native-store intercept on a store-backed map (the JIT's
        // inlined and direct-dispatch paths are guarded by class only), and
        // hashCode() returns 0 for it. --no-jit matches the .expected. Keep
        // failing per feedback_keep_failing_canary_tests.md.
        addOutputVerificationTest("CANARY Native-Store HashMap hashCode Zero After JIT Tier-Up With Mixed Map Kinds",
                                  passPath + "hashCodeMixedMapKindsJitCanary.mt");

        // === MYT-614 ITEM 6: JIT equals() ON A BOXED RECEIVER ===
        addOutputVerificationTest("MYT-614 JIT Box Equals On Generic Array Element HotLoop",
                                  passPath + "jitBoxEqualsOnGenericArrayElementHot.mt");

        addOutputVerificationTest("MYT-614 ArrayList<String> Search HotLoop",
                                  passPath + "arrayListStringSearchHot.mt");

        addOutputVerificationTest("MYT-614 Type-Parameter Receiver Equals With Primitive Argument HotLoop",
                                  passPath + "typeParamReceiverEqualsPrimitiveArgHot.mt");

        // CANARY MYT-617, JIT only (found by MYT-568 map_iteration_hot): after
        // tier-up, entryIterator() on a native-store HashMap<Int, Int> yields no
        // entries when a script-path HashMap<GridKey, Int> is iterated by keys
        // and by entries in the same loop. --no-jit matches the .expected.
        addOutputVerificationTest("CANARY Native-Store HashMap entryIterator Empty After JIT Tier-Up",
                                  passPath + "hashMapNativeStoreEntryIteratorJitCanary.mt");

        addCallbackTest("MYT-566 Interface And Class Twin Expected Files Identical",
                        "",
                        [](services::ScriptAPI&) { checkInterfaceTwinsIdentical(passPath); });

        // === MYT-569 STDLIB CONTRACT ===
        // Every stdlib name the runtime reads (constants/StdlibContract.hpp)
        // must exist in the loaded library; ArrayList, array and LinkedList
        // for-each must complete in both tiers.
        addCallbackTest("stdlibContractNames",
                        passPath + "stdlibContractBootstrap.mt",
                        [](services::ScriptAPI& api) { checkStdlibContractNames(api); });

        // HashMap<Int, Int> and HashSet<String> get the native store with every
        // intercepted method; a user-class-keyed map does not. Regression net
        // for MYT-257, which would replace the detection.
        addCallbackTest("stdlibContractNativeStoreAttached",
                        passPath + "stdlibContractBootstrap.mt",
                        [](services::ScriptAPI& api) { checkStdlibContractNativeStore(api); });
    }
}
