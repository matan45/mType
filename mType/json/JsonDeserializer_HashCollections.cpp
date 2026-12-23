#include "JsonDeserializer.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <vector>
#include "../constants/StdlibContract.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../errors/RuntimeException.hpp"
#include "../value/NativeArray.hpp"
#include "../value/ObjectInstance.hpp"
#include "../value/ObjectInstancePool.hpp"
#include "../value/ValueShim.hpp"
#include "../vm/runtime/VirtualMachine.hpp"
#include "../vm/runtime/utils/NativeStoreAttacher.hpp"

// HashMap and HashSet: an empty collection as its constructor leaves it, then
// one put() / add() per entry. Only the collection's own method knows where an
// entry belongs: a key's hashCode() may be script code.
namespace json
{
    namespace stdlib = ::constants::stdlib;

    namespace
    {
        using Items = std::vector<std::shared_ptr<JsonValue>>;

        const Items& itemsOf(const JsonValue& json, const char* property)
        {
            static const Items NONE;
            return json.hasProperty(property) ? json.getProperty(property)->asArray() : NONE;
        }

        // Large enough that adding `count` entries never resizes.
        int64_t capacityFor(size_t count)
        {
            int64_t capacity = 32;
            while (static_cast<int64_t>(count) > capacity * 3 / 4) capacity *= 2;
            return capacity;
        }

        std::shared_ptr<value::NativeArray> emptySlots(int64_t capacity)
        {
            return std::make_shared<value::NativeArray>(static_cast<size_t>(capacity), value::ValueType::OBJECT);
        }

        std::shared_ptr<value::NativeArray> hashSlots(int64_t capacity)
        {
            return std::make_shared<value::NativeArray>(static_cast<size_t>(capacity), value::ValueType::INT);
        }

        std::string boundType(const runtimeTypes::klass::ObjectInstance& instance, const char* parameter)
        {
            const auto& bindings = instance.getGenericTypeBindings();
            const auto bound = bindings.find(parameter);
            return bound != bindings.end() ? bound->second : std::string();
        }
    }

    std::shared_ptr<runtimeTypes::klass::ObjectInstance> JsonDeserializer::newHashCollection(
        const std::shared_ptr<JsonValue>& json, const std::string& className, int64_t capacity)
    {
        auto classDef = environment->findClass(className);
        if (!classDef)
            throw errors::RuntimeException("Unknown class '" + className + "' during JSON deserialization");

        auto instance = value::ObjectInstancePool::getInstance().acquire(classDef);
        if (json->hasProperty("__generics"))
            applyGenericBindings(instance, json->getProperty("__generics"));

        // The native store `new` attaches for the same key type.
        const std::array<value::Value, 1> constructorArgs{value::Value(capacity)};
        vm::runtime::utils::NativeStoreAttacher::attachIfEligible(
            instance.get(), className, instance->getGenericTypeBindings(), constructorArgs,
            environment->getClassRegistry());
        return instance;
    }

    void JsonDeserializer::callCollection(const std::shared_ptr<runtimeTypes::klass::ObjectInstance>& collection,
                                          const char* method, std::span<const value::Value> args)
    {
        if (!virtualMachine)
            throw errors::RuntimeException("JSON deserialization of a HashMap or HashSet requires a running VM");
        virtualMachine->invokeMethod(collection, method, args);
    }

    value::Value JsonDeserializer::deserializeHashMapCollection(const std::shared_ptr<JsonValue>& json)
    {
        const Items& entries = itemsOf(*json, "entries");
        const int64_t capacity = capacityFor(entries.size());
        auto instance = newHashCollection(json, stdlib::hashMap::NAME, capacity);
        instance->setField(stdlib::hashMap::KEYS, emptySlots(capacity));
        instance->setField(stdlib::hashMap::VALUES, emptySlots(capacity));
        instance->setField(stdlib::hashMap::HASHES, hashSlots(capacity));
        instance->setField(stdlib::hashMap::CAPACITY, capacity);
        instance->setField(stdlib::hashMap::COUNT, int64_t(0));

        const std::string keyType = boundType(*instance, stdlib::hashMap::KEY_TYPE_PARAM);
        const std::string valueType = boundType(*instance, stdlib::hashMap::VALUE_TYPE_PARAM);
        for (const auto& entry : entries)
        {
            const std::array<value::Value, 2> args{elementOf(entry->getProperty("key"), keyType),
                                                   elementOf(entry->getProperty("value"), valueType)};
            callCollection(instance, stdlib::hashMap::PUT, args);
        }
        return instance;
    }

    value::Value JsonDeserializer::deserializeHashSetCollection(const std::shared_ptr<JsonValue>& json)
    {
        const Items& elements = itemsOf(*json, "elements");
        const int64_t capacity = capacityFor(elements.size());
        auto instance = newHashCollection(json, stdlib::hashSet::NAME, capacity);
        instance->setField(stdlib::hashSet::ELEMENTS, emptySlots(capacity));
        instance->setField(stdlib::hashSet::HASHES, hashSlots(capacity));
        instance->setField(stdlib::hashSet::CAPACITY, capacity);
        instance->setField(stdlib::hashSet::COUNT, int64_t(0));

        const std::string elementType = boundType(*instance, stdlib::ELEMENT_TYPE_PARAM);
        for (const auto& element : elements)
        {
            const std::array<value::Value, 1> args{elementOf(element, elementType)};
            callCollection(instance, stdlib::hashSet::ADD, args);
        }
        return instance;
    }

    value::Value JsonDeserializer::elementOf(const std::shared_ptr<JsonValue>& json, const std::string& type)
    {
        return type.empty() ? fromJsonValue(json) : convertToFieldType(json, type);
    }
}
