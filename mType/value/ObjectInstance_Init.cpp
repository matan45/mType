#include "ObjectInstance.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <string>
#include <vector>
#include "../gc/GC.hpp"
#include "ValueBridge.hpp"
#include "ValueObject.hpp"
#include "ValueShim.hpp"

namespace runtimeTypes::klass
{
    void ObjectInstance::loadFromValueObject(const value::ValueObject& src)
    {
        if (!classDefinition) return;

        // Direct vector copy: std::vector::operator= retains heap-typed Values
        // exactly once (one atomic per heap field).
        const auto& srcFields = src.getFields();
        fieldVector = srcFields;

        // Generic-type bindings carry over too — the previous code copied
        // them via a per-entry setGenericTypeBinding loop that landed in the
        // same hashmap; assignment is one bucket-copy.
        const auto& srcBindings = src.getGenericTypeBindings();
        if (!srcBindings.empty())
        {
            genericTypeBindings = srcBindings;
        }
    }

    std::shared_ptr<value::ValueObject> ObjectInstance::toValueObject() const
    {
        auto valueObj = std::make_shared<value::ValueObject>(classDefinition);
        if (!classDefinition)
        {
            return valueObj;
        }
        if (fieldVector.size() == valueObj->getFieldCount())
        {
            valueObj->assignFields(fieldVector);
        }
        else
        {
            // No full field vector: by name, which falls back to each
            // field's declared value.
            for (const auto& [name, index] : classDefinition->getFieldIndexMap())
            {
                valueObj->setFieldByIndex(index, getFieldValue(name));
            }
        }
        for (const auto& [param, type] : genericTypeBindings)
        {
            valueObj->setGenericTypeBinding(param, type);
        }
        return valueObj;
    }

    void ObjectInstance::visitReferences(const std::function<void(void*)>& callback) const
    {
        for (const auto& fieldValue : fieldVector)
        {
            void* ptr = gc::extractPointer(fieldValue);
            if (ptr)
            {
                callback(ptr);
            }
        }

        for (const auto& pair : fieldValues)
        {
            void* ptr = gc::extractPointer(pair.second);
            if (ptr)
            {
                callback(ptr);
            }
        }

        if (specializedCollection_)
        {
            specializedCollection_->visitReferences(callback);
        }
    }

    void ObjectInstance::visitReferenceValues(const std::function<void(const value::Value&)>& callback) const
    {
        for (const auto& fieldValue : fieldVector)
        {
            callback(fieldValue);
        }
        for (const auto& pair : fieldValues)
        {
            callback(pair.second);
        }
        if (specializedCollection_)
        {
            specializedCollection_->visitReferenceValues(callback);
        }
    }

    std::string ObjectInstance::getFullTypeName() const
    {
        if (!classDefinition) {
            return "unknown";
        }

        std::string baseName = classDefinition->getName();

        // If the class name already contains type arguments (e.g. "Pair<Int,String>")
        // it is an already-instantiated generic class — return as-is.
        if (baseName.find('<') != std::string::npos && baseName.find('>') != std::string::npos) {
            return baseName;
        }

        if (genericTypeBindings.empty()) {
            return baseName;
        }

        const auto& genericParams = classDefinition->getGenericParameters();

        if (genericParams.empty()) {
            return baseName;
        }

        std::string fullName = baseName + "<";
        bool first = true;

        for (const auto& param : genericParams) {
            if (!first) {
                fullName += ",";  // No space after comma to match bytecode format
            }
            first = false;

            auto it = genericTypeBindings.find(param.name);
            if (it != genericTypeBindings.end()) {
                fullName += it->second;
            } else {
                fullName += param.name;
            }
        }

        fullName += ">";
        return fullName;
    }

    std::string ObjectInstance::getContentHash() const
    {
        return getContentHashImpl(0);
    }

    std::string ObjectInstance::getContentHashImpl(int depth) const
    {
        std::string hash = classDefinition->getName() + ":";

        if (depth >= MAX_CONTENT_DEPTH) {
            hash += "<circular>";
            return hash;
        }

        // MYT-726: every slot, the ancestors' too, sorted by field name (then
        // slot, for a redeclared name) for a stable text.
        const auto& names = classDefinition->getFieldIndexToName();
        std::vector<size_t> slots(names.size());
        std::iota(slots.begin(), slots.end(), size_t{0});
        std::stable_sort(slots.begin(), slots.end(),
                         [&names](size_t a, size_t b) { return names[a] < names[b]; });

        for (const size_t slot : slots) {
            hash += names[slot];
            hash += "=";
            appendFieldContentHash(hash, contentSlot(slot), depth);
            hash += ";";
        }

        return hash;
    }

