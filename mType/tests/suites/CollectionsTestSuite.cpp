#include "CollectionsTestSuite.hpp"

#include <cctype>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

#include "../../constants/StdlibContract.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/InterfaceDefinition.hpp"
#include "../../services/ScriptAPI.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/SpecializedCollections.hpp"
#include "../../value/ValueObject.hpp"
#include "../../value/ValueShim.hpp"
#include "../testFramework/TestTempDir.hpp"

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
        // (NativeStoreAttacher.cpp) uses. Methods: found on the class or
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

        // MYT-588 AC4: the unmodifiable wrappers extend no base class, so each
        // must DECLARE every method of its interface closure (through
        // `extends`), by name and parameter count. Interfaces have no default
        // methods: a wrapper that inherited a mutator from a base would accept
        // a write silently instead of throwing.
        void checkWrapperDeclaresInterface(const environment::Environment& env, const std::string& wrapper,
                                           const std::string& iface, Failures& failures)
        {
            auto classDef = env.findClass(wrapper);
            if (!classDef)
            {
                failures.push_back("class " + wrapper + " not found");
                return;
            }
            std::vector<std::string> pending{iface};
            std::unordered_set<std::string> seen;
            size_t checked = 0;
            while (!pending.empty())
            {
                const std::string base = pending.back().substr(0, pending.back().find('<'));
                pending.pop_back();
                auto def = seen.insert(base).second ? env.findInterface(base) : nullptr;
                if (!def) continue;
                for (const auto& sig : def->getMethodSignatures())
                {
                    ++checked;
                    bool declared = false;
                    for (const auto& method : classDef->getAllInstanceMethodOverloads(sig.name))
                        declared = declared || (method && method->getParameters().size() == sig.parameters.size() + 1);
                    if (!declared)
                        failures.push_back(wrapper + " does not declare " + base + "." + sig.name + "/" +
                                           std::to_string(sig.parameters.size()));
                }
                for (const auto& parent : def->getExtendedInterfaces())
                    pending.push_back(parent);
            }
            if (checked < 10)
                failures.push_back(wrapper + ": only " + std::to_string(checked) + " methods found in " + iface);
        }

        void checkUnmodifiableWrappers(services::ScriptAPI& api)
        {
            const environment::Environment& env = *api.getEnvironment();
            Failures failures;
            checkWrapperDeclaresInterface(env, "UnmodifiableList", "List", failures);
            checkWrapperDeclaresInterface(env, "UnmodifiableSet", "Set", failures);
            checkWrapperDeclaresInterface(env, "UnmodifiableMap", "Map", failures);
            if (!failures.empty())
            {
                std::string msg = "unmodifiable wrappers miss interface methods:";
                for (const auto& failure : failures)
                    msg += "\n  - " + failure;
                throw std::runtime_error(msg);
            }
        }

        // MYT-555: lib/reflect's Class.REFLECT_ABI is the engine's reflection ABI.
        void checkReflectAbi(const environment::Environment& env, Failures& failures)
        {
            auto classDef = env.findClass(contract::reflect::CLASS);
            auto field = classDef ? classDef->getField(contract::reflect::CLASS_ABI_FIELD) : nullptr;
            if (!field || !field->isStatic())
            {
                failures.push_back("Class (lib/reflect/Class.mt) has no static field " +
                                   std::string(contract::reflect::CLASS_ABI_FIELD));
                return;
            }
            const value::Value& abi = field->getValue();
            if (!value::isInt(abi) || value::asInt(abi) != contract::reflect::ABI_VERSION)
            {
                failures.push_back("Class." + std::string(contract::reflect::CLASS_ABI_FIELD) +
                                   " (lib/reflect/Class.mt) is not the engine's reflection ABI " +
                                   std::to_string(contract::reflect::ABI_VERSION));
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
            checkReflectAbi(env, failures);

            // GET_ITERATOR builds an ArrayIteratorHelper from one argument.
            auto helper = env.findClass(contract::arrayIteratorHelper::NAME);
            if (helper && !helper->findConstructor(1))
                failures.push_back(std::string(contract::arrayIteratorHelper::NAME) +
                                   " (lib/iterators/ArrayIteratorHelper.mt) has no one-argument constructor");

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
        // of `kind` keyed by `tag` (detection: NativeStoreAttacher.cpp).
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
            // MYT-620 (item 1): a subclass receiver calling an inherited
            // method (declared by Recorder<T>): not generic itself, generic,
            // and two levels down.
            checkRecordedArgumentIsBoxedInt(api, "viaSubclassReceiver", 8, failures);
            checkRecordedArgumentIsBoxedInt(api, "viaGenericSubclassReceiver", 9, failures);
            checkRecordedArgumentIsBoxedInt(api, "viaGrandChildReceiver", 10, failures);
            if (failures.empty())
                return;
            std::string msg = "arguments of calls through an interface-typed or subclass receiver must be "
                              "boxed like a class receiver's:";
            for (const auto& failure : failures)
                msg += "\n  - " + failure;
            throw std::runtime_error(msg);
        }

        // === MYT-570 ===

        void throwFailures(const std::string& heading, const Failures& failures)
        {
            if (failures.empty())
                return;
            std::string msg = heading;
            for (const auto& failure : failures)
                msg += "\n  - " + failure;
            throw std::runtime_error(msg);
        }

        // Each parity fixture prints one block per key kind, headed "== X ==".
        // Every block must be identical: a hand-edited .expected that matches a
        // diverging key kind fails here, not only in the golden comparison.
        const char* const kParityFixtures[] = {
            "hashMapParityCore", "hashMapParityIteration", "hashMapParityHashCode",
            "hashMapParityPutAll", "hashMapParityStreams", "hashMapContainsValueValueClass",
            "hashSetParityCore", "hashSetParityAlgebra", "hashSetParityHashCode",
            "hashMapParityHot", "hashSetParityHot",
            "hashMapNullKeyParity", "hashSetNullElementParity",  // MYT-571
            "mapParityNewMethodsNativeAndUserKey",                 // MYT-575
        };
        constexpr size_t kParityKeyKinds = 5;

        std::vector<std::string> parityBlocks(const std::string& normalized, bool& textOutsideBlocks)
        {
            std::vector<std::string> blocks;
            std::stringstream lines(normalized);
            std::string line;
            textOutsideBlocks = false;
            while (std::getline(lines, line))
            {
                const bool header = line.size() >= 6 && line.rfind("== ", 0) == 0 &&
                                    line.compare(line.size() - 3, 3, " ==") == 0;
                if (header)
                    blocks.emplace_back();
                else if (blocks.empty())
                    textOutsideBlocks = true;
                else
                    blocks.back() += line + "\n";
            }
            return blocks;
        }

        void checkParityBlocksIdentical(const std::string& dir)
        {
            Failures failures;
            for (const char* base : kParityFixtures)
            {
                bool outside = false;
                const auto blocks = parityBlocks(readNormalizedExpected(dir + base + ".expected"), outside);
                if (outside || blocks.size() != kParityKeyKinds)
                {
                    failures.push_back(std::string(base) + ".expected must hold exactly " +
                                       std::to_string(kParityKeyKinds) + " '== X ==' blocks");
                    continue;
                }
                for (size_t i = 1; i < blocks.size(); ++i)
                {
                    if (blocks[i] != blocks[0])
                    {
                        failures.push_back(std::string(base) + ".expected: block " +
                                           std::to_string(i + 1) + " differs from block 1");
                        break;
                    }
                }
            }
            throwFailures("MYT-570 parity: every key kind must print the same lines:", failures);
        }

        bool isIdentifierChar(char c)
        {
            return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
        }

        std::string withoutLineComments(const std::string& text)
        {
            std::string out;
            std::stringstream lines(text);
            std::string line;
            while (std::getline(lines, line))
            {
                const size_t comment = line.find("//");
                out += (comment == std::string::npos ? line : line.substr(0, comment)) + "\n";
            }
            return out;
        }

        std::string trimmedMethodName(std::string name)
        {
            if (!name.empty() && name.front() == '<')  // generic method: "<R> map"
                name = name.substr(name.find('>') + 1);
            const size_t first = name.find_first_not_of(" \t");
            const size_t last = name.find_last_not_of(" \t");
            return first == std::string::npos ? "" : name.substr(first, last - first + 1);
        }

        // Name and body (between its braces) of each `function NAME(...)` in source.
        std::vector<std::pair<std::string, std::string>> methodBodies(const std::string& source)
        {
            std::vector<std::pair<std::string, std::string>> bodies;
            const std::string keyword = "function ";
            for (size_t at = source.find(keyword); at != std::string::npos; at = source.find(keyword, at + 1))
            {
                if (at > 0 && isIdentifierChar(source[at - 1]))
                    continue;
                const size_t nameStart = at + keyword.size();
                const size_t paren = source.find('(', nameStart);
                const size_t open = paren == std::string::npos ? paren : source.find('{', paren);
                if (open == std::string::npos)
                    break;
                int depth = 0;
                size_t close = open;
                for (; close < source.size(); ++close)
                {
                    if (source[close] == '{')
                        ++depth;
                    else if (source[close] == '}' && --depth == 0)
                        break;
                }
                bodies.emplace_back(trimmedMethodName(source.substr(nameStart, paren - nameStart)),
                                    source.substr(open + 1, close - open - 1));
            }
            return bodies;
        }

        bool readsField(const std::string& body, const std::string& field)
        {
            const std::string needle = "this." + field;
            for (size_t at = body.find(needle); at != std::string::npos; at = body.find(needle, at + 1))
            {
                const size_t end = at + needle.size();
                if ((at == 0 || !isIdentifierChar(body[at - 1])) &&
                    (end == body.size() || !isIdentifierChar(body[end])))
                    return true;
            }
            return false;
        }

        bool isInterceptedName(const contract::ContractType& type, const std::string& name)
        {
            for (const auto& method : type.methods)
                if (name == method.name)
                    return true;
            return false;
        }

        // On a store-backed instance the storage fields stay empty, so a method
        // the store does not intercept must read through the accessors. The
        // constructors (not `function`s) and the private resize(), which only
        // the intercepted put/add call, are exempt.
        void checkStoreBackedBodies(const contract::ContractType& type, Failures& failures)
        {
            const std::string path = std::string("mType/tests/testFiles/lib/") + type.libFile;
            std::ifstream in(path, std::ios::binary);
            if (!in)
            {
                failures.push_back("cannot open " + path);
                return;
            }
            const std::string source((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            size_t checked = 0;
            for (const auto& [name, body] : methodBodies(withoutLineComments(source)))
            {
                if (isInterceptedName(type, name) || name == "resize")
                    continue;
                ++checked;
                for (const char* field : type.fields)
                    if (readsField(body, field))
                        failures.push_back(std::string(type.name) + "." + name + " reads this." + field +
                                           ", which is empty on a store-backed instance");
            }
            if (checked == 0)
                failures.push_back("found no method bodies to check in " + path);
        }

        void checkStoreBackedBodiesReadThroughAccessors()
        {
            Failures failures;
            checkStoreBackedBodies(contractClass(contract::hashMap::NAME), failures);
            checkStoreBackedBodies(contractClass(contract::hashSet::NAME), failures);
            throwFailures("MYT-570: a HashMap / HashSet method the native store does not intercept must "
                          "read through the accessors (getKeys/getValues/toArray), not the fields:",
                          failures);
        }

        // `make` (nativeStoreBootstrap.mt) returns a collection built in a loop
        // the JIT OSR-compiles; it must carry the native store `kind` / `tag`
        // (NONE = shape store) holding `expectedSize` entries.
        // `Host` runs the bootstrap from source or from bytecode.
        template <class Host>
        void expectStore(Host& api, const std::string& make,
                         value::SpecializedCollectionStorage::Kind kind, value::PrimitiveTypeTag tag,
                         size_t expectedSize, Failures& failures)
        {
            using Mode = value::SpecializedCollectionStorage::Mode;
            const value::Value collection = api.callFunction(make);
            const auto* store = nativeStoreOf(collection);
            const Mode mode = tag == value::PrimitiveTypeTag::NONE ? Mode::SHAPE : Mode::PRIMITIVE;
            if (!store)
                failures.push_back(make + "() returned a collection without a native store");
            else if (store->getKind() != kind || store->getKeyTag() != tag || store->getMode() != mode)
                failures.push_back(make + "() returned a native store of the wrong kind or key type");
            else if (store->size() != expectedSize)
                failures.push_back(make + "() returned a native store with " + std::to_string(store->size()) +
                                   " entries, not " + std::to_string(expectedSize));
        }

        template <class Host>
        void checkStoreAttachedInCompiledCode(Host& api)
        {
            using Kind = value::SpecializedCollectionStorage::Kind;
            using Tag = value::PrimitiveTypeTag;
            Failures failures;
            expectStore(api, "intIntMapLoop", Kind::MAP, Tag::INT, 1, failures);
            expectStore(api, "stringSetLoop", Kind::SET, Tag::STRING, 1, failures);
            // MYT-621 (item 7): the shape store, for an int-only key class with
            // synthesized equals/hashCode. A callback bootstrap used to be
            // compiled without the optimizer passes
            // (ScriptInterpreter::parseAndRegisterClasses), so the class had
            // neither there and was not shape-eligible.
            expectStore(api, "cellKeyMapLoop", Kind::MAP, Tag::NONE, 2, failures);
            expectStore(api, "genericSetLoop", Kind::SET, Tag::INT, 0, failures);
            expectStore(api, "unionLoop", Kind::SET, Tag::INT, 3, failures);
            const value::Value gridMap = api.callFunction("gridKeyMapLoop");
            if (!value::isAnyObject(gridMap))
                failures.push_back("gridKeyMapLoop() did not return a HashMap");
            else if (nativeStoreOf(gridMap))
                failures.push_back("gridKeyMapLoop() returned a native store; a GridKey map must run HashMap.mt");
            throwFailures("MYT-570: a HashMap / HashSet created by compiled code must get the native store "
                          "the interpreter attaches:", failures);
        }

        // A key the store cannot hold: the map drops the store and keeps every
        // entry in its own fields. A host reading a field sees the entries of
        // a store-backed map too.
        void checkForeignKeyReleasesStore(services::ScriptAPI& api)
        {
            Failures failures;
            const value::Value map = api.callFunction("foreignCellKeyMapLoop");
            if (nativeStoreOf(map))
                failures.push_back("a map with a subclass key still has the native store");
            if (value::asInt(api.getField(map, contract::hashMap::COUNT)) != 3)
                failures.push_back("a map with a subclass key does not hold its 3 entries");

            const value::Value plain = api.callFunction("cellKeyMapLoop");
            if (!nativeStoreOf(plain))
                failures.push_back("a map without a subclass key lost the native store");
            if (value::asInt(api.getField(plain, contract::hashMap::COUNT)) != 2)
                failures.push_back("the count field of a store-backed map does not show its 2 entries");
            if (value::asInt(api.callMethod(plain, contract::hashMap::SIZE)) != 2)
                failures.push_back("a map lost entries when its field was read");
            throwFailures("A HashMap must keep the entries its native store cannot hold:", failures);
        }

        // The int inside an Int, whichever form the box takes.
        bool intValueOf(const value::Value& v, int64_t& out)
        {
            value::Value inner = v;
            if (value::isValueObject(v))
            {
                const auto box = value::asValueObject(v);
                inner = box ? box->getFieldByIndex(0) : value::Value();
            }
            else if (value::isAnyObject(v))
            {
                const auto* obj = value::asObjectInstanceRaw(v);
                inner = obj ? obj->getFieldValue(contract::box::VALUE) : value::Value();
            }
            if (!value::isInt(inner))
                return false;
            out = value::asInt(inner);
            return true;
        }

        void expectInt(const value::Value& v, int64_t expected, const std::string& what, Failures& failures)
        {
            int64_t actual = 0;
            if (!intValueOf(v, actual) || actual != expected)
                failures.push_back(what + " did not return " + std::to_string(expected));
        }

        // ScriptAPI::callMethod reaches VirtualMachine::invokeMethod, which ran
        // the HashMap.mt body against a store-backed map's empty fields.
        void checkCallMethodOnStoreBackedMap(services::ScriptAPI& api)
        {
            const value::Value map = api.callFunction("makeIntIntMapOfThree");
            const auto* store = nativeStoreOf(map);
            if (!store)
                throw std::runtime_error("makeIntIntMapOfThree() returned a map without a native store");
            Failures failures;
            expectInt(api.callMethod(map, "size"), 3, "callMethod(map, \"size\")", failures);
            const value::Value has = api.callMethod(map, "containsKey", { value::Value(int64_t{2}) });
            if (!value::isBool(has) || !value::asBool(has))
                failures.push_back("callMethod(map, \"containsKey\", 2) did not return true");
            expectInt(api.callMethod(map, "get", { value::Value(int64_t{3}) }), 30,
                      "callMethod(map, \"get\", 3)", failures);
            api.callMethod(map, "put", { value::Value(int64_t{4}), value::Value(int64_t{40}) });
            if (store->size() != 4)
                failures.push_back("callMethod(map, \"put\", 4, 40) did not reach the native store");
            throwFailures("MYT-570: ScriptAPI::callMethod on a store-backed map must answer from the "
                          "native store:", failures);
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

        // Was "CANARY HashMap Contains Value Value-Class Dispatch" (MYT-351),
        // then "HashMap Contains Value (Native Store)". Since MYT-570 the
        // native store no longer intercepts containsValue: the HashMap.mt body
        // runs on every map and compares with V.equals. Value-class and
        // user-class values on every key kind: hashMapContainsValueValueClass.
        addOutputVerificationTest("HashMap Contains Value",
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

        addOutputVerificationTest("Stack Empty Ops Throw (MYT-571)",
                                  passPath + "stackEmptyOps.mt");

        addOutputVerificationTest("Stack Peek After Push/Pop",
                                  passPath + "stackPeekAfterPushPop.mt");

        addOutputVerificationTest("ArrayQueue Empty Ops Throw (MYT-571)",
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

        // Since MYT-571 these throw NoSuchElementException at the empty
        // pop/dequeue/peek itself; the dereference after it is never reached.
        // The test names keep "Deref NPE" from when null was returned.
        addTestFromFile("Stack Pop Empty Deref NPE",
                        errorPath + "stackPopEmptyDeref_error.mt",
                        TestType::ERROR_EXPECTED,
                        "NoSuchElementException: Stack.pop: stack is empty");

        addTestFromFile("ArrayQueue Dequeue Empty Deref NPE",
                        errorPath + "arrayQueueDequeueEmptyDeref_error.mt",
                        TestType::ERROR_EXPECTED,
                        "NoSuchElementException: ArrayQueue.dequeue: queue is empty");

        addTestFromFile("ArrayQueue Peek Empty Deref NPE",
                        errorPath + "arrayQueuePeekEmptyDeref_error.mt",
                        TestType::ERROR_EXPECTED,
                        "NoSuchElementException: ArrayQueue.peek: queue is empty");

        // === LIFECYCLE / STRESS EDGE CASES ===
        addOutputVerificationTest("LinkedList Drain And Reuse",
                                  passPath + "linkedListDrainAndReuse.mt");

        addOutputVerificationTest("HashMap 5000 Colliding Puts With Removes",
                                  passPath + "hashMapManyAddsAfterCollisions.mt");
        limitLastTest(TestDeadline::kLongLimit);  // 30 s with --no-jit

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

        // Since MYT-571 Stack has no Deque stubs: addLast/removeLast/remove are
        // implemented and enqueue adds to the rear (the bottom).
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
                        "Method 'contains' expects 1 parameter(s) but got 2");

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

        // MYT-620 (item 1): a subclass receiver's call to an inherited method
        // is checked against the declaring class's signature (the callback
        // above covers the boxing).
        addTestFromFile("MYT-620 Inherited Method Argument Checked Through A Subclass Receiver",
                        errorPath + "myt620InheritedMethodWrongArgument_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Method 'add' parameter 1 expects Int but got String");

        addOutputVerificationTest("MYT-614 Interface Method Named Like A Top-Level Function",
                                  passPath + "ifaceMethodNamedLikeTopLevelFunction.mt");

        // === MYT-614 ITEM 4: NATIVE hashCode(x) ON BOXED VALUES ===
        addOutputVerificationTest("MYT-614 HashCode Of A Box Through A Type Parameter",
                                  passPath + "hashCodeBoxThroughTypeParameter.mt");

        addOutputVerificationTest("MYT-614 List HashCode Depends On String Elements",
                                  passPath + "listHashCodeStringElements.mt");

        addOutputVerificationTest("MYT-614 HashCode Of User Value Class Elements",
                                  passPath + "hashCodeUserValueClassElements.mt");

        // MYT-621 (items 2, 3): the native store grows and sizes like HashMap.mt
        addOutputVerificationTest("MYT-621 Native Store Iterates In HashMap.mt's Order",
                                  passPath + "myt621NativeStoreIterationOrder.mt");

        // MYT-620 (item 8) / MYT-621 (item 6): an element's declared hashCode()
        addOutputVerificationTest("MYT-620 Collection HashCode Uses The Element's Own HashCode",
                                  passPath + "myt620CollectionHashCodeUsesElementHashCode.mt");

        // === MYT-614 ITEM 5: hashCode() OF NATIVE-STORE MAPS AND SETS ===
        addOutputVerificationTest("MYT-614 HashSet HashCode Follows Contents",
                                  passPath + "hashSetHashCodeContents.mt");

        addOutputVerificationTest("MYT-614 HashMap HashCode Follows Contents",
                                  passPath + "hashMapHashCodeContents.mt");

        addOutputVerificationTest("MYT-614 HashCode Through Interface Receivers Matches Class Receivers",
                                  passPath + "ifaceHashCodeMatchesClassReceiver.mt");

        addOutputVerificationTest("MYT-614 Native-Store HashCode HotLoop",
                                  passPath + "nativeStoreHashCodeHot.mt");

        // MYT-617 (hashCode variant, added by MYT-614; was a CANARY until
        // MYT-570): once HashMap.hashCode() is compiled with its
        // this.getKeys() / this.getValues() call sites warmed by a script-path
        // map, those calls skipped the native-store check on a store-backed
        // map (the JIT's inlined and direct paths guard by class only), and
        // hashCode() returned 0. Fixed by NativeStoreCallGate (vm/jit).
        addOutputVerificationTest("MYT-617 Native-Store HashMap hashCode After JIT Tier-Up With Mixed Map Kinds",
                                  passPath + "hashCodeMixedMapKindsJitCanary.mt");

        // === MYT-614 ITEM 6: JIT equals() ON A BOXED RECEIVER ===
        addOutputVerificationTest("MYT-614 JIT Box Equals On Generic Array Element HotLoop",
                                  passPath + "jitBoxEqualsOnGenericArrayElementHot.mt");

        addOutputVerificationTest("MYT-614 ArrayList<String> Search HotLoop",
                                  passPath + "arrayListStringSearchHot.mt");

        addOutputVerificationTest("MYT-614 Type-Parameter Receiver Equals With Primitive Argument HotLoop",
                                  passPath + "typeParamReceiverEqualsPrimitiveArgHot.mt");

        // MYT-617 (found by MYT-568 map_iteration_hot; was a CANARY until
        // MYT-570): after tier-up, entryIterator() on a native-store
        // HashMap<Int, Int> yielded no entries when a script-path
        // HashMap<GridKey, Int> was iterated by keys and by entries in the same
        // loop. Fixed by NativeStoreCallGate (vm/jit).
        addOutputVerificationTest("MYT-617 Native-Store HashMap entryIterator After JIT Tier-Up With Mixed Map Kinds",
                                  passPath + "hashMapNativeStoreEntryIteratorJitCanary.mt");

        addCallbackTest("MYT-566 Interface And Class Twin Expected Files Identical",
                        "",
                        [](services::ScriptAPI&) { checkInterfaceTwinsIdentical(passPath); });

        // === MYT-570 HASHMAP / HASHSET PARITY ===
        // One generic scenario per fixture runs against five key kinds with the
        // same logical content: GridKey (hand-written equals/hashCode) and
        // PinKey (value class without equals) run HashMap.mt / HashSet.mt; Int,
        // String and CellKey (synthesized equals) get the native store. Every
        // "== X ==" block must print the same lines (MYT-570 Parity Blocks
        // Identical). Regression net for MYT-257, which would replace the store.
        addOutputVerificationTest("MYT-570 HashMap Parity: Core Methods",
                                  passPath + "hashMapParityCore.mt");
        addOutputVerificationTest("MYT-570 HashMap Parity: Views And Iterators",
                                  passPath + "hashMapParityIteration.mt");
        addOutputVerificationTest("MYT-570 HashMap Parity: hashCode",
                                  passPath + "hashMapParityHashCode.mt");
        addOutputVerificationTest("MYT-570 HashMap Parity: putAll",
                                  passPath + "hashMapParityPutAll.mt");
        addOutputVerificationTest("MYT-570 HashMap Parity: Streams",
                                  passPath + "hashMapParityStreams.mt");
        addOutputVerificationTest("MYT-570 HashMap containsValue With Value-Class And User-Class Values",
                                  passPath + "hashMapContainsValueValueClass.mt");
        addOutputVerificationTest("MYT-570 HashSet Parity: Core Methods",
                                  passPath + "hashSetParityCore.mt");
        addOutputVerificationTest("MYT-570 HashSet Parity: Set Algebra",
                                  passPath + "hashSetParityAlgebra.mt");
        addOutputVerificationTest("MYT-570 HashSet Parity: hashCode",
                                  passPath + "hashSetParityHashCode.mt");
        // All five key kinds interleaved at the same call sites past the JIT
        // thresholds (MYT-617), creating collections in compiled code (bug 4).
        addOutputVerificationTest("MYT-570 HashMap Parity HotLoop",
                                  passPath + "hashMapParityHot.mt");
        addOutputVerificationTest("MYT-570 HashSet Parity HotLoop",
                                  passPath + "hashSetParityHot.mt");
        addCallbackTest("MYT-570 Parity Blocks Identical",
                        "",
                        [](services::ScriptAPI&) { checkParityBlocksIdentical(passPath); });

        // Acceptance 4: only intercepted methods may read the storage fields.
        addCallbackTest("MYT-570 Store-Backed Bodies Read Through Accessors",
                        "",
                        [](services::ScriptAPI&) { checkStoreBackedBodiesReadThroughAccessors(); });

        // Bug 3: reflection, ScriptAPI and plugins call through
        // VirtualMachine::invokeMethod, which skipped the native store.
        addOutputVerificationTest("MYT-570 Reflection Method.invoke On A Store-Backed Map",
                                  passPath + "hashMapReflectionInvokeNativeStore.mt");
        addCallbackTest("MYT-570 ScriptAPI callMethod On A Store-Backed Map",
                        passPath + "nativeStoreBootstrap.mt",
                        [](services::ScriptAPI& api) { checkCallMethodOnStoreBackedMap(api); });

        // Bug 4: a HashMap / HashSet created by JIT-compiled code got no store.
        addCallbackTest("MYT-570 Native Store Attached To Collections Created By Compiled Code",
                        passPath + "nativeStoreBootstrap.mt",
                        [](services::ScriptAPI& api) { checkStoreAttachedInCompiledCode(api); });

        // === Keys the native store cannot hold exactly ===
        // They were dropped without an error (a subclass of the key class), or
        // came back as a copy (every key of a class).
        for (const char* fixture : {"foreignKeysKeepEntries", "foreignKeysUserEquality", "foreignKeyInHotLoop",
                                    "nativeStoreKeepsKeyObjects", "foreignKeysReflection"})
        {
            addOutputVerificationTest(std::string("Native Store ") + fixture, passPath + fixture + ".mt");
            addMtcRoundTripTest(std::string("Native Store ") + fixture + " (.mtc)", passPath + fixture + ".mt");
        }
        // MYT-745: every kind of key, with removal, growth and iteration order.
        addOutputVerificationTest("MYT-745 Native Store Key Kinds", passPath + "myt745NativeStoreKeys.mt");
        addMtcRoundTripTest("MYT-745 Native Store Key Kinds (.mtc)", passPath + "myt745NativeStoreKeys.mt");
        addCallbackTest("Native Store Released For A Key It Cannot Hold",
                        passPath + "nativeStoreBootstrap.mt",
                        [](services::ScriptAPI& api) { checkForeignKeyReleasesStore(api); });

        addCallbackTest("MYT-570 Native Store Attached When Loaded From .mtc", "",
                        [this](services::ScriptAPI&) {
                            const std::string mtc = (TestTempDir::path() / "nativeStoreBootstrap.mtc").string();
                            services::ScriptInterpreter compiler;
                            compiler.compileToFile(passPath + "nativeStoreBootstrap.mt", mtc);
                            services::ScriptInterpreter fromBytecode;
                            fromBytecode.loadCompiledBytecode(mtc);
                            checkStoreAttachedInCompiledCode(fromBytecode);
                        });

        // === MYT-571 FAIL-LOUD COLLECTIONS ===
        // A misused collection throws a typed exception (lib/exceptions/):
        // IllegalArgumentException for a null element or key,
        // IndexOutOfBoundsException for an index out of range,
        // NoSuchElementException on an empty collection or an exhausted
        // iterator. Nothing is printed. Null reaches a collection only through
        // an interface-typed receiver (class receivers reject it, MT-E2007).
        addTestFromFile("MYT-571 ArrayList add(null) Throws",
                        errorPath + "arrayListAddNullThrows.mt",
                        TestType::ERROR_EXPECTED,
                        "IllegalArgumentException: ArrayList.add: element cannot be null");

        // String keys run on the native store, which declines a null key so
        // the HashMap.mt body throws (CallOutcome::NULL_KEY).
        addTestFromFile("MYT-571 HashMap put(null, v) Throws",
                        errorPath + "hashMapPutNullKeyThrows.mt",
                        TestType::ERROR_EXPECTED,
                        "IllegalArgumentException: HashMap.put: key cannot be null");

        addTestFromFile("MYT-571 Stack push(null) Throws",
                        errorPath + "stackPushNullThrows.mt",
                        TestType::ERROR_EXPECTED,
                        "IllegalArgumentException: Stack.push: element cannot be null");

        addTestFromFile("MYT-571 LinkedList get Out Of Bounds Throws",
                        errorPath + "linkedListGetOutOfBoundsThrows.mt",
                        TestType::ERROR_EXPECTED,
                        "IndexOutOfBoundsException: Index 5 out of bounds for size 2");

        addTestFromFile("MYT-571 ArrayList removeAt Out Of Bounds Throws",
                        errorPath + "arrayListRemoveAtOutOfBoundsThrows.mt",
                        TestType::ERROR_EXPECTED,
                        "IndexOutOfBoundsException: Index 3 out of bounds for size 1");

        addTestFromFile("MYT-571 ArrayList first() On Empty Throws",
                        errorPath + "arrayListFirstEmptyThrows.mt",
                        TestType::ERROR_EXPECTED,
                        "NoSuchElementException: ArrayList.first: list is empty");

        addTestFromFile("MYT-571 Stack pop() On Empty Throws",
                        errorPath + "stackPopEmptyThrows.mt",
                        TestType::ERROR_EXPECTED,
                        "NoSuchElementException: Stack.pop: stack is empty");

        addTestFromFile("MYT-571 ArrayQueue dequeue() On Empty Throws",
                        errorPath + "arrayQueueDequeueEmptyThrows.mt",
                        TestType::ERROR_EXPECTED,
                        "NoSuchElementException: ArrayQueue.dequeue: queue is empty");

        // Every exception above, caught by its own type and as RuntimeException.
        addOutputVerificationTest("MYT-571 Collection Exceptions Are Catchable",
                                  passPath + "collectionExceptionsAreCatchable.mt");

        // Null keys and elements through Map / Set receivers for the five key
        // kinds; registered in kParityFixtures, so the blocks must agree.
        addOutputVerificationTest("MYT-571 HashMap Null Key Parity",
                                  passPath + "hashMapNullKeyParity.mt");
        addOutputVerificationTest("MYT-571 HashSet Null Element Parity",
                                  passPath + "hashSetNullElementParity.mt");

        // AC6: the former stubs. Stack.remove / addLast / removeLast and
        // ArrayQueue.remove are implemented; Stack.enqueue adds to the rear
        // (the bottom), as Deque documents; Stack.toArray runs top to bottom,
        // the iterator's order.
        addOutputVerificationTest("MYT-571 Stack remove(T)",
                                  passPath + "stackRemoveItem.mt");
        addOutputVerificationTest("MYT-571 Stack toArray Matches Iterator And Deque Ends",
                                  passPath + "stackToArrayMatchesIterator.mt");
        addOutputVerificationTest("MYT-571 ArrayQueue remove(T)",
                                  passPath + "arrayQueueRemoveItem.mt");

        // AC7: resize() grows from capacity 0 (an empty JSON list).
        addOutputVerificationTest("MYT-571 Empty JSON List Then Add",
                                  passPath + "jsonEmptyListThenAdd.mt");

        // === MYT-573 ABSTRACT BASE CLASSES ===
        // AbstractCollection / AbstractList / AbstractSet / AbstractMap write
        // equals, hashCode, toString, addAll, indexOf, the set algebra and
        // putAll once. Collection and Map declare equals/toString so they
        // resolve on interface-typed receivers.
        addOutputVerificationTest("MYT-573 toString On All Six Collections",
                                  passPath + "collectionToStringAllSix.mt");
        addOutputVerificationTest("MYT-573 Map toString",
                                  passPath + "mapToString.mt");
        addOutputVerificationTest("MYT-573 List equals Across Implementations",
                                  passPath + "listEqualsAcrossImplementations.mt");
        addOutputVerificationTest("MYT-741 equals Across Type Arguments",
                                  passPath + "equalsAcrossTypeArguments.mt");
        addOutputVerificationTest("MYT-573 Set equals Is Unordered",
                                  passPath + "setEqualsUnordered.mt");
        addOutputVerificationTest("MYT-573 Map equals With Native And User Keys",
                                  passPath + "mapEqualsNativeAndUserKey.mt");
        addOutputVerificationTest("MYT-573 hashCode Consistent With equals",
                                  passPath + "collectionHashCodeConsistentWithEquals.mt");
        addOutputVerificationTest("MYT-573 Base-Class Methods HotLoop",
                                  passPath + "abstractBaseDispatchHot.mt");

        // === MYT-574 COLLECTION AND LIST API ===
        // Declared on Collection / List / Queue / Deque and written once in
        // AbstractCollection / AbstractList where public primitives suffice.
        addOutputVerificationTest("MYT-574 isEmpty On All Six Collections",
                                  passPath + "collectionIsEmptyAlias.mt");
        addOutputVerificationTest("MYT-574 Collection forEach",
                                  passPath + "collectionForEach.mt");
        addOutputVerificationTest("MYT-574 forEach Mutates Captured Locals HotLoop",
                                  passPath + "collectionForEachCapturedCounter.mt");
        addOutputVerificationTest("MYT-574 Collection removeIf",
                                  passPath + "collectionRemoveIf.mt");
        addOutputVerificationTest("MYT-574 addRange containsAll removeAll retainAll",
                                  passPath + "collectionBulkOps.mt");
        addOutputVerificationTest("MYT-574 Bulk Operations With The Receiver As Argument",
                                  passPath + "collectionBulkOpsSelfArgument.mt");
        addOutputVerificationTest("MYT-574 stream() Through Collection Receivers",
                                  passPath + "collectionStreamViaInterface.mt");
        addOutputVerificationTest("MYT-574 List add(index, item)",
                                  passPath + "listInsert.mt");
        addOutputVerificationTest("MYT-574 List subList Is A Copy",
                                  passPath + "listSubListIsCopy.mt");
        addOutputVerificationTest("MYT-574 List sort(Comparator)",
                                  passPath + "listSortComparator.mt");
        addOutputVerificationTest("MYT-574 List firstOrNull lastOrNull",
                                  passPath + "listFirstOrNull.mt");
        addOutputVerificationTest("MYT-574 Queue And Deque peek...OrNull",
                                  passPath + "queuePeekOrNull.mt");
        addOutputVerificationTest("MYT-574 ArrayList Initial Capacity",
                                  passPath + "arrayListInitialCapacity.mt");
        addOutputVerificationTest("MYT-574 LinkedList removeEvery",
                                  passPath + "linkedListRemoveEvery.mt");
        addTestFromFile("MYT-574 List add(index, item) Out Of Bounds Throws",
                        errorPath + "listInsertOutOfBoundsThrows.mt",
                        TestType::ERROR_EXPECTED,
                        "IndexOutOfBoundsException: Index 2 out of bounds for size 1");
        addTestFromFile("MYT-574 subList Bad Range Throws",
                        errorPath + "listSubListBadRangeThrows.mt",
                        TestType::ERROR_EXPECTED,
                        "IndexOutOfBoundsException: Range [2, 1) out of bounds for size 2");
        addTestFromFile("MYT-574 firstOrNull Result Used Without A Null Check",
                        errorPath + "firstOrNullUncheckedUse_error.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot call method 'getValue' on nullable receiver");

        // === MYT-575 MAP API ===
        // Declared on Map, written once in AbstractMap through get/put/
        // containsKey/remove/getKeys/getValues/size (correct on store-backed maps).
        addOutputVerificationTest("MYT-575 Map getOrDefault And isEmpty",
                                  passPath + "mapGetOrDefault.mt");
        addOutputVerificationTest("MYT-575 Map putIfAbsent",
                                  passPath + "mapPutIfAbsent.mt");
        addOutputVerificationTest("MYT-575 Map computeIfAbsent Calls Its Function Once",
                                  passPath + "mapComputeIfAbsentCalledOnce.mt");
        addOutputVerificationTest("MYT-575 Map computeIfPresent",
                                  passPath + "mapComputeIfPresent.mt");
        addOutputVerificationTest("MYT-575 Word Count With merge",
                                  passPath + "mapMergeWordCount.mt");
        addOutputVerificationTest("MYT-575 Map forEachEntry",
                                  passPath + "mapForEachEntry.mt");
        addOutputVerificationTest("MYT-575 keys values entries Are Snapshots",
                                  passPath + "mapKeysValuesEntriesSnapshots.mt");
        addOutputVerificationTest("MYT-575 For-Each Over entries() Through A Map Receiver",
                                  passPath + "mapEntriesForEachViaInterface.mt");
        addOutputVerificationTest("MYT-575 Grouping With computeIfAbsent",
                                  passPath + "mapGroupingIdiom.mt");
        addOutputVerificationTest("MYT-575 New Map Methods Parity Native And User Keys",
                                  passPath + "mapParityNewMethodsNativeAndUserKey.mt");
        addOutputVerificationTest("MYT-575 merge And getOrDefault HotLoop",
                                  passPath + "mapMergeHot.mt");

        // === MYT-576 NATURAL ORDERING AND ONE STABLE SORT ===
        // Int/Float/String/Bool implement Comparable<Self>; Comparators builds
        // comparators; SortUtils.sort is a stable iterative merge sort.
        addOutputVerificationTest("MYT-576 Natural Order Of Int",
                                  passPath + "sortNaturalInt.mt");
        addOutputVerificationTest("MYT-576 Natural Order Of String",
                                  passPath + "sortNaturalString.mt");
        addOutputVerificationTest("MYT-576 Natural Order Of Float And Bool",
                                  passPath + "sortNaturalFloat.mt");
        addOutputVerificationTest("MYT-576 User Comparable Classes",
                                  passPath + "sortUserComparable.mt");
        addOutputVerificationTest("MYT-576 Comparators naturalOrder And reverseOrder",
                                  passPath + "comparatorsNaturalAndReverse.mt");
        addOutputVerificationTest("MYT-576 Comparators comparing",
                                  passPath + "comparatorsComparingKey.mt");
        addOutputVerificationTest("MYT-576 Comparators thenComparing",
                                  passPath + "comparatorsThenComparing.mt");
        addOutputVerificationTest("MYT-576 Comparators reversed",
                                  passPath + "comparatorsReversed.mt");
        addOutputVerificationTest("MYT-576 Sort Is Stable",
                                  passPath + "sortIsStable.mt");
        addOutputVerificationTest("MYT-576 Sorted And Reversed 20000 Elements",
                                  passPath + "sortLargeSortedInput.mt");

        // === MYT-582 JAVA-SHAPED OVERLOADS ===
        // add(int index, T item) beside add(T item), told apart by arity
        // (MYT-581); each overload through class and interface receivers.
        addOutputVerificationTest("MYT-582 List add(index, item) Overload",
                                  passPath + "listAddAtIndexOverload.mt");
        addOutputVerificationTest("MYT-582 Overloads Via Class And Interface Receivers",
                                  passPath + "overloadsViaInterfaceReceiver.mt");
        addOutputVerificationTest("MYT-582 Overloads HotLoop",
                                  passPath + "overloadsHot.mt");

        // === MYT-583 REMOVED NAMES (THE BREAKING RELEASE) ===
        addTestFromFile("MYT-583 Removed Name empty",
                        errorPath + "removedNameEmpty.mt",
                        TestType::ERROR_EXPECTED,
                        "Instance method 'empty' not found in class 'ArrayList'");

        // === MYT-584 ARRAYDEQUE; DEQUE EXTENDS QUEUE; STACK WITH NO STUBS ===
        addOutputVerificationTest("MYT-584 ArrayDeque Both Ends",
                                  passPath + "arrayDequeBothEnds.mt");
        addOutputVerificationTest("MYT-584 ArrayDeque Wrap Around",
                                  passPath + "arrayDequeWrapAround.mt");
        addOutputVerificationTest("MYT-584 ArrayDeque Grow While Wrapped",
                                  passPath + "arrayDequeGrowWhileWrapped.mt");
        addOutputVerificationTest("MYT-584 ArrayDeque As Stack",
                                  passPath + "arrayDequeAsStack.mt");
        addOutputVerificationTest("MYT-584 ArrayDeque As Queue",
                                  passPath + "arrayDequeAsQueue.mt");
        addOutputVerificationTest("MYT-584 Every Deque Is A Queue",
                                  passPath + "dequeIsAQueue.mt");
        addOutputVerificationTest("MYT-584 LinkedList As Queue",
                                  passPath + "linkedListAsQueue.mt");
        addOutputVerificationTest("MYT-584 Stack Implements Deque With No Stubs",
                                  passPath + "stackNoStubs.mt");
        addOutputVerificationTest("MYT-584 ArrayDeque JSON Round Trip",
                                  passPath + "arrayDequeJson.mt");
        addOutputVerificationTest("MYT-584 ArrayDeque HotLoop",
                                  passPath + "arrayDequeHot.mt");
        addTestFromFile("MYT-584 ArrayDeque removeFirst On Empty Throws",
                        errorPath + "arrayDequeRemoveFirstEmptyThrows.mt",
                        TestType::ERROR_EXPECTED,
                        "NoSuchElementException: ArrayDeque.removeFirst: deque is empty");

        // === MYT-585 LINKEDHASHMAP AND LINKEDHASHSET ===
        addOutputVerificationTest("MYT-585 LinkedHashMap Insertion Order",
                                  passPath + "linkedHashMapInsertionOrder.mt");
        addOutputVerificationTest("MYT-585 LinkedHashMap Order Across Resize",
                                  passPath + "linkedHashMapOrderAcrossResize.mt");
        addOutputVerificationTest("MYT-585 LinkedHashMap Re-put Keeps Position",
                                  passPath + "linkedHashMapRePutKeepsPosition.mt");
        addOutputVerificationTest("MYT-585 LinkedHashMap Remove In A Collision Chain",
                                  passPath + "linkedHashMapRemoveCollisionChain.mt");
        addOutputVerificationTest("MYT-585 LinkedHashMap Equals HashMap",
                                  passPath + "linkedHashMapEqualsHashMap.mt");
        addOutputVerificationTest("MYT-585 LinkedHashSet Insertion Order",
                                  passPath + "linkedHashSetInsertionOrder.mt");
        addOutputVerificationTest("MYT-585 LinkedHashMap And LinkedHashSet JSON Round Trip",
                                  passPath + "linkedHashMapJson.mt");
        addOutputVerificationTest("MYT-585 LinkedHashMap HotLoop",
                                  passPath + "linkedHashMapHot.mt");

        // === MYT-586 PRIORITYQUEUE ===
        addOutputVerificationTest("MYT-586 PriorityQueue Order",
                                  passPath + "priorityQueueOrder.mt");
        addOutputVerificationTest("MYT-586 PriorityQueue 1000 Random Values Against Sorted",
                                  passPath + "priorityQueueRandomAgainstSorted.mt");
        addOutputVerificationTest("MYT-586 PriorityQueue Duplicates All Come Out",
                                  passPath + "priorityQueueDuplicates.mt");
        addOutputVerificationTest("MYT-586 PriorityQueue Reversed Comparator",
                                  passPath + "priorityQueueReversedComparator.mt");
        addOutputVerificationTest("MYT-586 PriorityQueue natural() Factory",
                                  passPath + "priorityQueueNaturalFactory.mt");
        addOutputVerificationTest("MYT-586 PriorityQueue Via Queue Interface",
                                  passPath + "priorityQueueViaQueueInterface.mt");
        addOutputVerificationTest("MYT-586 PriorityQueue HotLoop",
                                  passPath + "priorityQueueHot.mt");
        addTestFromFile("MYT-586 PriorityQueue dequeue On Empty Throws",
                        errorPath + "priorityQueueDequeueEmptyThrows.mt",
                        TestType::ERROR_EXPECTED,
                        "NoSuchElementException: PriorityQueue.dequeue: queue is empty");
        addTestFromFile("MYT-586 PriorityQueue JSON Is Unsupported",
                        errorPath + "priorityQueueJsonUnsupported.mt",
                        TestType::ERROR_EXPECTED,
                        "Json.serialize: a function value (field 'comparator' of 'PriorityQueue') cannot be represented in JSON");

        // === MYT-587 TREEMAP AND TREESET ===
        addOutputVerificationTest("MYT-587 TreeMap Sorted Iteration",
                                  passPath + "treeMapSortedIteration.mt");
        addOutputVerificationTest("MYT-587 TreeMap Navigation",
                                  passPath + "treeMapNavigation.mt");
        addOutputVerificationTest("MYT-587 TreeMap 10000 Ascending Keys Stay Balanced",
                                  passPath + "treeMapAscendingInsertBalanced.mt");
        addOutputVerificationTest("MYT-587 TreeMap Remove Leaf, One Child, Two Children, Root",
                                  passPath + "treeMapRemoveCases.mt");
        addOutputVerificationTest("MYT-587 TreeMap 2000 Random Operations Against HashMap",
                                  passPath + "treeMapRandomAgainstHashMap.mt");
        addOutputVerificationTest("MYT-587 TreeMap User Comparable Key",
                                  passPath + "treeMapUserComparableKey.mt");
        addOutputVerificationTest("MYT-587 TreeMap Reversed Comparator",
                                  passPath + "treeMapReversedComparator.mt");
        addOutputVerificationTest("MYT-587 TreeSet Basics",
                                  passPath + "treeSetBasics.mt");
        addOutputVerificationTest("MYT-587 TreeSet Navigation",
                                  passPath + "treeSetNavigation.mt");
        addOutputVerificationTest("MYT-587 TreeMap HotLoop",
                                  passPath + "treeMapHot.mt");
        addTestFromFile("MYT-587 TreeMap firstKey On Empty Throws",
                        errorPath + "treeMapFirstKeyEmptyThrows.mt",
                        TestType::ERROR_EXPECTED,
                        "NoSuchElementException: TreeMap.firstKey: map is empty");
        addTestFromFile("MYT-587 TreeMap JSON Is Unsupported",
                        errorPath + "treeMapJsonUnsupported.mt",
                        TestType::ERROR_EXPECTED,
                        "Json.serialize: a function value (field 'comparator' of 'TreeMap') cannot be represented in JSON");

        // === MYT-588 FACTORIES, UTILITIES AND UNMODIFIABLE VIEWS ===
        addOutputVerificationTest("MYT-588 Lists::of / copyOf / empty",
                                  passPath + "listsOf.mt");
        addOutputVerificationTest("MYT-588 Lists::of With An Empty Literal",
                                  passPath + "listsOfEmptyLiteral.mt");
        addOutputVerificationTest("MYT-588 Sets::of / copyOf / unmodifiable",
                                  passPath + "setsOf.mt");
        addOutputVerificationTest("MYT-588 Maps::ofEntries / copyOf",
                                  passPath + "mapsOfEntries.mt");
        addOutputVerificationTest("MYT-588 Unmodifiable List Reads Through, Refuses Every Write",
                                  passPath + "unmodifiableListReadsThrough.mt");
        addCallbackTest("MYT-588 Unmodifiable Wrappers Declare Every Interface Method",
                        passPath + "unmodifiableWrappersCoverInterface.mt",
                        [](services::ScriptAPI& api) { checkUnmodifiableWrappers(api); });
        addOutputVerificationTest("MYT-588 Collections::binarySearch",
                                  passPath + "collectionsBinarySearch.mt");
        addOutputVerificationTest("MYT-588 Collections::shuffle Seeded",
                                  passPath + "collectionsShuffleSeeded.mt");
        addOutputVerificationTest("MYT-588 Collections::min / max / frequency / reverse / fill",
                                  passPath + "collectionsMinMax.mt");
        addOutputVerificationTest("MYT-588 Arrays::copyOf / copyOfRange / fill / indexOf",
                                  passPath + "arraysCopyOf.mt");
        addOutputVerificationTest("MYT-588 Arrays::asList",
                                  passPath + "arraysAsList.mt");
        addTestFromFile("MYT-588 Unmodifiable List add Throws",
                        errorPath + "unmodifiableListAddThrows.mt",
                        TestType::ERROR_EXPECTED,
                        "UnsupportedOperationException: UnmodifiableList.add: the list is read-only");
        addTestFromFile("MYT-588 Unmodifiable Map put Throws",
                        errorPath + "unmodifiableMapPutThrows.mt",
                        TestType::ERROR_EXPECTED,
                        "UnsupportedOperationException: UnmodifiableMap.put: the map is read-only");
        addTestFromFile("MYT-588 Lists::of Result Is Unmodifiable",
                        errorPath + "listsOfResultIsUnmodifiable.mt",
                        TestType::ERROR_EXPECTED,
                        "UnsupportedOperationException: UnmodifiableList.removeAt: the list is read-only");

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

        // === MYT-630 ITEM 2: `hashCode(this)` INSIDE hashCode() IS THE FIELDS' HASH ===
        // x.hashCode() and the native hashCode(x) give the same number.
        addOutputVerificationTest("MYT-630 hashCode(this) Inside hashCode() Is The Fields' Hash",
                        passPath + "myt630HashCodeOfThisIsStructural.mt");

        // === MYT-630 ITEM 4: THE ABSTRACT BASES' FACTORIES ARE PROTECTED ===
        addOutputVerificationTest("MYT-630 Protected Factories Called From The Bases (Hot)",
                        passPath + "myt630ProtectedFactoriesHot.mt");
        addTestFromFile("MYT-630 newEmptySet Is Protected",
                        errorPath + "myt630NewEmptySetIsProtected.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access protected method 'newEmptySet' of class 'HashSet' from global scope");
        addTestFromFile("MYT-630 newEmptyList Is Protected",
                        errorPath + "myt630NewEmptyListIsProtected.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access protected method 'newEmptyList' of class 'ArrayList' from global scope");

        // === MYT-635: A USER CLASS NAMED LIKE HASHMAP'S TYPE PARAMETERS ===
        // `new K[capacity]` resolved K to a user class K by name: an array
        // with non-null fresh slots, so put() probed forever. Type parameter
        // arrays are plain storage now (ArrayCompiler).
        addOutputVerificationTest("MYT-635 HashMap With A Key Class Named K",
                        passPath + "myt635HashMapKeyClassNamedK.mt");
        addOutputVerificationTest("MYT-635 HashMap With A Class Named V",
                        passPath + "myt635HashMapValueClassNamedV.mt");

        // MYT-592 (CollectionsTestSuite_Parity.cpp)
        setupParityTests();
    }
}
