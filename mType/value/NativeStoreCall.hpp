#pragma once
#include <cstddef>
#include <span>
#include <string_view>
#include "ValueType.hpp"

namespace environment { class Environment; }
namespace runtimeTypes::klass { class ObjectInstance; }

namespace value
{
    /**
     * A call on a HashMap / HashSet that may keep its entries in a native
     * store (SpecializedCollectionStorage). Shared by every dispatch path
     * (interpreter, JIT, interop, JSON), so they cannot drift apart.
     */
    class NativeStoreCall
    {
    public:
        // Whether the collection's store answers this method. Not once the
        // library that declared the collection's class is unloaded: the call
        // is an error then, as for its other methods.
        static bool accepts(const runtimeTypes::klass::ObjectInstance& collection, std::string_view methodName,
                            size_t argCount);

        // True when the store answered the call. False: run the script's
        // method. For a key the store cannot hold, the entries are back in the
        // collection's own fields by then, so none is lost.
        static bool tryInvoke(runtimeTypes::klass::ObjectInstance& collection, std::string_view methodName,
                              std::span<const Value> args, environment::Environment* env, Value& out);

        // tryInvoke() for a call the store accepts().
        static bool tryInvokeIntercepted(runtimeTypes::klass::ObjectInstance& collection,
                                         std::string_view methodName, std::span<const Value> args,
                                         environment::Environment* env, Value& out);

        // Moves the entries into the fields HashMap.mt / HashSet.mt keep them
        // in (same capacity, slots and hashes, so the same iteration order)
        // and drops the store. Nothing to do without a store.
        static void release(runtimeTypes::klass::ObjectInstance& collection, environment::Environment* env);
    };
}