    // The slot's value; an object without a full field vector falls back to the
    // field's declared value, as getFieldValue does.
    Value ObjectInstance::contentSlot(size_t slot) const
    {
        return slot < fieldVector.size() ? fieldVector[slot]
                                         : getFieldValue(classDefinition->getFieldIndexToName()[slot]);
    }

    // Tag-driven content hashing, the counterpart of compareFieldValues: two
    // fields that compare equal append the same text. Strings hash by content
    // in every representation, nested objects recurse with the shared depth
    // cap. MYT-621 / MYT-620: a box hashes as the primitive it holds and a
    // value object by its class and fields; both used to hash by address, so
    // objects with equal `Int` fields had different hash codes. Arrays and
    // other heap kinds have identity and keep the address.
    void ObjectInstance::appendFieldContentHash(std::string& hash, const Value& field, int depth)
    {
        const Value* payload = value::ValueObject::boxedPayload(field);
        const Value& fieldValue = payload ? *payload : field;

        if (value::isInt(fieldValue)) hash += std::to_string(value::asInt(fieldValue));
        else if (value::isFloat(fieldValue)) hash += std::to_string(value::asFloat(fieldValue));
        else if (value::isBool(fieldValue)) hash += value::asBool(fieldValue) ? "true" : "false";
        else if (value::isVoid(fieldValue)) hash += "void";
        else if (value::isNullType(fieldValue)) hash += "null";
        // MYT-317: SSO-aware — append all string forms via string_view.
        else if (value::isAnyString(fieldValue)) hash.append(value::asStringView(fieldValue));
        else if (value::isObject(fieldValue))
        {
            auto obj = value::asObject(fieldValue);
            hash += obj ? obj->getContentHashImpl(depth + 1) : "null_obj";
        }
        else if (value::isValueObject(fieldValue))
        {
            const auto& obj = value::asValueObject(fieldValue);
            if (!obj || depth >= MAX_CONTENT_DEPTH)
            {
                hash += obj ? "<deep>" : "null_obj";
                return;
            }
            hash += obj->getClassName() + "{";
            for (const Value& inner : obj->getFields())
            {
                appendFieldContentHash(hash, inner, depth + 1);
                hash += ",";
            }
            hash += "}";
        }
        else
        {
            hash += "ref_" + std::to_string(reinterpret_cast<uintptr_t>(fieldValue.rawBridge()));
        }
    }

    bool ObjectInstance::compareFieldValues(const Value& thisField, const Value& otherField, int depth)
    {
        // Tag-driven field comparison. Primitives and strings compare by
        // value (Value::operator== already handles content-correct equality,
        // across string representations too). Nested objects recurse via
        // contentEqualsImpl with the shared depth cap.
        // MYT-621: a box compares as the primitive it holds, in whichever
        // form each side has it (lazy boxing leaves a raw int or an Int in a
        // field declared `Int`); a value object compares by its fields; an
        // array, a lambda or a promise is equal to itself only. All of these
        // used to compare unequal, even a field against itself, so a class
        // with an `Int`, a `String` or an array field was never equal to
        // anything and never matched as a map key.
        const Value* thisPayload = value::ValueObject::boxedPayload(thisField);
        const Value* otherPayload = value::ValueObject::boxedPayload(otherField);
        const Value& thisValue = thisPayload ? *thisPayload : thisField;
        const Value& otherValue = otherPayload ? *otherPayload : otherField;

        if (value::isAnyString(thisValue) || value::isAnyString(otherValue)) return thisValue == otherValue;
        if (thisValue.tag() != otherValue.tag()) return false;
        switch (thisValue.tag())
        {
        case value::ValueType::OBJECT:
        {
            auto lhs = value::asObject(thisValue);
            auto rhs = value::asObject(otherValue);
            if (!lhs && !rhs) return true;
            if (!lhs || !rhs) return false;
            return lhs->contentEqualsImpl(*rhs, depth + 1);
        }
        case value::ValueType::VALUE_OBJECT:
        {
            const auto& lhs = value::asValueObject(thisValue);
            const auto& rhs = value::asValueObject(otherValue);
            if (!lhs || !rhs) return !lhs && !rhs;
            return lhs->equals(*rhs);
        }
        default:
            // Primitives by value; arrays and other heap kinds by identity.
            return thisValue == otherValue;
        }
    }

