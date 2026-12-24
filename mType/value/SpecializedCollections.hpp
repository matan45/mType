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

        // A key a call passes, read once.
        struct Key
        {
            Value primitive;  // PRIMITIVE: the int, float, bool or string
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
        size_t capacity() const noexcept { return entries_.size(); }
        void clear();

        std::shared_ptr<NativeArray> materializeKeys(environment::Environment* env) const;
        std::shared_ptr<NativeArray> materializeValues() const;

        // The entries as HashMap.mt / HashSet.mt lay them out: the same slots
        // of arrays of capacity() elements (`values` is null for a set).
        void writeSlots(environment::Environment* env, NativeArray& keys, NativeArray* values,
                        NativeArray& hashes) const;

        void visitReferences(const std::function<void(void*)>& callback) const;
        void visitReferenceValues(const std::function<void(const Value&)>& callback) const;

        // MYT-570: the one intercept list, read from
        // constants::stdlib::{hashMap,hashSet}::NATIVE_STORE_METHODS. Used by
        // the interpreter, the JIT helpers and the JIT call-site gate alike.
        static bool isInterceptedMethod(Kind kind, std::string_view methodName, size_t argCount) noexcept;
        bool isSpecializedMethod(const std::string& methodName, size_t argCount) const;

        enum class CallOutcome : uint8_t
        {
            HANDLED,
            // A null key (MYT-571): the script's method runs and throws
            // IllegalArgumentException, as it does without a store.
            NULL_KEY,
            // A key the store cannot hold, such as an object of a subclass of
            // the key class: the script's method must run, on all entries.
            FOREIGN_KEY
        };

        // Runs an intercepted method (`args` excludes the receiver); only a
        // HANDLED call writes `out`. Callers go through NativeStoreCall,
        // which acts on the other outcomes.
        CallOutcome invokeIntercepted(std::string_view methodName, std::span<const Value> args,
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
            // PRIMITIVE: the int, float, bool or string. SHAPE: the key object
            // itself, which the collection hands out again: a copy would lose
            // the object's identity and later writes. Void in a free slot.
            Value key;
            int64_t hash = 0;  // key.hashCode() when it was inserted
            Value value;

            bool occupied() const noexcept { return key.tag() != ValueType::VOID; }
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
        // The first argument of every intercepted method is the key.
        Value put(const Key& key, const Value& keyValue, const Value& value);
        Value get(const Key& key) const;
        bool contains(const Key& key) const;
        bool add(const Key& key, const Value& item);
        bool remove(const Key& key);

        // The key's slot, or the free slot a new entry for it goes to.
        size_t findSlot(const Key& key, int64_t hash, bool& found) const;
        void occupy(size_t slot, const Key& key, int64_t hash, const Value& keyValue);
        void growAfterInsert();
        void reinsert(Entry entry);
        void resize(size_t newCapacity);
        void eraseSlot(size_t slot);
        int64_t rawHash(const Key& key) const;
        bool holdsKey(const Entry& entry, const Key& key) const;
        Value keyOf(const Entry& entry, environment::Environment* env) const;
        Value boxPrimitiveKey(const Value& key, environment::Environment* env) const;
        Value boxShapeKey(const Key& key) const;

        bool invokeShared(std::string_view methodName, Value& out);
        bool invokeMap(std::string_view methodName, Key& key, std::span<const Value> args,
                       environment::Environment* env, Value& out);
        bool invokeSet(std::string_view methodName, Key& key, std::span<const Value> args,
                       environment::Environment* env, Value& out);
    };
}
