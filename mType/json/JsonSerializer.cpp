#include "JsonSerializer.hpp"
#include "JsonError.hpp"
#include <cstddef>
#include <cstdint>
#include "../value/ObjectInstance.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../environment/registry/FieldDefinition.hpp"
#include "../value/NativeArray.hpp"
#include "../value/ValueObject.hpp"
#include "../value/ValueShim.hpp"
#include "../vm/runtime/utils/ErrorLocationHelper.hpp"
#include "../vm/runtime/utils/NativeArrayAccess.hpp"
#include "../vm/runtime/utils/UnknownTypeArgument.hpp"
#include <stdexcept>
#include "../constants/StdlibContract.hpp"

namespace
{
    void checkReservedFieldName(const std::string& fieldName, const std::string& className)
    {
        if (fieldName.size() >= 2 && fieldName[0] == '_' && fieldName[1] == '_')
        {
            throw json::JsonError(
                "Cannot serialize class '" + className + "': field '" + fieldName
                + "' conflicts with reserved JSON metadata prefix '__'");
        }
    }
}

namespace json
{
    namespace stdlib = ::constants::stdlib;

    JsonSerializer::JsonSerializer(std::shared_ptr<environment::Environment> env,
                                   const SerializationOptions& opts)
        : environment(std::move(env)), options(opts)
    {
    }

    std::string JsonSerializer::serialize(const value::Value& val)
    {
        visitedObjects.clear();
        currentDepth = 0;
        auto jsonVal = serializeValue(val);
        return jsonVal->toJsonString(options.prettyPrint);
    }

    std::shared_ptr<JsonValue> JsonSerializer::toJsonValue(const value::Value& val)
    {
        visitedObjects.clear();
        currentDepth = 0;
        return serializeValue(val);
    }

    std::shared_ptr<JsonValue> JsonSerializer::serializeValue(const value::Value& val)
    {
        if (value::isVoid(val) || value::isNullType(val))
            return JsonValue::null();
        if (value::isInt(val))
            return JsonValue::integer(value::asInt(val));
        if (value::isFloat(val))
            return JsonValue::floating(value::asFloat(val));
        if (value::isBool(val))
            return JsonValue::boolean(value::asBool(val));
        // MYT-317: SSO-aware. Folds the three string forms (STD_STRING heap,
        // INTERNED_STRING heap, STRING_INLINE) into a single branch.
        if (value::isAnyString(val))
            return JsonValue::string(std::string(value::asStringView(val)));
        if (value::isObject(val))
        {
            auto p = value::asObject(val);
            return p ? serializeObject(p) : JsonValue::null();
        }
        if (value::isValueObject(val))
        {
            auto p = value::asValueObject(val);
            return p ? serializeValueObject(p) : JsonValue::null();
        }
        if (value::isNativeArray(val))
        {
            auto p = value::asNativeArray(val);
            return p ? serializeArray(p) : JsonValue::null();
        }
        if (value::isFlatMultiArray(val))
            return serializeMultiArray(value::asFlatMultiArray(val));
        if (value::isSparseMultiArray(val))
            return serializeMultiArray(value::asSparseMultiArray(val));
        if (value::isLambda(val))
            rejectFunctionValue("");
        // A Promise has no JSON form.
        return JsonValue::null();
    }

    void JsonSerializer::rejectFunctionValue(const std::string& where) const
    {
        vm::runtime::utils::ErrorLocationHelper::throwUserException(
            environment, "UnsupportedOperationException",
            "Json.serialize: a function value" + where + " cannot be represented in JSON");
    }

    std::shared_ptr<JsonValue> JsonSerializer::serializeObject(
        const std::shared_ptr<runtimeTypes::klass::ObjectInstance>& obj)
    {
        DepthGuard guard(*this);

        const void* ptr = obj.get();
        if (visitedObjects.count(ptr))
        {
            throw json::JsonError("Circular reference detected while serializing object of type '"
                                            + obj->getTypeName() + "'");
        }
        CycleGuard cycleGuard(visitedObjects, ptr);

        if (isCollectionType(obj->getTypeName()))
            return serializeCollection(obj);

        auto jsonObj = JsonValue::object();
        jsonObj->setProperty("__type", JsonValue::string(obj->getTypeName()));

        const auto& bindings = obj->getGenericTypeBindings();
        if (!bindings.empty())
            addGenericBindings(bindings, jsonObj);

        for (const auto& [name, fieldVal] : obj->getAllFields())
        {
            checkReservedFieldName(name, obj->getTypeName());
            if (value::isLambda(fieldVal))
                rejectFunctionValue(" (field '" + name + "' of '" + obj->getTypeName() + "')");
            jsonObj->setProperty(name, serializeValue(fieldVal));
        }

        if (options.includeStaticFields)
        {
            auto classDef = obj->getClassDefinition();
            if (classDef)
                addStaticFields(classDef, jsonObj);
        }

        return jsonObj;
    }