    bool ObjectInstance::contentEquals(const ObjectInstance& other) const
    {
        return contentEqualsImpl(other, 0);
    }

    bool ObjectInstance::contentEquals(const value::ValueObject& other) const
    {
        // The receiver is a value-class `this` materialised by
        // loadFromValueObject, so its fieldVector is indexed like the
        // ValueObject's fields. Mirrors ValueObject::equals rather than the
        // tag-strict compareFieldValues, so `a.equals(b)` agrees with `a == b`.
        auto otherClass = other.getClassDefinition();
        if (!classDefinition || !otherClass) {
            return false;
        }
        if (classDefinition->getName() != otherClass->getName()) {
            return false;
        }
        const auto& otherFields = other.getFields();
        if (fieldVector.size() != otherFields.size() || !classDefinition->hasFieldsOf(*otherClass)) {
            return false;
        }
        for (size_t i = 0; i < otherFields.size(); ++i) {
            if (!value::ValueObject::fieldsEqual(fieldVector[i], otherFields[i])) {
                return false;
            }
        }
        return true;
    }

    bool ObjectInstance::contentEqualsImpl(const ObjectInstance& other, int depth) const
    {
        static constexpr int MAX_EQUALS_DEPTH = 10;

        if (!classDefinition || !other.classDefinition) {
            return false;
        }
        if (this == &other) {
            return true;
        }
        if (classDefinition->getName() != other.classDefinition->getName()) {
            return false;
        }

        // Cap recursion on circular references; assume equal at the limit.
        if (depth >= MAX_EQUALS_DEPTH) {
            return true;
        }

        // MYT-726: by slot, so inherited fields count, and a field that a
        // subclass redeclares counts once per declaring class.
        if (!classDefinition->hasFieldsOf(*other.classDefinition)) {
            return false;
        }
        const size_t slotCount = classDefinition->getIndexedFieldCount();
        for (size_t slot = 0; slot < slotCount; ++slot) {
            if (!compareFieldValues(contentSlot(slot), other.contentSlot(slot), depth)) {
                return false;
            }
        }

        return true;
    }

    void ObjectInstance::setGenericTypeBinding(const std::string& parameter, const std::string& concreteType)
    {
        genericTypeBindings[parameter] = concreteType;
    }

    std::string ObjectInstance::resolveGenericType(const std::string& typeName) const
    {
        auto it = genericTypeBindings.find(typeName);
        if (it != genericTypeBindings.end()) {
            return it->second;
        }

        // Handle generic class names like "Node<T>" -> "Node<String>".
        if (typeName.find('<') != std::string::npos) {
            std::string resolved = typeName;

            for (const auto& binding : genericTypeBindings) {
                const std::string& param = binding.first;
                const std::string& concrete = binding.second;

                size_t pos = 0;
                while ((pos = resolved.find('<' + param + '>', pos)) != std::string::npos) {
                    resolved.replace(pos + 1, param.length(), concrete);
                    pos += 1 + concrete.length();
                }

                // Also handle cases like "Node<T," -> "Node<String,".
                pos = 0;
                while ((pos = resolved.find('<' + param + ',', pos)) != std::string::npos) {
                    resolved.replace(pos + 1, param.length(), concrete);
                    pos += 1 + concrete.length();
                }
            }

            return resolved;
        }

        return typeName;
    }

    const std::unordered_map<std::string, std::string>& ObjectInstance::getGenericTypeBindings() const
    {
        return genericTypeBindings;
    }

    void ObjectInstance::attachSpecializedCollection(
        value::SpecializedCollectionStorage::Kind kind,
        value::PrimitiveTypeTag keyTag,
        size_t initialCapacity)
    {
        specializedCollection_ =
            std::make_unique<value::SpecializedCollectionStorage>(kind, keyTag, initialCapacity);
    }

    void ObjectInstance::attachSpecializedShapeCollection(
        value::SpecializedCollectionStorage::Kind kind,
        value::ShapeDescriptor shape,
        size_t initialCapacity)
    {
        if (shape.empty()) return;
        specializedCollection_ =
            std::make_unique<value::SpecializedCollectionStorage>(kind, std::move(shape), initialCapacity);
    }

    void ObjectInstance::clearSpecializedCollection()
    {
        specializedCollection_.reset();
    }
}
