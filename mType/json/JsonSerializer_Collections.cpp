#include "JsonSerializer.hpp"
#include <cstddef>
#include <cstdint>
#include "../value/ObjectInstance.hpp"
#include "../value/NativeArray.hpp"
#include "../value/ValueShim.hpp"
#include "../errors/RuntimeException.hpp"
#include "../constants/StdlibContract.hpp"

namespace
{
    // MYT-189: ported from std::variant accessors to the ValueShim.
    template<typename T>
    T safeGet(const value::Value& val, const std::string& context)
    {
        if constexpr (std::is_same_v<T, int64_t>)
        {
            if (!value::isInt(val))
                throw errors::RuntimeException("Unexpected value type while " + context);
            return value::asInt(val);
        }
        else if constexpr (std::is_same_v<T, std::shared_ptr<value::NativeArray>>)
        {
            if (!value::isNativeArray(val))
                throw errors::RuntimeException("Unexpected value type while " + context);
            return value::asNativeArray(val);
        }
        else if constexpr (std::is_same_v<T, std::shared_ptr<runtimeTypes::klass::ObjectInstance>>)
        {
            if (!value::isObject(val))
                throw errors::RuntimeException("Unexpected value type while " + context);
            return value::asObject(val);
        }
        else
        {
            static_assert(sizeof(T*) == 0,
                "safeGet only supports int64_t, shared_ptr<NativeArray>, shared_ptr<ObjectInstance>");
        }
    }
}

namespace json
{
    namespace stdlib = ::constants::stdlib;

    std::shared_ptr<JsonValue> JsonSerializer::serializeCollection(
        const std::shared_ptr<runtimeTypes::klass::ObjectInstance>& obj)
    {
        const std::string& typeName = obj->getTypeName();

        auto jsonObj = JsonValue::object();
        jsonObj->setProperty("__type", JsonValue::string(typeName));

        const auto& bindings = obj->getGenericTypeBindings();
        if (!bindings.empty())
            addGenericBindings(bindings, jsonObj);

        if (typeName == stdlib::arrayList::NAME)
        {
            jsonObj->setProperty("__collection", JsonValue::string("list"));
            jsonObj->setProperty("elements", serializeListCollection(obj, stdlib::arrayList::COUNT, stdlib::arrayList::DATA));
        }
        else if (typeName == stdlib::stack::NAME)
        {
            jsonObj->setProperty("__collection", JsonValue::string("list"));
            jsonObj->setProperty("elements", serializeStackCollection(obj));
        }
        else if (typeName == stdlib::arrayQueue::NAME)
        {
            jsonObj->setProperty("__collection", JsonValue::string("list"));
            jsonObj->setProperty("elements", serializeQueueCollection(obj));
        }
        else if (typeName == stdlib::linkedList::NAME)
        {
            jsonObj->setProperty("__collection", JsonValue::string("list"));
            jsonObj->setProperty("elements", serializeLinkedList(obj));
        }
        else if (typeName == stdlib::hashMap::NAME)
        {
            jsonObj->setProperty("__collection", JsonValue::string("map"));
            jsonObj->setProperty("entries", serializeHashMap(obj));
        }
        else if (typeName == stdlib::hashSet::NAME)
        {
            jsonObj->setProperty("__collection", JsonValue::string("set"));
            jsonObj->setProperty("elements", serializeHashSet(obj));
        }

        return jsonObj;
    }

    std::shared_ptr<JsonValue> JsonSerializer::serializeListCollection(
        const std::shared_ptr<runtimeTypes::klass::ObjectInstance>& obj,
        const std::string& countField, const std::string& dataField)
    {
        auto jsonArr = JsonValue::array();

        value::Value countVal = obj->getFieldValue(countField);
        value::Value dataVal = obj->getFieldValue(dataField);

        if (value::isVoid(countVal) || value::isVoid(dataVal))
            return jsonArr;

        int64_t count = safeGet<int64_t>(countVal,
            "serializing list collection: '" + countField + "' is not an int");
        auto arr = safeGet<std::shared_ptr<value::NativeArray>>(dataVal,
            "serializing list collection: '" + dataField + "' is not an array");
        if (!arr) return jsonArr;

        for (int64_t i = 0; i < count; ++i)
            jsonArr->addToArray(serializeValue(arr->get(static_cast<size_t>(i))));

        return jsonArr;
    }

    std::shared_ptr<JsonValue> JsonSerializer::serializeStackCollection(
        const std::shared_ptr<runtimeTypes::klass::ObjectInstance>& obj)
    {
        auto jsonArr = JsonValue::array();

        value::Value topVal = obj->getFieldValue(stdlib::stack::TOP);
        value::Value dataVal = obj->getFieldValue(stdlib::stack::DATA);

        if (value::isVoid(topVal) || value::isVoid(dataVal))
            return jsonArr;

        int64_t top = safeGet<int64_t>(topVal,
            "serializing Stack: 'top' is not an int");
        auto arr = safeGet<std::shared_ptr<value::NativeArray>>(dataVal,
            "serializing Stack: 'data' is not an array");
        if (!arr || top < 0) return jsonArr;

        for (int64_t i = 0; i <= top; ++i)
            jsonArr->addToArray(serializeValue(arr->get(static_cast<size_t>(i))));

        return jsonArr;
    }

