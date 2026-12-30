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

        // What reading a field needs to know of its class, worked out once per
        // class and call: an array of a thousand objects asks a thousand times.
        struct FieldPlan
        {
            std::shared_ptr<runtimeTypes::klass::FieldDefinition> definition;
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> owner;
            const std::string* name;
            std::string context;  // names the field in an error
            std::string type;     // as declared; an object of a generic owner resolves it
            size_t slot;
            bool nearest;         // no subclass declares the name again
        };
        struct ClassPlan
        {
            const runtimeTypes::klass::ClassDefinition* classDef;
            std::vector<FieldPlan> fields;
        };
        std::vector<std::unique_ptr<ClassPlan>> classPlans;
        const std::vector<FieldPlan>& planFor(const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef);
        static constexpr int MAX_DEPTH = 64;

        value::Value fromJsonValue(const std::shared_ptr<JsonValue>& json);

        value::Value deserializeObject(const std::shared_ptr<JsonValue>& json,
                                        const std::string& declaredType = "",
                                        const std::string& context = "");
        // An object of the class `typeName` names. `declaredType` is the type
        // of the place it is read for ("Box<Item>"), `context` names that place.
        value::Value deserializeObjectAs(const std::shared_ptr<JsonValue>& json,
                                          const std::string& typeName,
                                          const std::string& declaredType,
                                          const std::string& context = "");

        // An array of `elementType` ("int", "Item", "int[]"; "Object" when it
        // is not known).
        value::Value deserializeArray(const std::shared_ptr<JsonValue>& json,
                                       const std::string& elementType,
                                       const std::string& context);

        void populateInstanceFields(
            std::shared_ptr<runtimeTypes::klass::ObjectInstance>& instance,
            const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
            const std::shared_ptr<JsonValue>& json);

        void populateStaticFields(
            const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
            const std::shared_ptr<JsonValue>& staticJson);

        // Sets `instance`'s type arguments: the ones "__generics" lists, else
        // those of `declaredType`, seen through the extends and implements
        // clauses (an ArrayList read for a List<Item> has T = Item).
        void bindTypeArguments(
            const std::shared_ptr<runtimeTypes::klass::ObjectInstance>& instance,
            const std::shared_ptr<JsonValue>& json,
            const std::string& declaredType);

        // `type`, declared for a field of the generic class `owner`
        // (`classDef` or an ancestor), as `instance` has it: the type
        // parameters replaced.
        std::string resolveFieldType(
            const std::string& type,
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
        static std::string describe(const JsonValue& json);
        // MYT-662: throws unless an object of the class `typeName` (its
        // "__type") can be stored where `targetType` is declared.
        void requireFits(const std::string& typeName, const std::string& targetType, const std::string& context) const;
        [[noreturn]] static void throwTypeMismatch(
            const std::string& found, const std::string& targetType, const std::string& context);
        [[noreturn]] static void throwTypeMismatch(
            const std::shared_ptr<JsonValue>& json,
            const std::string& targetType,
            const std::string& context);

        // The string or the array under `key`; an error naming the key when
        // it is something else.
        static const std::string& stringAt(const JsonValue& json, const std::string& key, const std::string& context);
        static const JsonValue::JsonArray& arrayAt(const JsonValue& json, const std::string& key,
                                                   const std::string& context);
        // An entry of a map: an object that has a key.
        static const JsonValue& entryAt(const JsonValue::JsonArray& entries, size_t index, const std::string& context);
        static std::string placeOf(const std::string& key, const std::string& context);

        // Collection deserialization. `context` names the field that holds
        // the collection, for the error of an element.
        value::Value deserializeCollection(const std::shared_ptr<JsonValue>& json,
                                            const std::string& className,
                                            const std::string& declaredType,
                                            const std::string& context);
        value::Value deserializeListCollection(const std::shared_ptr<JsonValue>& json,
                                                const std::string& className,
                                                const std::string& declaredType,
                                                const std::string& context);
        value::Value deserializeLinkedListCollection(const std::shared_ptr<JsonValue>& json,
                                                      const std::string& declaredType,
                                                      const std::string& context);
        value::Value deserializeHashMapCollection(const std::shared_ptr<JsonValue>& json,
                                                   const std::string& declaredType,
                                                   const std::string& context);
        value::Value deserializeHashSetCollection(const std::shared_ptr<JsonValue>& json,
                                                   const std::string& declaredType,
                                                   const std::string& context);
        // An element of a collection whose type argument is `type` (empty
        // when it is not known: read as the JSON types it).
        value::Value elementOf(const std::shared_ptr<JsonValue>& json, const std::string& type,
                                const std::string& context);
        std::shared_ptr<runtimeTypes::klass::ObjectInstance> newHashCollection(
            const std::shared_ptr<JsonValue>& json, const std::string& className,
            const std::string& declaredType, int64_t capacity);
        void callCollection(const std::shared_ptr<runtimeTypes::klass::ObjectInstance>& collection,
                            const char* method, std::span<const value::Value> args);

        struct DepthGuard
        {
            JsonDeserializer& deserializer;
            explicit DepthGuard(JsonDeserializer& d);
            ~DepthGuard();
        };
    };
}
