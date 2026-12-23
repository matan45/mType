#include "JsonDeserializer.hpp"
#include "JsonError.hpp"
#include "../value/HashUtils.hpp"
#include <cstddef>
#include <cstdint>
#include "../value/ObjectInstance.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../value/NativeArray.hpp"
#include "../value/ObjectInstancePool.hpp"
#include "../value/ValueShim.hpp"
#include "../constants/StdlibContract.hpp"

namespace
{
    // Routes through value::hashutils so the runtime native, IC/JIT fast
    // leaves, and storage all share one source of truth for primitive hash.
    int64_t hashPrimitive(const value::Value& val)
    {
        if (value::isInt(val))
            return ::value::hashutils::intHash(value::asInt(val));
        if (value::isFloat(val))
            return ::value::hashutils::floatHash(value::asFloat(val));
        if (value::isBool(val))
            return ::value::hashutils::boolHash(value::asBool(val));
        // MYT-317: SSO-aware. Folds all three string forms into one hash.
        if (value::isAnyString(val))
            return ::value::hashutils::stringHash(value::asStringView(val));
        return 0;
    }

    value::PrimitiveTypeTag specializableTypeNameToTag(const std::string& typeName)
    {
        if (typeName == "Int" || typeName == "int") return value::PrimitiveTypeTag::INT;
        if (typeName == "Float" || typeName == "float") return value::PrimitiveTypeTag::FLOAT;
        if (typeName == "Bool" || typeName == "bool") return value::PrimitiveTypeTag::BOOL;
        if (typeName == "String" || typeName == "string") return value::PrimitiveTypeTag::STRING;
        return value::PrimitiveTypeTag::NONE;
    }
}

namespace json
{
    namespace stdlib = ::constants::stdlib;

    value::Value JsonDeserializer::deserializeCollection(
        const std::shared_ptr<JsonValue>& json, const std::string& className,
        const std::string& declaredType, const std::string& context)
    {
        const std::string& collType = stringAt(*json, "__collection", context);

        value::Value collection;
        if (collType == "list")
            collection = deserializeListCollection(json, className, declaredType, context);
        else if (collType == "map")
            collection = deserializeHashMapCollection(json, declaredType, context);
        else if (collType == "set")
            collection = deserializeHashSetCollection(json, declaredType, context);
        else
            throw JsonError(
                "Unknown collection type '" + collType + "' during JSON deserialization");

        value::asObject(collection)->registerWithGC();  // MYT-662: as after `new`
        return collection;
    }

    value::Value JsonDeserializer::elementOf(const std::shared_ptr<JsonValue>& json, const std::string& type,
                                              const std::string& context)
    {
        return type.empty() ? fromJsonValue(json) : convertToFieldType(json, type, context);
    }

    const JsonValue& JsonDeserializer::entryAt(const JsonValue::JsonArray& entries, size_t index,
                                               const std::string& context)
    {
        const auto& entry = entries[index];
        const std::string place = placeOf("entries", context);
        if (!entry || !entry->isObject()) throwTypeMismatch(entry, "objects with a key and a value", place);
        const auto key = entry->getProperty("key");
        if (!key || key->isNull()) throw JsonError("JSON deserialization: " + place + " has an entry without a key");
        return *entry;
    }

    value::Value JsonDeserializer::deserializeListCollection(
        const std::shared_ptr<JsonValue>& json, const std::string& className,
        const std::string& declaredType, const std::string& context)
    {
        if (className == stdlib::linkedList::NAME)
            return deserializeLinkedListCollection(json, declaredType, context);

        auto classDef = environment->findClass(className);
        if (!classDef)
            throw JsonError("Unknown class '" + className + "' during JSON deserialization");

        auto instance = value::ObjectInstancePool::getInstance().acquire(classDef);
        bindTypeArguments(instance, json, declaredType);

        // MYT-662: without "elements" the collection is empty, not unset.
        static const std::vector<std::shared_ptr<JsonValue>> NO_ELEMENTS;
        const auto& elements = json->hasProperty("elements") ? arrayAt(*json, "elements", context) : NO_ELEMENTS;
        int64_t count = static_cast<int64_t>(elements.size());

        // Resolve element type from generic binding.
        std::string elemType;
        const auto& bindings = instance->getGenericTypeBindings();
        auto tIt = bindings.find(stdlib::ELEMENT_TYPE_PARAM);
        if (tIt != bindings.end())
            elemType = tIt->second;

        auto dataArr = std::make_shared<value::NativeArray>(elements.size());
        for (size_t i = 0; i < elements.size(); ++i)
        {
            value::Value elem = elementOf(elements[i], elemType, context);
            dataArr->set(i, elem);
        }

        if (className == stdlib::arrayList::NAME)
        {
            instance->setField(stdlib::arrayList::DATA, dataArr);
            instance->setField(stdlib::arrayList::COUNT, count);
            instance->setField(stdlib::arrayList::CAPACITY, count);
        }
        else if (className == stdlib::stack::NAME)
        {
            instance->setField(stdlib::stack::DATA, dataArr);
            instance->setField(stdlib::stack::TOP, count - 1);
            instance->setField(stdlib::stack::CAPACITY, count);
        }
        else if (className == stdlib::arrayQueue::NAME)
        {
            instance->setField(stdlib::arrayQueue::DATA, dataArr);
            instance->setField(stdlib::arrayQueue::FRONT, int64_t(0));
            instance->setField(stdlib::arrayQueue::REAR, count);
            instance->setField(stdlib::arrayQueue::COUNT, count);
            instance->setField(stdlib::arrayQueue::CAPACITY, count);
        }

        return instance;
    }

