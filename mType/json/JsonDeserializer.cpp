#include "JsonDeserializer.hpp"
#include <cstddef>
#include <cstdint>
#include "JsonParser.hpp"
#include "../value/ObjectInstance.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../environment/registry/FieldDefinition.hpp"
#include "../value/NativeArray.hpp"
#include "../value/ObjectInstancePool.hpp"
#include "../value/PrimitiveTypeTag.hpp"
#include "../value/StringPool.hpp"
#include "../value/ValueShim.hpp"
#include "../errors/RuntimeException.hpp"
#include "../types/UnifiedType.hpp"
#include "../types/TypeConversionUtils.hpp"
#include "../reflection/core/DefaultedInstance.hpp"
#include "../reflection/core/MemberLookup.hpp"
#include "../reflection/core/ReflectedValues.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <optional>
#include <sstream>

namespace json
{
    namespace
    {
        using value::PrimitiveTypeTag;

        // The primitive type `typeName` names, NONE for a class or an array.
        // MYT-662, MYT-720: JSON null fits every type but these.
        PrimitiveTypeTag primitiveTagOf(const std::string& typeName)
        {
            if (typeName == "int") return PrimitiveTypeTag::INT;
            if (typeName == "float") return PrimitiveTypeTag::FLOAT;
            if (typeName == "bool") return PrimitiveTypeTag::BOOL;
            if (typeName == "string") return PrimitiveTypeTag::STRING;
            return PrimitiveTypeTag::NONE;
        }

        // `json` as an int: a whole number in the range of one, however it is
        // written (3, 3.0, 3e0).
        std::optional<int64_t> integerOf(const JsonValue& json)
        {
            if (json.isInt()) return json.asInt();
            if (!json.isFloat()) return std::nullopt;
            constexpr double LIMIT = 9223372036854775808.0;  // 2^63, the first one too large
            const double number = json.asFloat();
            if (number < -LIMIT || number >= LIMIT || std::trunc(number) != number) return std::nullopt;
            return static_cast<int64_t>(number);
        }

        // `json` as a raw value of the primitive `tag`; nothing when it is
        // of another type (or `tag` is NONE).
        std::optional<value::Value> scalarAs(const JsonValue& json, PrimitiveTypeTag tag)
        {
            switch (tag)
            {
                case PrimitiveTypeTag::INT:
                    if (const auto integer = integerOf(json)) return value::Value(*integer);
                    break;
                case PrimitiveTypeTag::FLOAT:
                    if (json.isNumber()) return value::Value(json.asFloat());
                    break;
                case PrimitiveTypeTag::BOOL:
                    if (json.isBool()) return value::Value(json.asBool());
                    break;
                case PrimitiveTypeTag::STRING:
                    if (json.isString())
                        return value::Value(value::StringPool::getInstance().intern(json.asString()));
                    break;
                default:
                    break;
            }
            return std::nullopt;
        }

        constexpr const char* OBJECT_TYPE = "Object";

        // `type` as convertToFieldType reads it: "int[]" for an array (its
        // name is only "Array").
        std::string spellingOf(const ::types::UnifiedType& type)
        {
            if (!type.isArray()) return ::types::TypeConversionUtils::stripNullable(type.getName());
            const auto element = type.getElementType();
            return (element ? spellingOf(*element) : OBJECT_TYPE) + "[]";
        }

        // What `classDef`'s extends clauses give the type parameter
        // `parameter` of its ancestor `owner`; `parameter` itself when they
        // do not say.
        std::string boundByExtendsClauses(const runtimeTypes::klass::ClassDefinition& classDef,
                                          const runtimeTypes::klass::ClassDefinition& owner,
                                          const std::string& parameter)
        {
            const auto levels = classDef.ancestorTypeBindings();
            size_t level = 0;
            for (auto parent = classDef.getParentClass(); parent && level < levels.size();
                 parent = parent->getParentClass(), ++level)
            {
                if (parent.get() != &owner) continue;
                const auto bound = levels[level].find(parameter);
                return bound != levels[level].end() ? bound->second : parameter;
            }
            return parameter;
        }
    }

