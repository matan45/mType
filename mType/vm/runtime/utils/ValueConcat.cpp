#include "ValueConcat.hpp"
#include <cstddef>
#include <sstream>
#include <vector>
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../value/FlatMultiArray.hpp"
#include "../../../value/NativeArray.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/SparseMultiArray.hpp"
#include "../../../value/ValueObject.hpp"
#include "../../../value/ValueShim.hpp"

namespace vm::runtime::utils
{
    namespace
    {
        bool isConcatOperand(const value::Value& v)
        {
            // MYT-317: isAnyString covers STRING_INLINE alongside heap STRING.
            return value::isAnyString(v) || value::isObject(v) || value::isValueObject(v) ||
                   value::isNativeArray(v) || value::isFlatMultiArray(v) || value::isSparseMultiArray(v);
        }

        // One slice of a multi-dimensional array, recursively: "[[1, 2], [3, 4]]".
        template<typename ArrayType>
        void formatMultiArraySlice(const ArrayType& arr, const std::vector<size_t>& dims,
                                   size_t dimIndex, size_t offset, std::string& out)
        {
            if (dimIndex >= dims.size()) {
                return;
            }

            out += '[';
            const size_t currentDimSize = dims[dimIndex];
            if (dimIndex == dims.size() - 1) {
                for (size_t i = 0; i < currentDimSize; ++i) {
                    if (i > 0) out += ", ";
                    out += ValueConcat::toString(arr.get(offset + i));
                }
            } else {
                size_t stride = 1;
                for (size_t d = dimIndex + 1; d < dims.size(); ++d) {
                    stride *= dims[d];
                }
                for (size_t i = 0; i < currentDimSize; ++i) {
                    if (i > 0) out += ", ";
                    formatMultiArraySlice(arr, dims, dimIndex + 1, offset + i * stride, out);
                }
            }
            out += ']';
        }

        template<typename ArrayType>
        std::string multiArrayToString(const ArrayType* arr)
        {
            if (!arr) {
                return "[]";
            }
            std::string result;
            formatMultiArraySlice(*arr, arr->getDimensions(), 0, 0, result);
            return result;
        }

        std::string nativeArrayToString(const value::Value& val)
        {
            auto arr = value::asNativeArray(val);
            if (!arr) {
                return "[]";
            }
            std::string result = "[";
            for (size_t i = 0; i < arr->size(); ++i) {
                if (i > 0) result += ", ";
                result += ValueConcat::toString(arr->get(i));
            }
            result += "]";
            return result;
        }

        // An object with a toString() method is formatted from its fields by
        // two heuristics ("name:value", or a lone "value" field); the method
        // itself is not called. False when neither heuristic applies.
        bool formatByToStringHeuristic(runtimeTypes::klass::ObjectInstance* obj, std::string& out)
        {
            auto classDef = obj->getClassDefinition();
            if (!classDef || !classDef->hasMethod("toString") || !classDef->findInstanceMethod("toString", 0)) {
                return false;
            }
            try {
                if (obj->getField("name") && obj->getField("value")) {
                    out = ValueConcat::toString(obj->getFieldValue("name")) + ":" +
                          ValueConcat::toString(obj->getFieldValue("value"));
                    return true;
                }
                if (obj->getField("value") && classDef->getInstanceFields().size() == 1) {
                    out = ValueConcat::toString(obj->getFieldValue("value"));
                    return true;
                }
            } catch (...) {
                // Fall through to the default handling.
            }
            return false;
        }

        // The text of an object instance, or false for the caller's default.
        bool objectToString(const value::Value& val, std::string& out)
        {
            // MYT-208: STACK_OBJECT formats like OBJECT.
            auto* obj = value::asObjectInstanceRaw(val);
            if (!obj) {
                return false;
            }
            if (formatByToStringHeuristic(obj, out)) {
                return true;
            }
            // Primitive wrapper objects (String, Int, ...): the "value" field.
            if (obj->getField("value")) {
                out = ValueConcat::toString(obj->getFieldValue("value"));
                return true;
            }
            return false;
        }

        bool valueObjectToString(const value::Value& val, std::string& out)
        {
            auto obj = value::asValueObject(val);
            if (!obj) {
                return false;
            }
            if (obj->hasField("value") && obj->getFieldCount() == 1) {
                out = ValueConcat::toString(obj->getFieldValue("value"));
            } else {
                out = "<" + obj->getClassName() + ">";
            }
            return true;
        }
    }

    bool ValueConcat::concatenates(const value::Value& left, const value::Value& right)
    {
        return isConcatOperand(left) || isConcatOperand(right);
    }

    std::string ValueConcat::toString(const value::Value& val)
    {
        if (value::isInt(val)) {
            return std::to_string(value::asInt(val));
        }
        if (value::isFloat(val)) {
            std::ostringstream oss;
            oss << value::asFloat(val);
            return oss.str();
        }
        if (value::isBool(val)) {
            return value::asBool(val) ? "true" : "false";
        }
        if (value::isAnyString(val)) {
            return std::string(value::asStringView(val));
        }
        if (value::isNullType(val)) {
            return "null";
        }
        std::string text;
        if (value::isAnyObject(val) && objectToString(val, text)) {
            return text;
        }
        if (value::isValueObject(val) && valueObjectToString(val, text)) {
            return text;
        }
        if (value::isNativeArray(val)) {
            return nativeArrayToString(val);
        }
        if (value::isFlatMultiArray(val)) {
            return multiArrayToString(value::asFlatMultiArray(val).get());
        }
        if (value::isSparseMultiArray(val)) {
            return multiArrayToString(value::asSparseMultiArray(val).get());
        }
        return "<object>";
    }
}