    value::Value JsonDeserializer::deserializeLinkedListCollection(
        const std::shared_ptr<JsonValue>& json, const std::string& declaredType,
        const std::string& context)
    {
        auto classDef = environment->findClass(stdlib::linkedList::NAME);
        if (!classDef)
            throw JsonError("Unknown class 'LinkedList' during JSON deserialization");

        auto nodeDef = environment->findClass(stdlib::node::NAME);
        if (!nodeDef)
            throw JsonError("Unknown class 'Node' during JSON deserialization");

        auto instance = value::ObjectInstancePool::getInstance().acquire(classDef);
        bindTypeArguments(instance, json, declaredType);

        if (!json->hasProperty("elements"))
        {
            instance->setField(stdlib::linkedList::HEAD, nullptr);
            instance->setField(stdlib::linkedList::TAIL, nullptr);
            instance->setField(stdlib::linkedList::COUNT, int64_t(0));
            return instance;
        }

        const auto& elements = arrayAt(*json, "elements", context);
        if (elements.empty())
        {
            instance->setField(stdlib::linkedList::HEAD, nullptr);
            instance->setField(stdlib::linkedList::TAIL, nullptr);
            instance->setField(stdlib::linkedList::COUNT, int64_t(0));
            return instance;
        }

        std::string elemType;
        const auto& bindings = instance->getGenericTypeBindings();
        auto tIt = bindings.find(stdlib::ELEMENT_TYPE_PARAM);
        if (tIt != bindings.end())
            elemType = tIt->second;

        std::shared_ptr<runtimeTypes::klass::ObjectInstance> headNode;
        std::shared_ptr<runtimeTypes::klass::ObjectInstance> prevNode;

        for (size_t i = 0; i < elements.size(); ++i)
        {
            auto node = value::ObjectInstancePool::getInstance().acquire(nodeDef);
            // MYT-662: before it is linked, or the links raise no suspects.
            node->registerWithGC();
            if (!elemType.empty())
                node->setGenericTypeBinding(stdlib::ELEMENT_TYPE_PARAM, elemType);

            value::Value elemVal = elementOf(elements[i], elemType, context);

            node->setField(stdlib::node::DATA, elemVal);
            node->setField(stdlib::node::NEXT, nullptr);
            node->setField(stdlib::node::PREV, prevNode ? value::Value(prevNode) : value::Value(nullptr));

            if (prevNode)
                prevNode->setField(stdlib::node::NEXT, value::Value(node));

            if (i == 0)
                headNode = node;

            prevNode = node;
        }

        instance->setField(stdlib::linkedList::HEAD, value::Value(headNode));
        instance->setField(stdlib::linkedList::TAIL, value::Value(prevNode));
        instance->setField(stdlib::linkedList::COUNT, static_cast<int64_t>(elements.size()));

        return instance;
    }

    // Mirrors the native hashCode() built-in (environment/registry/builtin/BuiltinNatives.cpp).
    // String values use deterministic FNV-1a; other primitives keep the runtime hash arms.
    // WARNING: if BuiltinNatives.cpp's hashCode_fn changes, this must be updated to match.
    int64_t JsonDeserializer::computeHashCode(const value::Value& val)
    {
        if (value::isInt(val) || value::isFloat(val) || value::isBool(val) ||
            value::isString(val) || value::isInternedString(val))
        {
            return hashPrimitive(val);
        }

        // Object wrapper: pull the `value` field and hash its primitive payload.
        if (value::isObject(val))
        {
            auto obj = value::asObject(val);
            if (!obj) return 0;
            value::Value innerVal = obj->getFieldValue(stdlib::box::VALUE);
            if (value::isVoid(innerVal)) return 0;
            return hashPrimitive(innerVal);
        }

        // Value-object wrapper: same idea, via ValueObject::getFieldValue.
        if (value::isValueObject(val))
        {
            auto vo = value::asValueObject(val);
            if (!vo) return 0;
            value::Value inner = vo->getFieldValue(stdlib::box::VALUE);
            return hashPrimitive(inner);
        }

        return 0;
    }

