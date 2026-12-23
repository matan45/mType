#include "SpecializedCollections.hpp"
#include "ValueShim.hpp"
#include "HashUtils.hpp"
#include "ValueObject.hpp"
#include "../gc/WriteBarrier.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../value/ObjectInstance.hpp"
#include <cmath>
#include <functional>
// Key extraction, boxing, and materialization live in
// SpecializedCollectionsBoxing.cpp, and method dispatch (the intercept list)
// in SpecializedCollectionsDispatch.cpp, to keep this file focused on the
// storage core (probe/insert/erase/resize, hash, equality).

namespace value
{
    namespace
    {
        size_t normalizeCapacity(size_t requested)
        {
            size_t cap = 4;
            while (cap < requested) cap <<= 1;
            return cap;
        }
    }

    SpecializedCollectionStorage::SpecializedCollectionStorage(
        Kind kind,
        PrimitiveTypeTag keyTag,
        size_t initialCapacity)
        : kind_(kind),
          mode_(Mode::PRIMITIVE),
          keyTag_(keyTag),
          entries_(normalizeCapacity(initialCapacity))
    {
    }

    SpecializedCollectionStorage::SpecializedCollectionStorage(
        Kind kind,
        ShapeDescriptor shape,
        size_t initialCapacity)
        : kind_(kind),
          mode_(Mode::SHAPE),
          keyTag_(PrimitiveTypeTag::NONE),
          shape_(std::move(shape)),
          entries_(normalizeCapacity(initialCapacity))
    {
    }

    bool SpecializedCollectionStorage::isSpecializableKeyTag(PrimitiveTypeTag tag) noexcept
    {
        return tag == PrimitiveTypeTag::INT ||
               tag == PrimitiveTypeTag::FLOAT ||
               tag == PrimitiveTypeTag::BOOL ||
               tag == PrimitiveTypeTag::STRING;
    }

    bool SpecializedCollectionStorage::isSpecializableShape(
        const runtimeTypes::klass::ClassDefinition* classDef)
    {
        if (!classDef) return false;
        if (classDef->isAbstract() || classDef->isValueClass() || classDef->isGeneric()) return false;
        // Phase 1: no in-program parent. MYT-274's STRUCT_*_INT fast emit
        // takes the same gate; storage and synth methods stay in lockstep.
        if (classDef->hasParentClass())
        {
            const std::string& parentName = classDef->getParentClassName();
            if (!parentName.empty() && parentName != "Object") return false;
        }

        const auto& fields = classDef->getInstanceFields();
        if (fields.empty()) return false;
        size_t intFieldCount = 0;
        for (const auto& [name, fieldDef] : fields)
        {
            if (!fieldDef || fieldDef->isStatic()) continue;
            if (fieldDef->getType() != ValueType::INT) return false;
            ++intFieldCount;
        }
        if (intFieldCount == 0) return false;
        if (intFieldCount > kMaxShapeFields) return false;

        // Require synth-only equals/hashCode. findInstanceMethod walks user
        // methods first, falling through to synthetic; if we find a non-
        // synthetic match, the user overrode the contract and the storage's
        // field-wise compare would silently disagree.
        auto eq = classDef->findInstanceMethod("equals", 1);
        auto hc = classDef->findInstanceMethod("hashCode", 0);
        if (!eq || !hc) return false;
        if (!eq->isSynthetic() || !hc->isSynthetic()) return false;
        return true;
    }

    ShapeDescriptor SpecializedCollectionStorage::buildShapeDescriptor(
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef)
    {
        ShapeDescriptor desc;
        if (!isSpecializableShape(classDef.get())) return desc;

        // Slot indices 0..n-1 in declaration order match
        // ClassRegistrar's fieldIndexMap and the slots emitted by the
        // STRUCT_HASH_INT / STRUCT_EQ_INT fast-body path
        // (MethodCompilerHelper::tryEmitStructuralFastBody).
        const size_t n = classDef->getIndexedFieldCount();
        desc.fields.reserve(n);
        for (size_t i = 0; i < n && i < kMaxShapeFields; ++i)
        {
            ShapeFieldDescriptor f;
            f.fieldIndex = i;
            f.type = ValueType::INT;
            desc.fields.push_back(f);
        }
        desc.classDef = std::move(classDef);
        return desc;
    }

    int64_t SpecializedCollectionStorage::rawHash(const Key& key) const
    {
        if (mode_ == Mode::SHAPE)
        {
            // Horner-31, h0 = 1: the generated hashCode(), wrapping as
            // jit_struct_hash_int does. Unmasked, since writeSlots() hands
            // the hash to the script, which compares it with key.hashCode().
            uint64_t h = 1;
            for (uint8_t i = 0; i < key.shapeFieldCount; ++i)
            {
                h = h * 31 + static_cast<uint64_t>(key.shapeInts[i]);
            }
            return static_cast<int64_t>(h);
        }
        switch (key.tag)
        {
        case PrimitiveTypeTag::INT:
            return ::value::hashutils::intHash(key.intValue);
        case PrimitiveTypeTag::FLOAT:
            return ::value::hashutils::floatHash(key.floatValue);
        case PrimitiveTypeTag::BOOL:
            return ::value::hashutils::boolHash(key.boolValue);
        case PrimitiveTypeTag::STRING:
            return ::value::hashutils::stringHash(key.stringValue);
        default:
            return 0;
        }
    }