    JsonDeserializer::JsonDeserializer(std::shared_ptr<environment::Environment> env)
        : environment(std::move(env))
    {
    }

    value::Value JsonDeserializer::deserialize(const std::string& jsonString)
    {
        currentDepth = 0;
        auto jsonVal = JsonParser::parse(jsonString);
        return fromJsonValue(jsonVal);
    }

    value::Value JsonDeserializer::deserializeAs(const std::string& jsonString,
                                                  const std::string& className)
    {
        currentDepth = 0;
        auto jsonVal = JsonParser::parse(jsonString);

        if (className.ends_with("[]"))
            return convertToFieldType(jsonVal, className);
        if (jsonVal->isObject())
            return deserializeObjectAs(jsonVal, className);

        return fromJsonValue(jsonVal);
    }

    value::Value JsonDeserializer::fromJsonValue(const std::shared_ptr<JsonValue>& json)
    {
        if (!json || json->isNull())
            return nullptr;

        switch (json->getType())
        {
            case JsonType::BOOLEAN:
                return json->asBool();
            case JsonType::INTEGER:
                return json->asInt();
            case JsonType::FLOAT:
                return json->asFloat();
            case JsonType::STRING:
                return value::StringPool::getInstance().intern(json->asString());
            case JsonType::ARRAY:
                return deserializeArray(json, OBJECT_TYPE, "");
            case JsonType::OBJECT:
                return deserializeObject(json);
            default:
                return nullptr;
        }
    }

    value::Value JsonDeserializer::deserializeObject(const std::shared_ptr<JsonValue>& json,
                                                      const std::string& context)
    {
        if (!json->hasProperty("__type"))
        {
            throw errors::RuntimeException(
                "Cannot deserialize untyped JSON object. "
                "Use deserializeAs() to specify target class, "
                "or ensure JSON contains '__type' metadata.");
        }

        auto typeProp = json->getProperty("__type");
        std::string className = typeProp->asString();

        return deserializeObjectAs(json, className, context);
    }

    value::Value JsonDeserializer::deserializeObjectAs(
        const std::shared_ptr<JsonValue>& json,
        const std::string& className,
        const std::string& context)
    {
        DepthGuard guard(*this);

        if (json->hasProperty("__collection"))
            return deserializeCollection(json, className, context);

        auto classDef = environment->findClass(className);
        if (!classDef)
        {
            throw errors::RuntimeException(
                "Unknown class '" + className + "' during JSON deserialization");
        }
        if (classDef->isAbstract())
            throw errors::RuntimeException("Cannot deserialize abstract class '" + className + "'");

        auto instance = value::ObjectInstancePool::getInstance().acquire(classDef);

        // Restore generic bindings first — needed for typed field resolution.
        if (json->hasProperty("__generics"))
            applyGenericBindings(instance, json->getProperty("__generics"));

        // MYT-559: populateInstanceFields visits the inherited fields too.
        populateInstanceFields(instance, classDef, json);

        if (json->hasProperty("__static"))
            populateStaticFields(classDef, json->getProperty("__static"));

        // Value classes need ValueObject, not ObjectInstance.
        if (classDef->isValueClass())
            return instance->toValueObject();

        // MYT-662: as after `new`, so a cycle the script makes is collected.
        instance->registerWithGC();
        return instance;
    }

    value::Value JsonDeserializer::deserializeArray(
        const std::shared_ptr<JsonValue>& json,
        const std::string& elementType,
        const std::string& context)
    {
        DepthGuard guard(*this);

        // As NEW_ARRAY makes one: `int[]` holds ints, `int[][]` holds int[]s.
        const auto& arr = json->asArray();
        auto nativeArr = std::make_shared<value::NativeArray>(
            arr.size(), ::types::TypeConversionUtils::stringToValueType(elementType), elementType);

        // The elements of an Object[] are read as the JSON types them.
        const bool untyped = elementType == OBJECT_TYPE;
        for (size_t i = 0; i < arr.size(); ++i)
        {
            nativeArr->set(i, untyped ? fromJsonValue(arr[i]) : convertToFieldType(arr[i], elementType, context));
        }

        return nativeArr;
    }

