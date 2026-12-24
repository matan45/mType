#include "ValueObject.hpp"
#include "ObjectInstance.hpp"
#include "ValueShim.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include <cstddef>

namespace value
{
    size_t ValueObject::classDefinitionMemberOffset() noexcept
    {
        return offsetof(ValueObject, classDefinition);
    }

    ValueObject::ValueObject(std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef)
        : classDefinition(std::move(classDef))
    {
        // Pre-allocate fields vector based on class field count
        if (classDefinition)
        {
            classDefinition->buildFieldIndexMap();
            size_t fieldCount = classDefinition->getIndexedFieldCount();
            fields.resize(fieldCount, nullptr_t{});
            primitiveTag_ = classNameToPrimitiveTag(classDefinition->getClassName());
        }
    }

    ValueObject::ValueObject(const ValueObject& other)
        : classDefinition(other.classDefinition),
          fields(other.fields),
          genericTypeBindings(other.genericTypeBindings
                                  ? std::make_unique<std::unordered_map<std::string, std::string>>(
                                        *other.genericTypeBindings)
                                  : nullptr),
          primitiveTag_(other.primitiveTag_)
    {
    }

    ValueObject& ValueObject::operator=(const ValueObject& other)
    {
        if (this != &other)
        {
            classDefinition = other.classDefinition;
            fields = other.fields;
            genericTypeBindings = other.genericTypeBindings
                                      ? std::make_unique<std::unordered_map<std::string, std::string>>(
                                            *other.genericTypeBindings)
                                      : nullptr;
            primitiveTag_ = other.primitiveTag_;
        }
        return *this;
    }

    const Value& ValueObject::getFieldByIndex(size_t index) const
    {
        static const Value nullValue = nullptr_t{};
        if (index >= fields.size()) return nullValue;
        return fields[index];
    }

    void ValueObject::setFieldByIndex(size_t index, const Value& value)
    {
        if (index < fields.size())
        {
            fields[index] = value;
        }
    }

    Value ValueObject::getFieldValue(const std::string& fieldName) const
    {
        if (!classDefinition)
        {
            return nullptr_t{};
        }

        size_t index = classDefinition->getFieldIndex(fieldName);
        if (index < fields.size())
        {
            return fields[index];
        }
        return nullptr_t{};
    }

    void ValueObject::setField(const std::string& fieldName, const Value& value)
    {
        if (!classDefinition)
        {
            return;
        }

        size_t index = classDefinition->getFieldIndex(fieldName);
        if (index < fields.size())
        {
            fields[index] = value;
        }
    }

    bool ValueObject::hasField(const std::string& fieldName) const
    {
        if (!classDefinition)
        {
            return false;
        }

        // getFieldIndex returns a sentinel (size_t max) or throws if not found
        // Check via the field index map directly
        const auto& indexMap = classDefinition->getFieldIndexMap();
        return indexMap.find(fieldName) != indexMap.end();
    }

    std::shared_ptr<runtimeTypes::klass::ClassDefinition> ValueObject::getClassDefinition() const
    {
        return classDefinition;
    }

    const std::string& ValueObject::getClassName() const
    {
        static const std::string empty;
        return classDefinition ? classDefinition->getClassName() : empty;
    }

    void ValueObject::setGenericTypeBinding(const std::string& param, const std::string& type)
    {
        if (!genericTypeBindings)
        {
            genericTypeBindings = std::make_unique<std::unordered_map<std::string, std::string>>();
        }
        (*genericTypeBindings)[param] = type;
    }

    const std::unordered_map<std::string, std::string>& ValueObject::getGenericTypeBindings() const
    {
        static const std::unordered_map<std::string, std::string> none;
        return genericTypeBindings ? *genericTypeBindings : none;
    }

    // MYT-612: a ValueObject reachable from more than one place (an array
    // slot, a local, a field, the operand stack) is shared and never changed
    // in place. Loads, stores and argument passing share the pointer; every
    // writer (SET_FIELD, SET_FIELD_TYPED, ARRAY_SET_FIELD, the JIT's field
    // helpers) copies here first and stores the copy. setField and
    // setFieldByIndex are only for an object the caller has just created or
    // copied.
    std::shared_ptr<ValueObject> ValueObject::deepCopy() const
    {
        auto copy = std::make_shared<ValueObject>(*this);
        return copy;
    }

    bool ValueObject::equals(const ValueObject& other) const
    {
        // Must be same class type
        if (!classDefinition || !other.classDefinition)
        {
            return classDefinition == other.classDefinition;
        }
        if (classDefinition->getClassName() != other.classDefinition->getClassName())
        {
            return false;
        }

        // Structural equality: compare all fields
        if (fields.size() != other.fields.size() || !classDefinition->hasFieldsOf(*other.classDefinition))
        {
            return false;
        }
        for (size_t i = 0; i < fields.size(); ++i)
        {
            if (!fieldsEqual(fields[i], other.fields[i]))
            {
                return false;
            }
        }
        return true;
    }

    const Value* ValueObject::boxedPayload(const Value& v) noexcept
    {
        if (isValueObject(v))
        {
            const auto& obj = asValueObject(v);
            if (!obj || obj->getPrimitiveTag() == PrimitiveTypeTag::NONE || obj->getFieldCount() == 0)
            {
                return nullptr;
            }
            return &obj->getFieldByIndex(0);
        }
        if (isAnyObject(v))
        {
            auto* obj = asObjectInstanceRaw(v);
            if (!obj || obj->getPrimitiveTag() == PrimitiveTypeTag::NONE || !obj->hasFieldVector())
            {
                return nullptr;
            }
            return &obj->getFieldByIndex(0);
        }
        return nullptr;
    }

    bool ValueObject::fieldsEqual(const Value& a, const Value& b)
    {
        if (a == b)
        {
            return true;  // primitives, strings by content, the same heap value
        }
        const Value* payloadA = boxedPayload(a);
        const Value* payloadB = boxedPayload(b);
        if (payloadA || payloadB)
        {
            return (payloadA ? *payloadA : a) == (payloadB ? *payloadB : b);
        }
        if (isValueObject(a) && isValueObject(b))
        {
            const auto& lhs = asValueObject(a);
            const auto& rhs = asValueObject(b);
            return lhs && rhs && lhs->equals(*rhs);
        }
        return false;
    }

    size_t ValueObject::getFieldCount() const
    {
        return fields.size();
    }

    const std::vector<Value>& ValueObject::getFields() const
    {
        return fields;
    }
}