    // Mirrors HashMap.mt/HashSet.mt hash-to-slot mapping.
    // WARNING: if HashMap.mt's getBucketIndex() changes, this must be updated to match.
    // Capacity is always a power of two.
    int64_t JsonDeserializer::computeBucketIndex(int64_t hash, int64_t capacity)
    {
        return hash & (capacity - 1);
    }

    value::Value JsonDeserializer::deserializeHashMapCollection(
        const std::shared_ptr<JsonValue>& json, const std::string& declaredType,
        const std::string& context)
    {
        auto classDef = environment->findClass(stdlib::hashMap::NAME);
        if (!classDef)
            throw JsonError("Unknown class 'HashMap' during JSON deserialization");

        auto instance = value::ObjectInstancePool::getInstance().acquire(classDef);
        bindTypeArguments(instance, json, declaredType);

        std::string keyType, valType;
        const auto& bindings = instance->getGenericTypeBindings();
        auto kIt = bindings.find(stdlib::hashMap::KEY_TYPE_PARAM);
        auto vIt = bindings.find(stdlib::hashMap::VALUE_TYPE_PARAM);
        if (kIt != bindings.end()) keyType = kIt->second;
        if (vIt != bindings.end()) valType = vIt->second;

        auto specializedKeyTag = specializableTypeNameToTag(keyType);
        if (value::SpecializedCollectionStorage::isSpecializableKeyTag(specializedKeyTag))
        {
            size_t initialCapacity = 32;
            if (json->hasProperty("entries"))
            {
                const auto& entries = arrayAt(*json, "entries", context);
                while (entries.size() > initialCapacity * 3 / 4) initialCapacity *= 2;
                instance->attachSpecializedCollection(
                    value::SpecializedCollectionStorage::Kind::MAP,
                    specializedKeyTag,
                    initialCapacity);
                auto* storage = instance->getSpecializedCollection();
                for (size_t e = 0; e < entries.size(); ++e)
                {
                    const JsonValue& entry = entryAt(entries, e, context);
                    value::Value key = elementOf(entry.getProperty("key"), keyType, context);
                    value::Value val = elementOf(entry.getProperty("value"), valType, context);
                    value::Value oldValue;
                    storage->put(key, val, oldValue);
                }
            }
            else
            {
                instance->attachSpecializedCollection(
                    value::SpecializedCollectionStorage::Kind::MAP,
                    specializedKeyTag,
                    initialCapacity);
            }
            return instance;
        }

        if (!json->hasProperty("entries"))
        {
            // Phase 3 layout: flat 1D NativeArrays, length = capacity.
            // keys[i] == null marks empty slot.
            int64_t capacity = 32;
            auto keys = std::make_shared<value::NativeArray>(static_cast<size_t>(capacity));
            auto values = std::make_shared<value::NativeArray>(static_cast<size_t>(capacity));
            auto hashes = std::make_shared<value::NativeArray>(static_cast<size_t>(capacity));
            // 1-arg NativeArray ctor uses VOID type — slots default to monostate,
            // not NULL_TYPE. Explicitly null-init so the linear probe terminates.
            for (size_t i = 0; i < static_cast<size_t>(capacity); ++i)
            {
                keys->set(i, nullptr);
                values->set(i, nullptr);
            }

            instance->setField(stdlib::hashMap::KEYS, keys);
            instance->setField(stdlib::hashMap::VALUES, values);
            instance->setField(stdlib::hashMap::HASHES, hashes);
            instance->setField(stdlib::hashMap::CAPACITY, capacity);
            instance->setField(stdlib::hashMap::COUNT, int64_t(0));
            return instance;
        }

        const auto& entries = arrayAt(*json, "entries", context);
        int64_t count = static_cast<int64_t>(entries.size());

        int64_t capacity = 32;
        while (count > capacity * 3 / 4) capacity *= 2;

        auto keys = std::make_shared<value::NativeArray>(static_cast<size_t>(capacity));
        auto values = std::make_shared<value::NativeArray>(static_cast<size_t>(capacity));
        auto hashes = std::make_shared<value::NativeArray>(static_cast<size_t>(capacity));
        // Null-init: VOID-typed arrays don't default to NULL_TYPE, so the
        // linear probe needs explicit nulls to find empty slots.
        for (size_t i = 0; i < static_cast<size_t>(capacity); ++i)
        {
            keys->set(i, nullptr);
            values->set(i, nullptr);
        }

        const int64_t mask = capacity - 1;
        for (size_t e = 0; e < entries.size(); ++e)
        {
            const JsonValue& entry = entryAt(entries, e, context);
            value::Value key = elementOf(entry.getProperty("key"), keyType, context);
            value::Value val = elementOf(entry.getProperty("value"), valType, context);

            int64_t rawHash = computeHashCode(key);
            int64_t idx = rawHash & mask;

            while (!value::isNullType(keys->get(static_cast<size_t>(idx))))
                idx = (idx + 1) & mask;

            keys->set(static_cast<size_t>(idx), key);
            values->set(static_cast<size_t>(idx), val);
            hashes->set(static_cast<size_t>(idx), rawHash);
        }

        instance->setField(stdlib::hashMap::KEYS, keys);
        instance->setField(stdlib::hashMap::VALUES, values);
        instance->setField(stdlib::hashMap::HASHES, hashes);
        instance->setField(stdlib::hashMap::CAPACITY, capacity);
        instance->setField(stdlib::hashMap::COUNT, count);

        return instance;
    }