    void JsonDeserializer::populateInstanceFields(
        std::shared_ptr<runtimeTypes::klass::ObjectInstance>& instance,
        const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
        const std::shared_ptr<JsonValue>& json)
    {
        // MYT-559: the reflection core's instance fields: own first, then
        // each ancestor's. MYT-661: each is written once, in its declaring
        // class's slot; a name declared at two levels sets the nearest one.
        // MYT-662: every other field gets the value it has before a
        // constructor runs.
        reflection::MemberLookup::forEachInstanceField(classDef,
            [&](const auto& owner, const std::shared_ptr<runtimeTypes::klass::FieldDefinition>& fieldDef,
                const std::string& name)
            {
                const size_t slot = owner->getOwnFieldIndex(name);
                const bool nearest = slot == classDef->getFieldIndex(name);
                if (!nearest || !json->hasProperty(name))
                {
                    instance->setFieldByIndex(slot, reflection::DefaultedInstance::initialValueOf(*fieldDef));
                    return;
                }

                const std::string fieldType = resolveFieldType(fieldDef, owner, classDef, instance);
                instance->setFieldByIndex(
                    slot, convertToFieldType(json->getProperty(name), fieldType, "field '" + name + "'"));
            });
    }

    void JsonDeserializer::populateStaticFields(
        const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
        const std::shared_ptr<JsonValue>& staticJson)
    {
        if (!staticJson || !staticJson->isObject()) return;

        // MYT-559: the class's own static fields (declared scope), as before.
        for (const auto& hit : reflection::MemberLookup::fields(classDef, true))
        {
            if (!hit.definition->isStatic() || !staticJson->hasProperty(hit.name)) continue;
            // MYT-662: a static final keeps its value, as with Field.set.
            // Skipped, not refused: serializeWithOptions writes it.
            if (hit.definition->isFinal()) continue;

            auto fieldJson = staticJson->getProperty(hit.name);
            std::string fieldType = resolveFieldTypeFromDef(hit.definition);
            value::Value val = convertToFieldType(fieldJson, fieldType, "static field '" + hit.name + "'");
            hit.definition->setValue(val);
        }
    }

    void JsonDeserializer::applyGenericBindings(
        std::shared_ptr<runtimeTypes::klass::ObjectInstance>& instance,
        const std::shared_ptr<JsonValue>& genJson)
    {
        if (!genJson || !genJson->isObject()) return;

        for (const auto& [param, typeVal] : genJson->asObject())
        {
            if (typeVal && typeVal->isString())
                instance->setGenericTypeBinding(param, typeVal->asString());
        }
    }

    std::string JsonDeserializer::resolveFieldType(
        const std::shared_ptr<runtimeTypes::klass::FieldDefinition>& field,
        const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& owner,
        const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
        const std::shared_ptr<runtimeTypes::klass::ObjectInstance>& instance)
    {
        std::string type = resolveFieldTypeFromDef(field);
        if (!owner->isGeneric()) return type;

        // `T` or `T[]`: the parameter, then its brackets.
        std::string brackets;
        while (::types::TypeConversionUtils::hasArraySuffix(type))
        {
            type.resize(type.size() - 2);
            brackets += "[]";
        }
        // MYT-661: an ancestor's parameter is named by the extends clauses
        // first (`QH extends Holder<Q>`), then by the instance's bindings.
        if (owner != classDef) type = boundByExtendsClauses(*classDef, *owner, type);
        const std::string bound = ::types::TypeConversionUtils::stripNullable(instance->resolveGenericType(type));
        // Nothing binds the parameter: the elements are read as an Object[]'s.
        const auto& parameters = owner->getGenericParameters();
        const bool unbound = std::any_of(parameters.begin(), parameters.end(),
                                         [&](const auto& parameter) { return parameter.name == bound; });
        if (unbound && !brackets.empty()) return OBJECT_TYPE + brackets;
        return bound + brackets;
    }

