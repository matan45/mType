#pragma once
#include <cstddef>
#include <string>
#include "../../../value/NativeArray.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/ValueObject.hpp"
#include "../../../value/ValueShim.hpp"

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
     */
    class NativeArrayAccess
    {
    public:
        // The element as a load hands it out: a value object stored in an
        // object array is copied (value semantics).
        static value::Value loadElement(const value::NativeArray& array, size_t index)
        {
            value::Value element = array.getUnchecked(index);
            if (array.getElementType() == value::ValueType::OBJECT && value::isValueObject(element))
            {
                element = value::Value(value::asValueObject(element)->deepCopy());
            }
            return element;
        }

        // The type checks of storing `value` at `index` of an object array
        // (an array into a slot holding an array of another element type; an
        // object into an array of a parameterized type). False with the
        // TypeException's message in `error` when the store is rejected.
        static bool checkStore(const value::NativeArray& array, size_t index, const value::Value& value,
                               const environment::Environment* env, std::string& error);

        // Field `fieldName` of the element at `index`: straight from SoA
        // storage, else from the object or value object stored there. False
        // when the element is neither (elementFieldError is the message).
        static bool getElementField(const value::NativeArray& array, size_t index,
                                    const std::string& fieldName, value::Value& out)
        {
            if (auto objectArray = array.getObjectArrayData())
            {
                out = objectArray->getFieldUnchecked(index, fieldName);
                return true;
            }
            value::Value element = array.getUnchecked(index);
            if (value::isObject(element))
            {
                out = value::asObject(element)->getFieldValue(fieldName);
                return true;
            }
            if (value::isValueObject(element))
            {
                out = value::asValueObject(element)->getFieldValue(fieldName);
                return true;
            }
            return false;
        }

        // Sets that field. A value object is written back to its slot.
        static bool setElementField(value::NativeArray& array, size_t index,
                                    const std::string& fieldName, const value::Value& newValue)
        {
            if (auto objectArray = array.getObjectArrayData())
            {
                objectArray->setFieldUnchecked(index, fieldName, newValue);
                return true;
            }
            value::Value element = array.getUnchecked(index);
            if (value::isObject(element))
            {
                value::asObject(element)->setField(fieldName, newValue);
                return true;
            }
            if (value::isValueObject(element))
            {
                auto valueObj = value::asValueObject(element);
                valueObj->setField(fieldName, newValue);
                array.setUnchecked(index, value::Value(valueObj));
                return true;
            }
            return false;
        }

        static std::string elementFieldError(bool isSet, const std::string& fieldName)
        {
            return std::string(isSet ? "Cannot set field '" : "Cannot access field '") + fieldName +
                   "' on non-object array element";
        }
    };
}
