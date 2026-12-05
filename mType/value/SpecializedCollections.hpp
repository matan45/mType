#pragma once

#include "PrimitiveTypeTag.hpp"
#include "ValueType.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace environment
{
    class Environment;
}

namespace runtimeTypes::klass
{
    class ClassDefinition;
}

namespace value
{
    class NativeArray;

    inline constexpr size_t kMaxShapeFields = 4;

    struct ShapeFieldDescriptor
    {
        size_t fieldIndex = 0;
        ValueType type = ValueType::INT;
    };

    struct ShapeDescriptor
    {
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef;
        std::vector<ShapeFieldDescriptor> fields;
        bool empty() const noexcept { return fields.empty(); }
    };

    class SpecializedCollectionStorage
    {
    public:
        enum class Kind : uint8_t
        {
            MAP,
            SET
        };

        enum class Mode : uint8_t
        {
            PRIMITIVE,
            SHAPE
        };

        struct Key
        {
            PrimitiveTypeTag tag = PrimitiveTypeTag::NONE;
            int64_t intValue = 0;
            double floatValue = 0.0;
            bool boolValue = false;
            std::string stringValue;
            std::array<int64_t, kMaxShapeFields> shapeInts{};
            uint8_t shapeFieldCount = 0;
        };

        SpecializedCollectionStorage(Kind kind, PrimitiveTypeTag keyTag, size_t initialCapacity = 32);
        SpecializedCollectionStorage(Kind kind, ShapeDescriptor shape, size_t initialCapacity = 32);

        Kind getKind() const noexcept { return kind_; }
        Mode getMode() const noexcept { return mode_; }
        PrimitiveTypeTag getKeyTag() const noexcept { return keyTag_; }
        const ShapeDescriptor& getShape() const noexcept { return shape_; }
        size_t size() const noexcept { return count_; }
        bool empty() const noexcept { return count_ == 0; }
        void clear();

        bool put(const Value& keyValue, const Value& value, Value& oldValue);
        bool get(const Value& keyValue, Value& out) const;
        bool containsKey(const Value& keyValue) const;
        bool remove(const Value& keyValue);

        bool add(const Value& item);
        bool contains(const Value& item) const;

        std::shared_ptr<NativeArray> materializeKeys(environment::Environment* env) const;
        std::shared_ptr<NativeArray> materializeValues() const;

        void visitReferences(const std::function<void(void*)>& callback) const;
        void visitReferenceValues(const std::function<void(const Value&)>& callback) const;

        // MYT-570: the one intercept list, read from
        // constants::stdlib::{hashMap,hashSet}::NATIVE_STORE_METHODS. Used by
        // the interpreter, the JIT helpers and the JIT call-site gate alike.
        static bool isInterceptedMethod(Kind kind, std::string_view methodName, size_t argCount) noexcept;
        bool isSpecializedMethod(const std::string& methodName, size_t argCount) const;

        // MYT-571: the store answers a call only when its key argument is not
        // null. Every intercepted method with an argument takes the key or
        // element first (put/get/containsKey/remove, add/contains/remove), so a
        // null first argument is declined and the HashMap.mt / HashSet.mt body
        // runs instead and throws IllegalArgumentException, as it does for a
        // map or set without a store.
        static bool acceptsArguments(const Value* firstArg) noexcept
        {
            return firstArg == nullptr || firstArg->tag() != ValueType::NULL_TYPE;
        }

        // MYT-570: run an intercepted call (`args` excludes the receiver).
        // Shared by every dispatch path, so they cannot drift apart. Returns
        // false, leaving `out` untouched, when the method is not intercepted
        // or its key argument is null (MYT-571).
        bool invoke(std::string_view methodName, std::span<const Value> args,
                    environment::Environment* env, Value& out);

        // invoke() without the intercept-list check, for a caller that has
        // already made it (the interpreter checks before popping the args).
        bool invokeIntercepted(std::string_view methodName, std::span<const Value> args,
                               environment::Environment* env, Value& out);

        static bool isSpecializableKeyTag(PrimitiveTypeTag tag) noexcept;

        // Phase 1 (MYT-273 follow-up): user value-class shape specialization.
        // Eligibility mirrors MYT-274 synthesis gate so storage's Horner-31
        // hash and field-wise compare are semantically equivalent to the
        // synthesized user-visible equals/hashCode.
        static bool isSpecializableShape(const runtimeTypes::klass::ClassDefinition* classDef);
        static ShapeDescriptor buildShapeDescriptor(
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef);

    private:
        struct Entry
        {
            bool occupied = false;
            Key key;
            Value value;
        };

        Kind kind_;
        Mode mode_ = Mode::PRIMITIVE;
        PrimitiveTypeTag keyTag_;
        ShapeDescriptor shape_;
        std::vector<Entry> entries_;
        size_t count_ = 0;

        bool extractKey(const Value& value, Key& out) const;
        bool extractPrimitiveKey(const Value& value, Key& out) const;
        bool extractShapeKey(const Value& value, Key& out) const;
        bool findSlot(const Key& key, size_t& slot, bool& found) const;
        void growAfterInsert();
        void insertKnownNew(Key key, Value value);
        void resize(size_t newCapacity);
        void eraseSlot(size_t slot);
        int64_t rawHash(const Key& key) const;
        bool keysEqual(const Key& a, const Key& b) const;
        Value boxKey(const Key& key, environment::Environment* env) const;
        Value boxPrimitiveKey(const Key& key, environment::Environment* env) const;
        Value boxShapeKey(const Key& key) const;

        bool invokeShared(std::string_view methodName, Value& out);
        bool invokeMap(std::string_view methodName, std::span<const Value> args,
                       environment::Environment* env, Value& out);
        bool invokeSet(std::string_view methodName, std::span<const Value> args,
                       environment::Environment* env, Value& out);
    };
}
