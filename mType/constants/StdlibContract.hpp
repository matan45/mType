#pragma once

#include <cstddef>
#include <span>

// MYT-569: the runtime-to-stdlib name contract.
//
// Every class, field, method and type-parameter name of the standard library
// (mType/tests/testFiles/lib/) that C++ code reads by string lives here, and
// the C++ sites use these constants instead of string literals. Each stdlib
// file that defines one of these names lists them in its header comment.
// CollectionsTestSuite (stdlibContractNames, stdlibContractNativeStoreAttached)
// fails with a named message when the loaded library no longer matches.
//
// This header is a list of names (and, MYT-555, the reflection ABI stamp)
// only. No behaviour belongs here.
//
// Out of scope (separate contracts): exception class and field names
// (constants/ExceptionConstants.hpp and the VM throw sites), the box class
// names Int/Float/Bool/String used as language types (TypeCatalog, parser,
// compiler), and the language server's hover/completion tables.
//
// MYT-403 removes the json/ and net/ field writes; when it lands, drop the
// entries whose only readers are json/ and net/ (stack, arrayQueue,
// linkedList, node, and arrayList::CAPACITY).

namespace constants::stdlib {

    struct ContractMethod {
        const char* name;
        std::size_t arity;  // parameter count, excluding `this`
    };

    // One stdlib type and the names of it the runtime reads.
    struct ContractType {
        const char* name;
        const char* libFile;  // relative to mType/tests/testFiles/lib/
        std::span<const char* const> fields = {};
        std::span<const char* const> typeParams = {};
        std::span<const ContractMethod> methods = {};
    };

    // Type parameter of every single-parameter collection.
    // Read by: NativeStoreAttacher.cpp (HashSet element binding),
    // JsonDeserializer_Collections.cpp.
    constexpr const char* ELEMENT_TYPE_PARAM = "T";

    // lib/primitives/{Int,Float,Bool,String}.mt. Not lib/primitives/Box.mt,
    // which the runtime never reads.
    namespace box {
        // The wrapped primitive. Must be field 0 of every box class
        // (PrimitiveTypeTag.hpp, BoxingUtils.hpp, PrimitiveUnbox.cpp).
        // Read by: the VM/JIT unbox, arithmetic, concat, compare, cast, lambda
        // and print paths, the box caches, json/ and net/.
        constexpr const char* VALUE = "value";

        // Listed for the contract test only; the runtime's own uses of these
        // names are language types and out of scope (see the top comment).
        constexpr const char* INT = "Int";
        constexpr const char* FLOAT = "Float";
        constexpr const char* BOOL = "Bool";
        constexpr const char* STRING = "String";

        constexpr const char* FIELDS[] = { VALUE };
    }

    // lib/Iterable.mt
    namespace iterable {
        // Read by: TypeValidator_Operations.cpp, LoopSource.cpp (for-each source must implement it).
        constexpr const char* NAME = "Iterable";
        // Read by: ObjectExecutor_Iteration.cpp, JitHelpers_Iterators.cpp (GET_ITERATOR).
        constexpr const char* ITERATOR = "iterator";
        // Read by: ControlFlowCompiler_ForEach.cpp (a `x.toArray()` source is an
        // array, unless the call's type says it is not: MYT-619).
        constexpr const char* TO_ARRAY = "toArray";

        constexpr ContractMethod METHODS[] = { { ITERATOR, 0 }, { TO_ARRAY, 0 } };
    }

    // lib/Iterator.mt
    namespace iterator {
        // Listed for the contract test only.
        constexpr const char* NAME = "Iterator";
        // Read by: ObjectExecutor_Iteration.cpp, JitHelpers_Iterators.cpp
        // (ITERATOR_HAS_NEXT, ITERATOR_NEXT, ITERATOR_CLOSE).
        constexpr const char* HAS_NEXT = "hasNext";
        constexpr const char* NEXT = "next";
        constexpr const char* CLOSE = "close";

        constexpr ContractMethod METHODS[] = { { HAS_NEXT, 0 }, { NEXT, 0 }, { CLOSE, 0 } };
    }