    value::Value JsonDeserializer::convertToFieldType(
        const std::shared_ptr<JsonValue>& json,
        const std::string& targetType,
        const std::string& context)
    {
        if (targetType.ends_with('?'))  // a type argument: `Num?`
        {
            if (!json || json->isNull()) return nullptr;
            return convertToFieldType(json, targetType.substr(0, targetType.size() - 1), context);
        }

        const PrimitiveTypeTag primitive = primitiveTagOf(targetType);
        if (!json || json->isNull())
        {
            if (primitive != PrimitiveTypeTag::NONE) throwTypeMismatch(json, targetType, context);
            return nullptr;
        }
        if (primitive != PrimitiveTypeTag::NONE)
        {
            if (auto scalar = scalarAs(*json, primitive)) return *scalar;
            throwTypeMismatch(json, targetType, context);
        }
        // MYT-662: a plain 5 for an Int (as an assignment boxes it), next to
        // the {"__type": "Int", ...} the serializer writes.
        if (auto scalar = scalarAs(*json, value::classNameToPrimitiveTag(targetType)))
        {
            if (auto box = reflection::ReflectedValues::boxed(*scalar, environment)) return *box;
        }

        // Array types (e.g., "int[]", "Person[]").
        if (targetType.ends_with("[]"))
        {
            if (json->isArray())
                return deserializeArray(json, targetType.substr(0, targetType.size() - 2), context);
            throwTypeMismatch(json, targetType, context);
        }

        // Object type: try to deserialize as class.
        if (json->isObject())
        {
            if (json->hasProperty("__type"))
                return deserializeObject(json, context);
            return deserializeObjectAs(json, targetType, context);
        }

        throwTypeMismatch(json, targetType, context);
    }

    std::string JsonDeserializer::resolveFieldTypeFromDef(
        const std::shared_ptr<runtimeTypes::klass::FieldDefinition>& field)
    {
        auto uType = field->getUnifiedType();
        if (uType)
            return spellingOf(*uType);
        return valueTypeToString(field->getType());
    }

    std::string JsonDeserializer::valueTypeToString(value::ValueType type)
    {
        switch (type)
        {
            case value::ValueType::INT:    return "int";
            case value::ValueType::FLOAT:  return "float";
            case value::ValueType::BOOL:   return "bool";
            case value::ValueType::STRING: return "string";
            case value::ValueType::OBJECT: return "Object";
            case value::ValueType::ARRAY:  return "Object[]";
            default: return "Object";
        }
    }

    std::string JsonDeserializer::describe(const JsonValue& json)
    {
        switch (json.getType())
        {
            case JsonType::NULL_VALUE: return "null";
            case JsonType::BOOLEAN:    return "bool";
            case JsonType::INTEGER:    return "int";
            case JsonType::FLOAT:
            {
                // The number says why it is no int: 3.7, 1e+30.
                std::ostringstream number;
                number << "float " << std::setprecision(15) << json.asFloat();
                return number.str();
            }
            case JsonType::STRING:     return "string";
            case JsonType::ARRAY:      return "array";
            case JsonType::OBJECT:     return "object";
            default: return "unknown";
        }
    }

    void JsonDeserializer::throwTypeMismatch(
        const std::shared_ptr<JsonValue>& json,
        const std::string& targetType,
        const std::string& context)
    {
        std::string message = "JSON deserialization type mismatch";
        if (!context.empty())
            message += " for " + context;
        message += ": expected " + targetType + ", got ";
        message += json ? describe(*json) : "null";
        throw errors::RuntimeException(message);
    }

    JsonDeserializer::DepthGuard::DepthGuard(JsonDeserializer& d) : deserializer(d)
    {
        if (deserializer.currentDepth >= MAX_DEPTH)
        {
            throw errors::RuntimeException(
                "Maximum deserialization depth (" + std::to_string(MAX_DEPTH)
                + ") exceeded.");
        }
        deserializer.currentDepth++;
    }

    JsonDeserializer::DepthGuard::~DepthGuard()
    {
        deserializer.currentDepth--;
    }
}
