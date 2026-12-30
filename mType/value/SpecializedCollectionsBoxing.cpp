#include "SpecializedCollections.hpp"
#include <cstddef>
#include <cstdint>
#include "BoolCache.hpp"
#include "FloatCache.hpp"
#include "IntegerCache.hpp"
#include "NativeArray.hpp"
#include "StringCache.hpp"
#include "StringValue.hpp"
#include "ValueObject.hpp"
#include "ValueShim.hpp"
#include "../environment/Environment.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../value/ObjectInstance.hpp"

namespace value
{
    namespace
    {
        const char* boxClassName(PrimitiveTypeTag tag)
        {
            switch (tag)
            {
            case PrimitiveTypeTag::INT: return "Int";
            case PrimitiveTypeTag::FLOAT: return "Float";
            case PrimitiveTypeTag::BOOL: return "Bool";
            case PrimitiveTypeTag::STRING: return "String";
            default: return nullptr;
            }
        }

        std::shared_ptr<runtimeTypes::klass::ObjectInstance> cachedBox(
            PrimitiveTypeTag tag, const Value& key,
            const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef)
        {
            switch (tag)
            {
            case PrimitiveTypeTag::INT: return IntegerCache::getInt(asInt(key), classDef);
            case PrimitiveTypeTag::FLOAT: return FloatCache::getFloat(asFloat(key), classDef);
            case PrimitiveTypeTag::BOOL: return BoolCache::getBool(asBool(key), classDef);
            case PrimitiveTypeTag::STRING: return StringCache::getString(std::string(asStringView(key)), classDef);
            default: return nullptr;
            }
        }
    }

    bool SpecializedCollectionStorage::extractKey(const Value& value, Key& out) const
    {
        out = Key{};
        if (mode_ == Mode::SHAPE) return extractShapeKey(value, out);
        return extractPrimitiveKey(value, out);
    }

    bool SpecializedCollectionStorage::extractPrimitiveKey(const Value& value, Key& out) const
    {
        out.primitive = value;
        if (isValueObject(value))
        {
            const auto& obj = asValueObject(value);
            if (!obj || obj->getPrimitiveTag() != keyTag_) return false;
            out.primitive = obj->getFieldByIndex(0);
        }
        else if (isAnyObject(value))
        {
            auto* obj = asObjectInstanceRaw(value);
            if (!obj || obj->getPrimitiveTag() != keyTag_) return false;
            out.primitive = obj->getFieldByIndex(0);
        }

        switch (keyTag_)
        {
        case PrimitiveTypeTag::INT: return isInt(out.primitive);
        case PrimitiveTypeTag::FLOAT: return isFloat(out.primitive);
        case PrimitiveTypeTag::BOOL: return isBool(out.primitive);
        // MYT-317: all three string forms.
        case PrimitiveTypeTag::STRING: return isAnyString(out.primitive);
        default:
            return false;
        }
    }

    bool SpecializedCollectionStorage::extractShapeKey(const Value& value, Key& out) const
    {
        if (shape_.empty()) return false;
        if (!isAnyObject(value)) return false;
        auto* obj = asObjectInstanceRaw(value);
        if (!obj) return false;
        if (obj->getClassDefinitionRaw() != shape_.classDef.get()) return false;
        if (!obj->hasFieldVector()) return false;

        const size_t n = shape_.fields.size();
        out.shapeFieldCount = static_cast<uint8_t>(n);
        for (size_t i = 0; i < n; ++i)
        {
            const Value& fv = obj->getFieldByIndex(shape_.fields[i].fieldIndex);
            if (!isInt(fv)) return false;
            out.shapeInts[i] = asInt(fv);
        }
        return true;
    }

    Value SpecializedCollectionStorage::keyOf(const Entry& entry, environment::Environment* env) const
    {
        return mode_ == Mode::SHAPE ? entry.key : boxPrimitiveKey(entry.key, env);
    }

    Value SpecializedCollectionStorage::boxPrimitiveKey(const Value& key, environment::Environment* env) const
    {
        if (!env) return key;
        const char* className = boxClassName(keyTag_);
        auto classDef = className ? env->findClass(className) : nullptr;
        if (!classDef) return nullptr;
        if (auto cached = cachedBox(keyTag_, key, classDef)) return cached;

        auto boxed = std::make_shared<ValueObject>(classDef);
        boxed->setFieldByIndex(0, key);
        return boxed;
    }

    Value SpecializedCollectionStorage::boxShapeKey(const Key& key) const
    {
        if (!shape_.classDef) return nullptr;
        auto inst = std::make_shared<runtimeTypes::klass::ObjectInstance>(shape_.classDef);
        inst->ensureFieldVector();
        for (uint8_t i = 0; i < key.shapeFieldCount; ++i)
        {
            inst->setFieldByIndex(shape_.fields[i].fieldIndex,
                                  static_cast<int64_t>(key.shapeInts[i]));
        }
        inst->registerWithGC();
        return Value(inst);
    }

    std::shared_ptr<NativeArray> SpecializedCollectionStorage::materializeKeys(environment::Environment* env) const
    {
        auto array = std::make_shared<NativeArray>(count_);
        size_t index = 0;
        for (const auto& entry : entries_)
        {
            if (!entry.occupied()) continue;
            array->set(index++, keyOf(entry, env));
        }
        return array;
    }

    std::shared_ptr<NativeArray> SpecializedCollectionStorage::materializeValues() const
    {
        auto array = std::make_shared<NativeArray>(count_);
        size_t index = 0;
        for (const auto& entry : entries_)
        {
            if (!entry.occupied()) continue;
            array->set(index++, entry.value);
        }
        return array;
    }

    void SpecializedCollectionStorage::writeSlots(environment::Environment* env, NativeArray& keys,
                                                  NativeArray* values, NativeArray& hashes) const
    {
        for (size_t slot = 0; slot < entries_.size(); ++slot)
        {
            const Entry& entry = entries_[slot];
            if (!entry.occupied()) continue;
            keys.set(slot, keyOf(entry, env));
            if (values) values->set(slot, entry.value);
            hashes.set(slot, entry.hash);
        }
    }
}
