#include "JsonDeserializer.hpp"
#include <cstddef>
#include <cstdint>
#include "../value/ObjectInstance.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../value/NativeArray.hpp"
#include "../value/ObjectInstancePool.hpp"
#include "../value/ValueShim.hpp"
#include "../errors/RuntimeException.hpp"
#include "../constants/StdlibContract.hpp"

namespace json
{
    namespace stdlib = ::constants::stdlib;

    value::Value JsonDeserializer::deserializeCollection(
        const std::shared_ptr<JsonValue>& json, const std::string& className)
    {
        std::string collType = json->getProperty("__collection")->asString();

        value::Value collection;
        if (collType == "list")
            collection = deserializeListCollection(json, className);
        else if (collType == "map")
            collection = deserializeHashMapCollection(json);
        else if (collType == "set")
            collection = deserializeHashSetCollection(json);
        else
            throw errors::RuntimeException(
                "Unknown collection type '" + collType + "' during JSON deserialization");

        value::asObject(collection)->registerWithGC();  // MYT-662: as after `new`
        return collection;
    }

    value::Value JsonDeserializer::deserializeListCollection(
        const std::shared_ptr<JsonValue>& json, const std::string& className)
    {
        if (className == stdlib::linkedList::NAME)
            return deserializeLinkedListCollection(json);

        auto classDef = environment->findClass(className);
        if (!classDef)
            throw errors::RuntimeException("Unknown class '" + className + "' during JSON deserialization");

        auto instance = value::ObjectInstancePool::getInstance().acquire(classDef);

        if (json->hasProperty("__generics"))
            applyGenericBindings(instance, json->getProperty("__generics"));

        // MYT-662: without "elements" the collection is empty, not unset.
        static const std::vector<std::shared_ptr<JsonValue>> NO_ELEMENTS;
        const auto& elements = json->hasProperty("elements") ? json->getProperty("elements")->asArray() : NO_ELEMENTS;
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
            value::Value elem = elemType.empty()
                ? fromJsonValue(elements[i])
                : convertToFieldType(elements[i], elemType);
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
        const std::shared_ptr<JsonValue>& json)
    {
        auto classDef = environment->findClass(stdlib::linkedList::NAME);
        if (!classDef)
            throw errors::RuntimeException("Unknown class 'LinkedList' during JSON deserialization");

        auto nodeDef = environment->findClass(stdlib::node::NAME);
        if (!nodeDef)
            throw errors::RuntimeException("Unknown class 'Node' during JSON deserialization");

        auto instance = value::ObjectInstancePool::getInstance().acquire(classDef);

        if (json->hasProperty("__generics"))
            applyGenericBindings(instance, json->getProperty("__generics"));

        if (!json->hasProperty("elements"))
        {
            instance->setField(stdlib::linkedList::HEAD, nullptr);
            instance->setField(stdlib::linkedList::TAIL, nullptr);
            instance->setField(stdlib::linkedList::COUNT, int64_t(0));
            return instance;
        }

        const auto& elements = json->getProperty("elements")->asArray();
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

            value::Value elemVal = elemType.empty()
                ? fromJsonValue(elements[i])
                : convertToFieldType(elements[i], elemType);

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
}
