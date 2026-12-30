#include "NativeStoreCall.hpp"
#include <cstddef>
#include <cstdint>
#include <memory>
#include "NativeArray.hpp"
#include "ObjectInstance.hpp"
#include "SpecializedCollections.hpp"
#include "ValueShim.hpp"
#include "../constants/StdlibContract.hpp"
#include "../environment/registry/ClassDefinition.hpp"

namespace value
{
    namespace
    {
        namespace stdlib = ::constants::stdlib;
        using Storage = SpecializedCollectionStorage;

        // An array as the collection's constructor made `field`, all null. A
        // deserialized collection never ran the constructor.
        std::shared_ptr<NativeArray> emptySlots(const runtimeTypes::klass::ObjectInstance& collection,
                                                const char* field, size_t capacity)
        {
            const Value current = collection.getFieldValue(field);
            const std::string elementType =
                isNativeArray(current) ? asNativeArray(current)->getElementTypeName() : std::string();
            return std::make_shared<NativeArray>(capacity, ValueType::OBJECT, elementType);
        }
    }

    bool NativeStoreCall::accepts(const runtimeTypes::klass::ObjectInstance& collection, std::string_view methodName,
                                  size_t argCount)
    {
        const Storage* store = collection.getSpecializedCollection();
        return store && Storage::isInterceptedMethod(store->getKind(), methodName, argCount) &&
               !collection.getClassDefinitionRaw()->isUnloaded();
    }

    bool NativeStoreCall::tryInvoke(runtimeTypes::klass::ObjectInstance& collection, std::string_view methodName,
                                    std::span<const Value> args, environment::Environment* env, Value& out)
    {
        return accepts(collection, methodName, args.size()) &&
               tryInvokeIntercepted(collection, methodName, args, env, out);
    }

    bool NativeStoreCall::tryInvokeIntercepted(runtimeTypes::klass::ObjectInstance& collection,
                                               std::string_view methodName, std::span<const Value> args,
                                               environment::Environment* env, Value& out)
    {
        const auto outcome = collection.getSpecializedCollection()->invokeIntercepted(methodName, args, env, out);
        if (outcome == Storage::CallOutcome::FOREIGN_KEY) release(collection, env);
        return outcome == Storage::CallOutcome::HANDLED;
    }

    void NativeStoreCall::release(runtimeTypes::klass::ObjectInstance& collection, environment::Environment* env)
    {
        const Storage* store = collection.getSpecializedCollection();
        if (!store) return;

        const bool isMap = store->getKind() == Storage::Kind::MAP;
        const char* const keysField = isMap ? stdlib::hashMap::KEYS : stdlib::hashSet::ELEMENTS;
        const auto keys = emptySlots(collection, keysField, store->capacity());
        const auto values = isMap ? emptySlots(collection, stdlib::hashMap::VALUES, store->capacity()) : nullptr;
        const auto hashes = std::make_shared<NativeArray>(store->capacity(), ValueType::INT);
        store->writeSlots(env, *keys, values.get(), *hashes);

        collection.setField(keysField, keys);
        if (isMap) collection.setField(stdlib::hashMap::VALUES, values);
        collection.setField(isMap ? stdlib::hashMap::HASHES : stdlib::hashSet::HASHES, hashes);
        collection.setField(isMap ? stdlib::hashMap::CAPACITY : stdlib::hashSet::CAPACITY,
                            static_cast<int64_t>(store->capacity()));
        collection.setField(isMap ? stdlib::hashMap::COUNT : stdlib::hashSet::COUNT,
                            static_cast<int64_t>(store->size()));
        collection.clearSpecializedCollection();
    }
}