    value::Value JsonDeserializer::deserializeHashSetCollection(
        const std::shared_ptr<JsonValue>& json, const std::string& declaredType,
        const std::string& context)
    {
        auto classDef = environment->findClass(stdlib::hashSet::NAME);
        if (!classDef)
            throw JsonError("Unknown class 'HashSet' during JSON deserialization");

        auto instance = value::ObjectInstancePool::getInstance().acquire(classDef);
        bindTypeArguments(instance, json, declaredType);

        std::string elemType;
        const auto& bindings = instance->getGenericTypeBindings();
        auto tIt = bindings.find(stdlib::ELEMENT_TYPE_PARAM);
        if (tIt != bindings.end()) elemType = tIt->second;

        auto specializedElemTag = specializableTypeNameToTag(elemType);
        if (value::SpecializedCollectionStorage::isSpecializableKeyTag(specializedElemTag))
        {
            size_t initialCapacity = 32;
            if (json->hasProperty("elements"))
            {
                const auto& elementsJson = arrayAt(*json, "elements", context);
                while (elementsJson.size() > initialCapacity * 3 / 4) initialCapacity *= 2;
                instance->attachSpecializedCollection(
                    value::SpecializedCollectionStorage::Kind::SET,
                    specializedElemTag,
                    initialCapacity);
                auto* storage = instance->getSpecializedCollection();
                for (size_t e = 0; e < elementsJson.size(); ++e)
                {
                    value::Value elem = elementOf(elementsJson[e], elemType, context);
                    storage->add(elem);
                }
            }
            else
            {
                instance->attachSpecializedCollection(
                    value::SpecializedCollectionStorage::Kind::SET,
                    specializedElemTag,
                    initialCapacity);
            }
            return instance;
        }

        if (!json->hasProperty("elements"))
        {
            // Phase 3 layout: flat 1D NativeArrays.
            int64_t capacity = 32;
            auto elements = std::make_shared<value::NativeArray>(static_cast<size_t>(capacity));
            auto hashes = std::make_shared<value::NativeArray>(static_cast<size_t>(capacity));
            // Null-init for empty-slot detection (VOID array slots default to monostate).
            for (size_t i = 0; i < static_cast<size_t>(capacity); ++i)
                elements->set(i, nullptr);

            instance->setField(stdlib::hashSet::ELEMENTS, elements);
            instance->setField(stdlib::hashSet::HASHES, hashes);
            instance->setField(stdlib::hashSet::CAPACITY, capacity);
            instance->setField(stdlib::hashSet::COUNT, int64_t(0));
            return instance;
        }

        const auto& elementsJson = arrayAt(*json, "elements", context);
        int64_t count = static_cast<int64_t>(elementsJson.size());

        int64_t capacity = 32;
        while (count > capacity * 3 / 4) capacity *= 2;

        auto elements = std::make_shared<value::NativeArray>(static_cast<size_t>(capacity));
        auto hashes = std::make_shared<value::NativeArray>(static_cast<size_t>(capacity));
        // Null-init for empty-slot detection.
        for (size_t i = 0; i < static_cast<size_t>(capacity); ++i)
            elements->set(i, nullptr);

        const int64_t mask = capacity - 1;
        for (size_t e = 0; e < elementsJson.size(); ++e)
        {
            value::Value elem = elementOf(elementsJson[e], elemType, context);

            int64_t rawHash = computeHashCode(elem);
            int64_t idx = rawHash & mask;

            while (!value::isNullType(elements->get(static_cast<size_t>(idx))))
                idx = (idx + 1) & mask;

            elements->set(static_cast<size_t>(idx), elem);
            hashes->set(static_cast<size_t>(idx), rawHash);
        }

        instance->setField(stdlib::hashSet::ELEMENTS, elements);
        instance->setField(stdlib::hashSet::HASHES, hashes);
        instance->setField(stdlib::hashSet::CAPACITY, capacity);
        instance->setField(stdlib::hashSet::COUNT, count);

        return instance;
    }
}