    std::shared_ptr<JsonValue> JsonSerializer::serializeValueObject(
        const std::shared_ptr<value::ValueObject>& obj)
    {
        DepthGuard guard(*this);

        auto jsonObj = JsonValue::object();
        auto classDef = obj->getClassDefinition();

        if (classDef)
            jsonObj->setProperty("__type", JsonValue::string(classDef->getClassName()));

        const auto& bindings = obj->getGenericTypeBindings();
        if (!bindings.empty())
            addGenericBindings(bindings, jsonObj);

        if (classDef)
        {
            const auto& fields = classDef->getInstanceFields();
            for (const auto& [name, fieldDef] : fields)
            {
                checkReservedFieldName(name, classDef->getClassName());
                value::Value fieldVal = obj->getFieldValue(name);
                if (value::isLambda(fieldVal))
                    rejectFunctionValue(" (field '" + name + "' of '" + classDef->getClassName() + "')");
                jsonObj->setProperty(name, serializeValue(fieldVal));
            }

            if (options.includeStaticFields)
                addStaticFields(classDef, jsonObj);
        }

        return jsonObj;
    }

    std::shared_ptr<JsonValue> JsonSerializer::serializeArray(
        const std::shared_ptr<value::NativeArray>& arr)
    {
        DepthGuard guard(*this);

        auto jsonArr = JsonValue::array();
        size_t len = arr->size();

        for (size_t i = 0; i < len; ++i)
        {
            value::Value elem = arr->get(i);
            jsonArr->addToArray(serializeValue(elem));
        }

        return jsonArr;
    }

    template<typename Multi>
    std::shared_ptr<JsonValue> JsonSerializer::serializeMultiArray(const std::shared_ptr<Multi>& arr)
    {
        DepthGuard guard(*this);

        auto jsonArr = JsonValue::array();
        for (size_t i = 0; i < arr->size(); ++i)
        {
            // A row, or the element of a one-dimensional view.
            jsonArr->addToArray(serializeValue(vm::runtime::utils::NativeArrayAccess::multiArrayElement(arr, i)));
        }
        return jsonArr;
    }

    void JsonSerializer::addStaticFields(
        const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
        std::shared_ptr<JsonValue>& jsonObj)
    {
        const auto& staticFields = classDef->getStaticFields();
        if (staticFields.empty()) return;

        auto staticJson = JsonValue::object();
        for (const auto& [name, fieldDef] : staticFields)
        {
            const value::Value& val = fieldDef->getValue();
            staticJson->setProperty(name, serializeValue(val));
        }
        jsonObj->setProperty("__static", std::move(staticJson));
    }

    void JsonSerializer::addGenericBindings(
        const std::unordered_map<std::string, std::string>& bindings,
        std::shared_ptr<JsonValue>& jsonObj)
    {
        auto genJson = JsonValue::object();
        for (const auto& [param, type] : bindings)
        {
            if (vm::runtime::utils::namesUnknownArgument(type))
            {
                return;  // nobody could read it back
            }
            genJson->setProperty(param, JsonValue::string(type));
        }
        jsonObj->setProperty("__generics", std::move(genJson));
    }

    bool JsonSerializer::isCollectionType(const std::string& typeName)
    {
        return typeName == stdlib::arrayList::NAME || typeName == stdlib::hashMap::NAME ||
               typeName == stdlib::hashSet::NAME || typeName == stdlib::linkedList::NAME ||
               typeName == stdlib::stack::NAME || typeName == stdlib::arrayQueue::NAME;
    }

    JsonSerializer::DepthGuard::DepthGuard(JsonSerializer& s) : serializer(s)
    {
        if (serializer.currentDepth >= serializer.options.maxDepth)
        {
            throw json::JsonError(
                "Maximum serialization depth (" + std::to_string(serializer.options.maxDepth)
                + ") exceeded. Possible circular reference or deeply nested structure.");
        }
        serializer.currentDepth++;
    }

    JsonSerializer::DepthGuard::~DepthGuard()
    {
        serializer.currentDepth--;
    }

    JsonSerializer::CycleGuard::CycleGuard(std::unordered_set<const void*>& visited, const void* p)
        : visited(visited), ptr(p)
    {
        visited.insert(ptr);
    }

    JsonSerializer::CycleGuard::~CycleGuard()
    {
        visited.erase(ptr);
    }
}