    // lib/net/AsyncConsumer.mt
    namespace asyncConsumer {
        // Listed for the contract test only.
        constexpr const char* NAME = "AsyncConsumer";
        constexpr const char* ACCEPT = "accept";
        // Read by: NetNatives_Server.cpp. With its interface and parameter: the
        // consumer's class may have other methods called accept.
        constexpr const char* ACCEPT_CALL = "AsyncConsumer::accept/T";

        constexpr const char* TYPE_PARAMS[] = { ELEMENT_TYPE_PARAM };
        constexpr ContractMethod METHODS[] = { { ACCEPT, 1 } };
    }

    // lib/collections/ArrayList.mt
    // Read by: ControlFlowCompiler_ForEach.cpp (NAME, DATA, COUNT: for-each
    // fast path), JsonSerializer*.cpp, JsonDeserializer_Collections.cpp.
    namespace arrayList {
        constexpr const char* NAME = "ArrayList";
        constexpr const char* DATA = "data";
        constexpr const char* CAPACITY = "capacity";
        constexpr const char* COUNT = "count";

        constexpr const char* FIELDS[] = { DATA, CAPACITY, COUNT };
        constexpr const char* TYPE_PARAMS[] = { ELEMENT_TYPE_PARAM };
    }

    // lib/collections/Stack.mt
    // Read by: JsonSerializer*.cpp, JsonDeserializer_Collections.cpp.
    namespace stack {
        constexpr const char* NAME = "Stack";
        constexpr const char* DATA = "data";
        constexpr const char* CAPACITY = "capacity";
        constexpr const char* TOP = "top";

        constexpr const char* FIELDS[] = { DATA, CAPACITY, TOP };
        constexpr const char* TYPE_PARAMS[] = { ELEMENT_TYPE_PARAM };
    }

    // lib/collections/ArrayQueue.mt
    // Read by: JsonSerializer*.cpp, JsonDeserializer_Collections.cpp.
    namespace arrayQueue {
        constexpr const char* NAME = "ArrayQueue";
        constexpr const char* DATA = "data";
        constexpr const char* CAPACITY = "capacity";
        constexpr const char* FRONT = "front";
        constexpr const char* REAR = "rear";
        constexpr const char* COUNT = "count";

        constexpr const char* FIELDS[] = { DATA, CAPACITY, FRONT, REAR, COUNT };
        constexpr const char* TYPE_PARAMS[] = { ELEMENT_TYPE_PARAM };
    }

    // lib/collections/LinkedList.mt
    // Read by: JsonSerializer*.cpp, JsonDeserializer_Collections.cpp.
    namespace linkedList {
        constexpr const char* NAME = "LinkedList";
        constexpr const char* HEAD = "head";
        constexpr const char* TAIL = "tail";
        constexpr const char* COUNT = "count";

        constexpr const char* FIELDS[] = { HEAD, TAIL, COUNT };
        constexpr const char* TYPE_PARAMS[] = { ELEMENT_TYPE_PARAM };
    }

    // lib/internal/Node.mt (LinkedList nodes)
    // Read by: JsonSerializer_Collections.cpp, JsonDeserializer_Collections.cpp.
    namespace node {
        constexpr const char* NAME = "Node";
        constexpr const char* DATA = "data";
        constexpr const char* NEXT = "next";
        constexpr const char* PREV = "prev";

        constexpr const char* FIELDS[] = { DATA, NEXT, PREV };
        constexpr const char* TYPE_PARAMS[] = { ELEMENT_TYPE_PARAM };
    }

    // lib/collections/HashMap.mt
    // Read by: NativeStoreAttacher.cpp (native-store detection and initial
    // capacity, for interpreter and JIT creation alike), SpecializedCollectionsDispatch.cpp
    // (the intercept list and dispatch every interpreter, JIT and interop path
    // shares), NativeStoreCallGate.cpp and InlineAnalysis.cpp (MYT-570),
    // NativeStoreCall.cpp (moves the entries into the fields), JsonSerializer*.cpp,
    // JsonDeserializer_HashCollections.cpp (class name, put / add), HashMapMarshal.cpp.
    namespace hashMap {
        constexpr const char* NAME = "HashMap";

        constexpr const char* KEYS = "keys";
        constexpr const char* VALUES = "values";
        constexpr const char* HASHES = "hashes";
        constexpr const char* CAPACITY = "capacity";
        constexpr const char* COUNT = "count";