    bool SpecializedCollectionStorage::holdsKey(const Entry& entry, const Key& key) const
    {
        if (mode_ == Mode::SHAPE)
        {
            // The object's fields as they are now, as its generated equals()
            // reads them: a key changed after put() is no longer found.
            Key current;
            return extractShapeKey(entry.original, current) && current.shapeInts == key.shapeInts;
        }
        switch (keyTag_)
        {
        case PrimitiveTypeTag::INT:
            return entry.key.intValue == key.intValue;
        case PrimitiveTypeTag::FLOAT:
            // MYT-621: -0.0 and 0.0 are two keys, as in HashMap.mt, which
            // compares the stored hash (of the bit pattern) before equals.
            return entry.key.floatValue == key.floatValue &&
                   std::signbit(entry.key.floatValue) == std::signbit(key.floatValue);
        case PrimitiveTypeTag::BOOL:
            return entry.key.boolValue == key.boolValue;
        case PrimitiveTypeTag::STRING:
            return entry.key.stringValue == key.stringValue;
        default:
            return false;
        }
    }

    size_t SpecializedCollectionStorage::findSlot(const Key& key, int64_t hash, bool& found) const
    {
        // Always ends: growAfterInsert() keeps a quarter of the slots free.
        const size_t mask = entries_.size() - 1;
        size_t slot = static_cast<size_t>(hash) & mask;
        while (entries_[slot].occupied)
        {
            if (entries_[slot].hash == hash && holdsKey(entries_[slot], key))
            {
                found = true;
                return slot;
            }
            slot = (slot + 1) & mask;
        }
        found = false;
        return slot;
    }

    void SpecializedCollectionStorage::clear()
    {
        for (auto& entry : entries_)
        {
            entry = Entry{};
        }
        count_ = 0;
    }

    // Places an entry that is not in the table.
    void SpecializedCollectionStorage::reinsert(Entry entry)
    {
        const size_t mask = entries_.size() - 1;
        size_t slot = static_cast<size_t>(entry.hash) & mask;
        while (entries_[slot].occupied) slot = (slot + 1) & mask;
        entries_[slot] = std::move(entry);
    }

    void SpecializedCollectionStorage::resize(size_t newCapacity)
    {
        auto oldEntries = std::move(entries_);
        entries_.clear();
        entries_.resize(normalizeCapacity(newCapacity));
        for (auto& entry : oldEntries)
        {
            if (entry.occupied) reinsert(std::move(entry));
        }
    }

    void SpecializedCollectionStorage::eraseSlot(size_t slot)
    {
        const size_t mask = entries_.size() - 1;
        entries_[slot] = Entry{};
        --count_;

        size_t probe = (slot + 1) & mask;
        while (entries_[probe].occupied)
        {
            Entry moved = std::move(entries_[probe]);
            entries_[probe] = Entry{};
            reinsert(std::move(moved));
            probe = (probe + 1) & mask;
        }
    }

    void SpecializedCollectionStorage::occupy(size_t slot, Key key, int64_t hash, const Value& keyValue)
    {
        Entry& entry = entries_[slot];
        if (mode_ == Mode::SHAPE)
        {
            // A stack object dies with its frame; an equal heap copy stays.
            entry.original = keyValue.tag() == ValueType::STACK_OBJECT ? boxShapeKey(key) : keyValue;
        }
        entry.occupied = true;
        entry.key = std::move(key);
        entry.hash = hash;
        ++count_;
    }

    Value SpecializedCollectionStorage::put(Key key, const Value& keyValue, const Value& value)
    {
        const int64_t hash = rawHash(key);
        bool found = false;
        const size_t slot = findSlot(key, hash, found);
        if (found)
        {
            Value oldValue = std::move(entries_[slot].value);
            entries_[slot].value = value;
            return oldValue;
        }
        occupy(slot, std::move(key), hash, keyValue);
        entries_[slot].value = value;
        growAfterInsert();
        return nullptr;
    }

    // MYT-621: grows as HashMap.mt / HashSet.mt do: after inserting a new key
    // that takes the table past 3/4 full. It used to grow before the lookup,
    // so an update or a duplicate add at 3/4 full resized too, and the
    // iteration order of the two implementations drifted apart. The table is
    // never full when a key is looked up: an insert that reaches 3/4 doubles it.
    void SpecializedCollectionStorage::growAfterInsert()
    {
        if (count_ > entries_.size() * 3 / 4)
        {
            resize(entries_.size() * 2);
        }
    }

    Value SpecializedCollectionStorage::get(const Key& key) const
    {
        bool found = false;
        const size_t slot = findSlot(key, rawHash(key), found);
        return found ? entries_[slot].value : Value(nullptr);
    }

    bool SpecializedCollectionStorage::contains(const Key& key) const
    {
        bool found = false;
        findSlot(key, rawHash(key), found);
        return found;
    }

    bool SpecializedCollectionStorage::remove(const Key& key)
    {
        bool found = false;
        const size_t slot = findSlot(key, rawHash(key), found);
        if (found) eraseSlot(slot);
        return found;
    }

    bool SpecializedCollectionStorage::add(Key key, const Value& item)
    {
        const int64_t hash = rawHash(key);
        bool found = false;
        const size_t slot = findSlot(key, hash, found);
        if (found) return false;
        occupy(slot, std::move(key), hash, item);
        growAfterInsert();
        return true;
    }

    // The primitive keys hold no reference (`original` is void there).
    void SpecializedCollectionStorage::visitReferenceValues(const std::function<void(const Value&)>& callback) const
    {
        for (const auto& entry : entries_)
        {
            if (!entry.occupied) continue;
            if (mode_ == Mode::SHAPE) callback(entry.original);
            if (kind_ == Kind::MAP) callback(entry.value);
        }
    }

    void SpecializedCollectionStorage::visitReferences(const std::function<void(void*)>& callback) const
    {
        visitReferenceValues([&callback](const Value& held)
        {
            if (void* ptr = gc::extractPointer(held)) callback(ptr);
        });
    }
}
