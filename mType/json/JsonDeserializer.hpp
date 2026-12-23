#pragma once
#include "JsonValue.hpp"
#include <cstdint>
#include "../value/ValueType.hpp"
#include "../environment/Environment.hpp"
#include <memory>
#include <span>
#include <string>

namespace vm::runtime { class VirtualMachine; }

namespace json
{
    class JsonDeserializer
    {
    public:
        // `vm` runs the script methods that fill a HashMap or a HashSet.
        JsonDeserializer(std::shared_ptr<environment::Environment> env, vm::runtime::VirtualMachine* vm);

        value::Value deserialize(const std::string& jsonString);
        value::Value deserializeAs(const std::string& jsonString,
                                    const std::string& className);

    private:
        std::shared_ptr<environment::Environment> environment;
        vm::runtime::VirtualMachine* virtualMachine;
        int currentDepth = 0;
        static constexpr int MAX_DEPTH = 64;

        value::Value fromJsonValue(const std::shared_ptr<JsonValue>& json);

        value::Value deserializeObject(const std::shared_ptr<JsonValue>& json);
        value::Value deserializeObjectAs(const std::shared_ptr<JsonValue>& json,
                                          const std::string& className);

        value::Value deserializeArray(const std::shared_ptr<JsonValue>& json,
                                       const std::string& elementType = "",
                                       const std::string& context = "");

        void populateInstanceFields(
            std::shared_ptr<runtimeTypes::klass::ObjectInstance>& instance,
            const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
            const std::shared_ptr<JsonValue>& json);

        void populateStaticFields(
            const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
            const std::shared_ptr<JsonValue>& staticJson);

        void applyGenericBindings(
            std::shared_ptr<runtimeTypes::klass::ObjectInstance>& instance,
            const std::shared_ptr<JsonValue>& json);

        // The type `field`, which `owner` (`classDef` or an ancestor)
        // declares, has in `instance`: its type parameters replaced.
        std::string resolveFieldType(
            const std::shared_ptr<runtimeTypes::klass::FieldDefinition>& field,
            const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& owner,
            const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
            const std::shared_ptr<runtimeTypes::klass::ObjectInstance>& instance);

        value::Value convertToFieldType(
            const std::shared_ptr<JsonValue>& json,
            const std::string& targetType,
            const std::string& context = "");

        std::string resolveFieldTypeFromDef(
            const std::shared_ptr<runtimeTypes::klass::FieldDefinition>& field);
        static std::string valueTypeToString(value::ValueType type);
        static std::string jsonTypeToString(JsonType type);
        [[noreturn]] static void throwTypeMismatch(
            const std::shared_ptr<JsonValue>& json,
            const std::string& targetType,
            const std::string& context);

        // Collection deserialization
        value::Value deserializeCollection(const std::shared_ptr<JsonValue>& json,
                                            const std::string& className);
        value::Value deserializeListCollection(const std::shared_ptr<JsonValue>& json,
                                                const std::string& className);
        value::Value deserializeLinkedListCollection(const std::shared_ptr<JsonValue>& json);
        value::Value deserializeHashMapCollection(const std::shared_ptr<JsonValue>& json);
        value::Value deserializeHashSetCollection(const std::shared_ptr<JsonValue>& json);
        std::shared_ptr<runtimeTypes::klass::ObjectInstance> newHashCollection(
            const std::shared_ptr<JsonValue>& json, const std::string& className, int64_t capacity);
        void callCollection(const std::shared_ptr<runtimeTypes::klass::ObjectInstance>& collection,
                            const char* method, std::span<const value::Value> args);
        // An element of a collection whose type argument is `type` ("" when
        // the JSON names none).
        value::Value elementOf(const std::shared_ptr<JsonValue>& json, const std::string& type);

        struct DepthGuard
        {
            JsonDeserializer& deserializer;
            explicit DepthGuard(JsonDeserializer& d);
            ~DepthGuard();
        };
    };
}