        constexpr const char* KEY_TYPE_PARAM = "K";
        constexpr const char* VALUE_TYPE_PARAM = "V";

        // Methods the native store intercepts by name and arity. A renamed
        // method would run its .mt body against the store's empty fields.
        // containsValue is not intercepted (MYT-570): its .mt body reads the
        // values through getValues() and compares with V.equals, so a
        // hand-written equals is honoured on every key kind. isEmpty() is
        // not intercepted either: AbstractMap/AbstractCollection write it on
        // size(), which is (the older name empty() was removed by MYT-583).
        constexpr const char* PUT = "put";
        constexpr const char* GET = "get";
        constexpr const char* CONTAINS_KEY = "containsKey";
        constexpr const char* REMOVE = "remove";
        constexpr const char* SIZE = "size";
        constexpr const char* CLEAR = "clear";
        constexpr const char* GET_KEYS = "getKeys";
        constexpr const char* GET_VALUES = "getValues";
        constexpr const char* TO_ARRAY = "toArray";

        constexpr const char* FIELDS[] = { KEYS, VALUES, HASHES, CAPACITY, COUNT };
        constexpr const char* TYPE_PARAMS[] = { KEY_TYPE_PARAM, VALUE_TYPE_PARAM };
        constexpr ContractMethod NATIVE_STORE_METHODS[] = {
            { PUT, 2 }, { GET, 1 }, { CONTAINS_KEY, 1 }, { REMOVE, 1 },
            { SIZE, 0 }, { CLEAR, 0 }, { GET_KEYS, 0 },
            { GET_VALUES, 0 }, { TO_ARRAY, 0 },
        };
    }

    // lib/collections/HashSet.mt
    // Read by: the same sites as hashMap.
    namespace hashSet {
        constexpr const char* NAME = "HashSet";

        constexpr const char* ELEMENTS = "elements";
        constexpr const char* HASHES = "hashes";
        constexpr const char* CAPACITY = "capacity";
        constexpr const char* COUNT = "count";

        constexpr const char* ADD = "add";
        constexpr const char* CONTAINS = "contains";
        constexpr const char* REMOVE = "remove";
        constexpr const char* TO_ARRAY = "toArray";
        // The native-store dispatch handles these two for maps and sets in
        // one shared branch, so they are the same names as HashMap's.
        constexpr const char* SIZE = hashMap::SIZE;
        constexpr const char* CLEAR = hashMap::CLEAR;

        constexpr const char* FIELDS[] = { ELEMENTS, HASHES, CAPACITY, COUNT };
        constexpr const char* TYPE_PARAMS[] = { ELEMENT_TYPE_PARAM };
        constexpr ContractMethod NATIVE_STORE_METHODS[] = {
            { ADD, 1 }, { CONTAINS, 1 }, { REMOVE, 1 }, { SIZE, 0 },
            { CLEAR, 0 }, { TO_ARRAY, 0 },
        };
    }

    // lib/iterators/ListIterator.mt
    // Read by: JitHelpers_Iterators.cpp (indexed fast path).
    namespace listIterator {
        constexpr const char* NAME = "ListIterator";
        constexpr const char* DATA = "data";
        constexpr const char* CURRENT_INDEX = "currentIndex";
        constexpr const char* LIST_SIZE = "listSize";

        constexpr const char* FIELDS[] = { DATA, CURRENT_INDEX, LIST_SIZE };
    }

    // lib/iterators/ArrayIteratorHelper.mt (moved out of lib/stream/StreamImpl.mt
    // by MYT-572; StreamImpl.mt imports it, so every collection and stream script
    // registers the class).
    // Read by: LoopSource.cpp, JitHelpers_Iterators.cpp (GET_ITERATOR on a
    // runtime array; the compiler lowers source-level array loops to an index
    // loop, so this is for a source typed Object or by a type parameter).
    namespace arrayIteratorHelper {
        constexpr const char* NAME = "ArrayIteratorHelper";
        constexpr const char* ARRAY = "array";
        constexpr const char* INDEX = "index";

        constexpr const char* FIELDS[] = { ARRAY, INDEX };
    }

