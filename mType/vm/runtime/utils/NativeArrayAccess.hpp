#pragma once
#include <cstddef>
#include <memory>
#include <string>
#include <vector>
#include "../../../value/FlatMultiArray.hpp"
#include "../../../value/NativeArray.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/SparseMultiArray.hpp"
#include "../../../value/ValueObject.hpp"
#include "../../../value/ValueShim.hpp"
#include "FieldBinding.hpp"

namespace environment { class Environment; }

namespace vm::runtime::utils
{
    /**
     * MYT-611: what an access to an element of a one-dimensional NativeArray
     * does beyond bounds, shared by the interpreter (ArrayExecutor) and the
     * JIT's array helpers so both tiers behave alike. The JIT's helpers
     * skipped the value-object copy on a load and the type checks on a store,
     * and read an element's field through an unchecked object cast (a null
     * or value-object element crashed compiled code).
     *
     * Bounds are checked by the caller. The load and the element-field
     * accessors are header-inline: they sit on the interpreter's dispatch path.
     *
     * MYT-612: value objects are shared and never written in place (see
     * value::ValueObject), so a load hands out the stored object itself and
     * setElementField writes a modified copy back into the slot. The copy on
     * every load (MYT-611) made a for-each over an ArrayList<Int> three times
     * slower in JIT-compiled code.
     */
    class NativeArrayAccess
    {
    public:
        // The element as a load hands it out. A value object is shared, not
        // copied: every writer copies it first.
        static value::Value loadElement(const value::NativeArray& array, size_t index)
        {
            return array.getUnchecked(index);
        }

        // Element (or sub-array view) of a multi-dim array at an in-bounds
        // index, as the interpreter's get{Flat,Sparse}MultiArrayElement read
        // it (MYT-557: shared by the JIT and reflection's Array.get).
        static value::Value multiArrayElement(const std::shared_ptr<value::FlatMultiArray>& multi, size_t index)
        {
            if (multi->getRank() > 1) return value::Value(multi->getSubArray(index));
            return multi->get(index);
        }

        static value::Value multiArrayElement(const std::shared_ptr<value::SparseMultiArray>& multi, size_t index)
        {
            if (multi->getRank() > 1) return value::Value(multi->getSubArray(index));
            std::vector<size_t> indices = {index};
            return multi->get(indices);
        }

        // The type checks of storing `value` at `index` of an object array
        // (an array into a slot holding an array of another element type; an
        // object into an array of a parameterized type). False with the
        // TypeException's message in `error` when the store is rejected.
        static bool checkStore(const value::NativeArray& array, size_t index, const value::Value& value,
                               const environment::Environment* env, std::string& error);

        // Field `fieldName` of the object or value object stored at `index`.
        // `declaringClass` as in FieldBinding::resolve. `check(field)` runs
        // before the read and throws when the caller may not access the field;
        // each tier knows its own caller. False when the element is neither
        // (elementFieldError is the message).
        template <typename Check>
        static bool getElementField(const value::NativeArray& array, size_t index, const std::string& fieldName,
                                    const std::string* declaringClass, Check&& check, value::Value& out)
        {
            value::Value element = array.getUnchecked(index);
            if (value::isAnyObject(element))
            {
                auto& instance = *value::asObjectInstanceRaw(element);
                const auto field = FieldBinding::resolve(instance, fieldName, declaringClass);
                if (field) check(field);
                out = field ? field.read(instance) : instance.getFieldValue(fieldName);
                return true;
            }
            if (value::isValueObject(element))
            {
                const auto& object = *value::asValueObject(element);
                const auto field = FieldBinding::resolve(object, fieldName);
                if (field && !FieldBinding::isBoxPayload(object, fieldName)) check(field);
                out = object.getFieldValue(fieldName);
                return true;
            }
            return false;
        }

        // Sets that field, after `check(field, reassignsFinal)`. A value
        // object is changed as writableElement says.
        template <typename Check>
        static bool setElementField(value::NativeArray& array, size_t index, const std::string& fieldName,
                                    const std::string* declaringClass, Check&& check, const value::Value& newValue)
        {
            const value::ValueType tag = array.getUnchecked(index).tag();
            if (tag == value::ValueType::OBJECT || tag == value::ValueType::STACK_OBJECT)
            {
                // Holds the element: the store may drop the array's last reference.
                const value::Value element = array.getUnchecked(index);
                auto& instance = *value::asObjectInstanceRaw(element);
                const auto field = FieldBinding::resolve(instance, fieldName, declaringClass);
                if (field) check(field, field.storeWouldReassign(instance));
                field ? field.write(instance, newValue) : instance.setField(fieldName, newValue);
                return true;
            }
            if (tag == value::ValueType::VALUE_OBJECT)
            {
                const auto& object = *value::asValueObject(array[index]);
                const auto field = FieldBinding::resolve(object, fieldName);
                if (field) check(field, field.storeWouldReassign(object));
                writableElement(array, index).setField(fieldName, newValue);
                return true;
            }
            return false;
        }

        // The value object at `index`, to be changed in place. One that is
        // shared is replaced in the slot by a copy first (copy on write), so
        // other holders keep their value.
        static value::ValueObject& writableElement(value::NativeArray& array, size_t index)
        {
            // Only heterogeneous storage holds value objects, so this
            // reference is the slot itself.
            value::Value& slot = array[index];
            if (!isSoleOwner(slot))
            {
                slot = value::Value(value::asValueObject(slot)->deepCopy());
            }
            return *value::asValueObject(slot);
        }

        // Whether `slot` is the only holder of its value object: one Value
        // references the bridge and one bridge references the object. Every
        // other holder (a local, a field, an operand-stack slot, a C++
        // shared_ptr) would raise one of the two counts.
        static bool isSoleOwner(const value::Value& slot)
        {
            return slot.rawBridge()->refcount() == 1 && value::asValueObject(slot).use_count() == 1;
        }

        static std::string elementFieldError(bool isSet, const std::string& fieldName)
        {
            return std::string(isSet ? "Cannot set field '" : "Cannot access field '") + fieldName +
                   "' on non-object array element";
        }
    };
}
