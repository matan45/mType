#pragma once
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
        // True when the store answered the call. False: run the script's
        // method. For a key the store cannot hold, the entries are back in the
        // collection's own fields by then, so none is lost.
        static bool tryInvoke(runtimeTypes::klass::ObjectInstance& collection, std::string_view methodName,
                              std::span<const Value> args, environment::Environment* env, Value& out);

        // tryInvoke() for a method known to be on the store's intercept list.
        static bool tryInvokeIntercepted(runtimeTypes::klass::ObjectInstance& collection,
                                         std::string_view methodName, std::span<const Value> args,
                                         environment::Environment* env, Value& out);

        // Moves the entries into the fields HashMap.mt / HashSet.mt keep them
        // in (same capacity, slots and hashes, so the same iteration order)
        // and drops the store. Nothing to do without a store.
        static void release(runtimeTypes::klass::ObjectInstance& collection, environment::Environment* env);
    };
}