    // The tables the contract test walks.
    // lib/reflect/*.mt: the mirror classes reflection builds natively, one
    // canonical object per reflection id (MYT-543), and the fields it writes.
    // Read by: reflection/core/MirrorFactory.cpp.
    namespace reflect {
        constexpr const char* CLASS = "Class";
        // The built-in call that returns one (MYT-547, MYT-718).
        constexpr const char* GET_CLASS = "getClass";
        constexpr const char* FIELD = "Field";
        constexpr const char* METHOD = "Method";
        constexpr const char* CONSTRUCTOR = "Constructor";
        constexpr const char* ANNOTATION = "Annotation";
        constexpr const char* ACCESSIBLE_OBJECT = "AccessibleObject";
        // MYT-556: one canonical Library object per library name (not an id).
        constexpr const char* LIBRARY = "Library";
        constexpr const char* LIBRARY_NAME = "_name";
        // The pseudo-library of the main program (Library.MAIN).
        constexpr const char* MAIN_LIBRARY = "<main>";
        constexpr const char* LIBRARY_MAIN_FIELD = "MAIN";

        constexpr const char* NATIVE_HANDLE = "_nativeHandle";
        constexpr const char* CLASS_NAME = "_className";
        constexpr const char* MEMBER_NAME = "_name";
        constexpr const char* CLASS_HANDLE = "_classHandle";
        constexpr const char* ACCESSIBLE = "_accessible";

        constexpr const char* CLASS_FIELDS[] = { NATIVE_HANDLE, CLASS_NAME };
        constexpr const char* NAMED_MEMBER_FIELDS[] = { NATIVE_HANDLE, CLASS_HANDLE, MEMBER_NAME };
        constexpr const char* CONSTRUCTOR_FIELDS[] = { NATIVE_HANDLE, CLASS_HANDLE };
        constexpr const char* ANNOTATION_FIELDS[] = { NATIVE_HANDLE };
        constexpr const char* LIBRARY_FIELDS[] = { LIBRARY_NAME };
        // Field, Method and Constructor inherit _accessible from AccessibleObject.
        constexpr const char* ACCESSIBLE_OBJECT_FIELDS[] = { ACCESSIBLE };

        // MYT-555: the reflection ABI: the __reflect_* natives lib/reflect
        // calls, their arguments and the mirror layouts above. __reflect_abiVersion()
        // returns it and Class.mt's static initializer requires it to equal
        // its own REFLECT_ABI (CLASS_ABI_FIELD), so an engine and a lib/reflect
        // from different releases fail before main with a message naming both.
        // Bump both together on any breaking change of that contract. A change
        // that only adds (new natives, a new class such as MYT-556's Library
        // or MYT-557's Array) is not breaking: an older lib/reflect never
        // calls the new natives, and a newer one fails to compile against an
        // older engine (an undefined native) before the stamp is read.
        constexpr int ABI_VERSION = 1;
        constexpr const char* CLASS_ABI_FIELD = "REFLECT_ABI";

        // MYT-659: the one-line wrappers the compiler bypasses. A call of one
        // of them on a receiver whose static type is its class compiles to
        // CALL <native> with the receiver as the first argument
        // (vm/compiler/types/ReflectForwarderIntrinsic): the wrapper's frame
        // is gone. Each wrapper is final and its body only forwards `this`
        // and its parameters, in order, to the native; ReflectionTestSuite
        // (myt659ForwarderContract) checks both. Compiled programs name these
        // natives (as they name __reflect_getClassMirror, MYT-547), so their
        // arguments are part of the reflection ABI above.
        struct NativeForwarder {
            const char* className;
            const char* method;
            std::size_t arity;  // parameter count, excluding `this`
            const char* native;
        };
        // inline: one array for the program (its entries are returned by address).
        inline constexpr NativeForwarder FORWARDERS[] = {
            { METHOD, "invoke", 2, "__reflect_methodInvoke" },
            { FIELD, "get", 1, "__reflect_fieldGet" },
            { FIELD, "set", 2, "__reflect_fieldSet" },
            { CONSTRUCTOR, "newInstance", 1, "__reflect_constructorNewInstance" },
        };

