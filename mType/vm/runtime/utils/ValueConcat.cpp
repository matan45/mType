#include "ValueConcat.hpp"
#include "NullCheckUtils.hpp"
#include "PromiseObjectMethods.hpp"
#include <cstddef>
#include <sstream>
#include <utility>
#include <vector>
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../value/FlatMultiArray.hpp"
#include "../../../value/NativeArray.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/SparseMultiArray.hpp"
#include "../../../value/StringValue.hpp"
#include "../../../value/ValueObject.hpp"
#include "../../../value/ValueShim.hpp"
#include "../../../constants/StdlibContract.hpp"

namespace vm::runtime::utils
{
    namespace stdlib = ::constants::stdlib;

    namespace
    {
        bool isConcatOperand(const value::Value& v)
        {
            // Whatever the storage: a short string, an object that stays in its
            // function (STACK_OBJECT), a lambda that stands for an interface.
            return value::isAnyString(v) || value::isAnyObject(v) || value::isValueObject(v) ||
                   value::isLambda(v) || value::isAnyPromise(v) ||
                   value::isNativeArray(v) || value::isFlatMultiArray(v) || value::isSparseMultiArray(v);
        }

        // One slice of a multi-dimensional array, recursively: "[[1, 2], [3, 4]]".
        using Invoker = ValueConcat::ToStringInvoker;

        template<typename ArrayType>
        void formatMultiArraySlice(const ArrayType& arr, const std::vector<size_t>& dims,
                                   size_t dimIndex, size_t offset, std::string& out, const Invoker* invoker)
        {
            if (dimIndex >= dims.size()) {
                return;
            }

            out += '[';
            const size_t currentDimSize = dims[dimIndex];
            if (dimIndex == dims.size() - 1) {
                for (size_t i = 0; i < currentDimSize; ++i) {
                    if (i > 0) out += ", ";
                    out += ValueConcat::toString(arr.get(offset + i), invoker);
                }
            } else {
                size_t stride = 1;
                for (size_t d = dimIndex + 1; d < dims.size(); ++d) {
                    stride *= dims[d];
                }
                for (size_t i = 0; i < currentDimSize; ++i) {
                    if (i > 0) out += ", ";
                    formatMultiArraySlice(arr, dims, dimIndex + 1, offset + i * stride, out, invoker);
                }
            }
            out += ']';
        }

        template<typename ArrayType>
        std::string multiArrayToString(const ArrayType* arr, const Invoker* invoker)
        {
            if (!arr) {
                return "[]";
            }
            std::string result;
            formatMultiArraySlice(*arr, arr->getDimensions(), 0, 0, result, invoker);
            return result;
        }

        std::string nativeArrayToString(const value::Value& val, const Invoker* invoker)
        {
            auto arr = value::asNativeArray(val);
            if (!arr) {
                return "[]";
            }
            std::string result = "[";
            for (size_t i = 0; i < arr->size(); ++i) {
                if (i > 0) result += ", ";
                result += ValueConcat::toString(arr->get(i), invoker);
            }
            result += "]";
            return result;
        }

        // The text of an object instance, or false for the caller's default.
        bool objectToString(const value::Value& val, std::string& out, const Invoker* invoker)
        {
            // MYT-208: STACK_OBJECT formats like OBJECT.
            auto* obj = value::asObjectInstanceRaw(val);
            if (!obj) {
                return false;
            }
            if (invoker && ValueConcat::declaresToString(obj->getClassDefinition().get())) {
                out = ValueConcat::toString(invoker->callToString(val), invoker);
                return true;
            }
            // Primitive wrapper objects (String, Int, ...): the "value" field.
            if (obj->getField(stdlib::box::VALUE)) {
                out = ValueConcat::toString(obj->getFieldValue(stdlib::box::VALUE), invoker);
                return true;
            }
            return false;
        }

        bool valueObjectToString(const value::Value& val, std::string& out, const Invoker* invoker)
        {
            auto obj = value::asValueObject(val);
            if (!obj) {
                return false;
            }
            if (invoker && ValueConcat::declaresToString(obj->getClassDefinition().get())) {
                out = ValueConcat::toString(invoker->callToString(val), invoker);
            } else if (obj->hasField(stdlib::box::VALUE) && obj->getFieldCount() == 1) {
                out = ValueConcat::toString(obj->getFieldValue(stdlib::box::VALUE), invoker);
            } else {
                out = "<" + obj->getClassName() + ">";
            }
            return true;
        }
    }

    bool ValueConcat::declaresToString(const runtimeTypes::klass::ClassDefinition* classDef)
    {
        if (!classDef) {
            return false;
        }
        const std::string& name = classDef->getName();
        if (name == "Int" || name == "Float" || name == "Bool" || name == "String") {
            return false;  // the boxes are formatted natively
        }
        // The class that defines the toString() found from this one.
        for (auto current = classDef; current; current = current->getParentClass().get()) {
            if (current->findInstanceMethod("toString", 0)) {
                return current->getName() != "Object";
            }
        }
        return false;
    }

    bool ValueConcat::concatenates(const value::Value& left, const value::Value& right)
    {
        return isConcatOperand(left) || isConcatOperand(right);
    }

    value::Value ValueConcat::join(std::span<const value::Value> operands, const ToStringInvoker* invoker)
    {
        std::string text;
        text.reserve(operands.size() * 8);  // a guess
        for (const auto& operand : operands) {
            text += toString(operand, invoker);
        }
        return value::stringValue(std::move(text));
    }

    std::string ValueConcat::toString(const value::Value& val, const ToStringInvoker* invoker)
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
        if (isNullValue(val)) {  // JIT code pushes a null of its own
            return "null";
        }
        std::string text;
        if (value::isAnyObject(val) && objectToString(val, text, invoker)) {
            return text;
        }
        if (value::isValueObject(val) && valueObjectToString(val, text, invoker)) {
            return text;
        }
        if (value::isNativeArray(val)) {
            return nativeArrayToString(val, invoker);
        }
        if (value::isFlatMultiArray(val)) {
            return multiArrayToString(value::asFlatMultiArray(val).get(), invoker);
        }
        if (value::isSparseMultiArray(val)) {
            return multiArrayToString(value::asSparseMultiArray(val).get(), invoker);
        }
        if (value::isAnyPromise(val)) {
            return PromiseObjectMethods::describe(val);  // MYT-724: as print shows it
        }
        return "<object>";
    }
}