    std::shared_ptr<JsonValue> JsonSerializer::serializeQueueCollection(
        const std::shared_ptr<runtimeTypes::klass::ObjectInstance>& obj)
    {
        auto jsonArr = JsonValue::array();

        value::Value frontVal = obj->getFieldValue(stdlib::arrayQueue::FRONT);
        value::Value countVal = obj->getFieldValue(stdlib::arrayQueue::COUNT);
        value::Value capVal = obj->getFieldValue(stdlib::arrayQueue::CAPACITY);
        value::Value dataVal = obj->getFieldValue(stdlib::arrayQueue::DATA);

        if (value::isVoid(frontVal) || value::isVoid(countVal) ||
            value::isVoid(capVal) || value::isVoid(dataVal))
            return jsonArr;

        int64_t front = safeGet<int64_t>(frontVal,
            "serializing ArrayQueue: 'front' is not an int");
        int64_t count = safeGet<int64_t>(countVal,
            "serializing ArrayQueue: 'count' is not an int");
        int64_t capacity = safeGet<int64_t>(capVal,
            "serializing ArrayQueue: 'capacity' is not an int");
        auto arr = safeGet<std::shared_ptr<value::NativeArray>>(dataVal,
            "serializing ArrayQueue: 'data' is not an array");
        if (!arr) return jsonArr;

        for (int64_t i = 0; i < count; ++i)
        {
            int64_t index = (front + i) % capacity;
            jsonArr->addToArray(serializeValue(arr->get(static_cast<size_t>(index))));
        }

        return jsonArr;
    }

    std::shared_ptr<JsonValue> JsonSerializer::serializeLinkedList(
        const std::shared_ptr<runtimeTypes::klass::ObjectInstance>& obj)
    {
        auto jsonArr = JsonValue::array();

        value::Value headVal = obj->getFieldValue(stdlib::linkedList::HEAD);
        if (value::isVoid(headVal)) return jsonArr;

        if (value::isNullType(headVal))
            return jsonArr;

        auto node = safeGet<std::shared_ptr<runtimeTypes::klass::ObjectInstance>>(headVal,
            "serializing LinkedList: 'head' is not an ObjectInstance");
        while (node)
        {
            value::Value dataVal = node->getFieldValue(stdlib::node::DATA);
            if (!value::isVoid(dataVal))
                jsonArr->addToArray(serializeValue(dataVal));

            value::Value nextVal = node->getFieldValue(stdlib::node::NEXT);
            if (value::isVoid(nextVal)) break;

            if (value::isObject(nextVal))
                node = value::asObject(nextVal);
            else
                break;
        }

        return jsonArr;
    }

    std::shared_ptr<JsonValue> JsonSerializer::serializeHashMap(
        const std::shared_ptr<runtimeTypes::klass::ObjectInstance>& obj)
    {
        auto jsonArr = JsonValue::array();

        if (auto* storage = obj->getSpecializedCollection())
        {
            auto keys = storage->materializeKeys(environment.get());
            auto values = storage->materializeValues();
            for (size_t i = 0; i < storage->size(); ++i)
            {
                auto entry = JsonValue::object();
                entry->setProperty("key", serializeValue(keys->get(i)));
                entry->setProperty("value", serializeValue(values->get(i)));
                jsonArr->addToArray(std::move(entry));
            }
            return jsonArr;
        }

        value::Value capVal = obj->getFieldValue(stdlib::hashMap::CAPACITY);
        value::Value keysVal = obj->getFieldValue(stdlib::hashMap::KEYS);
        value::Value valsVal = obj->getFieldValue(stdlib::hashMap::VALUES);

        if (value::isVoid(capVal) || value::isVoid(keysVal) || value::isVoid(valsVal))
            return jsonArr;

        int64_t capacity = safeGet<int64_t>(capVal,
            "serializing HashMap: 'capacity' is not an int");
        auto keys = safeGet<std::shared_ptr<value::NativeArray>>(keysVal,
            "serializing HashMap: 'keys' is not an array");
        auto values = safeGet<std::shared_ptr<value::NativeArray>>(valsVal,
            "serializing HashMap: 'values' is not an array");
        if (!keys || !values) return jsonArr;

        for (int64_t i = 0; i < capacity; ++i)
        {
            value::Value keyVal = keys->get(static_cast<size_t>(i));
            if (value::isNullType(keyVal)) continue;

            auto entry = JsonValue::object();
            entry->setProperty("key", serializeValue(keyVal));
            entry->setProperty("value", serializeValue(values->get(static_cast<size_t>(i))));
            jsonArr->addToArray(std::move(entry));
        }

        return jsonArr;
    }

    std::shared_ptr<JsonValue> JsonSerializer::serializeHashSet(
        const std::shared_ptr<runtimeTypes::klass::ObjectInstance>& obj)
    {
        auto jsonArr = JsonValue::array();

        if (auto* storage = obj->getSpecializedCollection())
        {
            auto elements = storage->materializeKeys(environment.get());
            for (size_t i = 0; i < storage->size(); ++i)
            {
                jsonArr->addToArray(serializeValue(elements->get(i)));
            }
            return jsonArr;
        }

        value::Value capVal = obj->getFieldValue(stdlib::hashSet::CAPACITY);
        value::Value elemsVal = obj->getFieldValue(stdlib::hashSet::ELEMENTS);

        if (value::isVoid(capVal) || value::isVoid(elemsVal))
            return jsonArr;

        int64_t capacity = safeGet<int64_t>(capVal,
            "serializing HashSet: 'capacity' is not an int");
        auto elements = safeGet<std::shared_ptr<value::NativeArray>>(elemsVal,
            "serializing HashSet: 'elements' is not an array");
        if (!elements) return jsonArr;

        for (int64_t i = 0; i < capacity; ++i)
        {
            value::Value elem = elements->get(static_cast<size_t>(i));
            if (value::isNullType(elem)) continue;
            jsonArr->addToArray(serializeValue(elem));
        }

        return jsonArr;
    }
}