        // MYT-561 (experimental): what ProxySynthesisPass writes into the
        // class it generates for a @Proxyable interface (reflect/Proxy.mt).
        constexpr const char* PROXY = "Proxy";
        constexpr const char* PROXY_CLASS_PREFIX = "$Proxy$";
        constexpr const char* PROXY_METHODS_OF = "_methodsOf";
        constexpr const char* PROXY_CHECK_RETURN = "_checkReturn";
        constexpr const char* INVOCATION_HANDLER = "InvocationHandler";
        constexpr const char* INVOCATION_HANDLER_INVOKE = "invoke";
        constexpr ContractMethod PROXY_METHODS[] = { { PROXY_METHODS_OF, 3 }, { PROXY_CHECK_RETURN, 2 } };
        constexpr ContractMethod INVOCATION_HANDLER_METHODS[] = { { INVOCATION_HANDLER_INVOKE, 3 } };
    }

    constexpr ContractType CLASSES[] = {
        { arrayList::NAME, "collections/ArrayList.mt", arrayList::FIELDS, arrayList::TYPE_PARAMS },
        { stack::NAME, "collections/Stack.mt", stack::FIELDS, stack::TYPE_PARAMS },
        { arrayQueue::NAME, "collections/ArrayQueue.mt", arrayQueue::FIELDS, arrayQueue::TYPE_PARAMS },
        { linkedList::NAME, "collections/LinkedList.mt", linkedList::FIELDS, linkedList::TYPE_PARAMS },
        { node::NAME, "internal/Node.mt", node::FIELDS, node::TYPE_PARAMS },
        { hashMap::NAME, "collections/HashMap.mt", hashMap::FIELDS, hashMap::TYPE_PARAMS,
          hashMap::NATIVE_STORE_METHODS },
        { hashSet::NAME, "collections/HashSet.mt", hashSet::FIELDS, hashSet::TYPE_PARAMS,
          hashSet::NATIVE_STORE_METHODS },
        { listIterator::NAME, "iterators/ListIterator.mt", listIterator::FIELDS, {},
          iterator::METHODS },
        { arrayIteratorHelper::NAME, "iterators/ArrayIteratorHelper.mt", arrayIteratorHelper::FIELDS, {},
          iterator::METHODS },
        { reflect::CLASS, "reflect/Class.mt", reflect::CLASS_FIELDS },
        // MYT-546: Field, Method and Constructor live in Class.mt.
        { reflect::FIELD, "reflect/Class.mt", reflect::NAMED_MEMBER_FIELDS },
        { reflect::METHOD, "reflect/Class.mt", reflect::NAMED_MEMBER_FIELDS },
        { reflect::CONSTRUCTOR, "reflect/Class.mt", reflect::CONSTRUCTOR_FIELDS },
        // MYT-554: Annotation lives in Class.mt too.
        { reflect::ANNOTATION, "reflect/Class.mt", reflect::ANNOTATION_FIELDS },
        // MYT-556: and Library (Class.getLibrary() names it).
        { reflect::LIBRARY, "reflect/Class.mt", reflect::LIBRARY_FIELDS },
        { reflect::ACCESSIBLE_OBJECT, "reflect/AccessibleObject.mt", reflect::ACCESSIBLE_OBJECT_FIELDS },
        // MYT-561: the helpers a generated proxy class calls.
        { reflect::PROXY, "reflect/Proxy.mt", {}, {}, reflect::PROXY_METHODS },
    };

    constexpr ContractType INTERFACES[] = {
        { iterable::NAME, "Iterable.mt", {}, {}, iterable::METHODS },
        { iterator::NAME, "Iterator.mt", {}, {}, iterator::METHODS },
        { asyncConsumer::NAME, "net/AsyncConsumer.mt", {}, asyncConsumer::TYPE_PARAMS, asyncConsumer::METHODS },
        { reflect::INVOCATION_HANDLER, "reflect/Proxy.mt", {}, {}, reflect::INVOCATION_HANDLER_METHODS },
    };

    constexpr ContractType BOX_CLASSES[] = {
        { box::INT, "primitives/Int.mt", box::FIELDS },
        { box::FLOAT, "primitives/Float.mt", box::FIELDS },
        { box::BOOL, "primitives/Bool.mt", box::FIELDS },
        { box::STRING, "primitives/String.mt", box::FIELDS },
    };
}
