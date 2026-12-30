#include "ArrayAccessor.hpp"
#include <cstddef>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>
#include "ClassMirrors.hpp"
#include "InvocationBinder.hpp"
#include "InvocationPlan.hpp"
#include "ReflectedValues.hpp"
#include "ReflectionContext.hpp"
#include "ReflectionErrors.hpp"
#include "../../environment/Environment.hpp"
#include "../../types/TypeConversionUtils.hpp"
#include "../../value/FlatMultiArray.hpp"
#include "../../value/NativeArray.hpp"
#include "../../value/SparseMultiArray.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/runtime/utils/NativeArrayAccess.hpp"

namespace reflection
{
    namespace
    {
        using Kind = ReflectionErrors::Kind;
        using value::Value;
        using vm::runtime::utils::NativeArrayAccess;

        // The array an operation works on: null and non-arrays are rejected.
        void requireArray(environment::NativeContext& ctx, const Value& array, const char* operation)
        {
            if (value::isNullType(array) || value::isVoid(array))
            {
                ReflectionErrors::raise(ctx.env, Kind::IllegalArgument, std::string("Array.") + operation +
                                                                            ": array is null");
            }
            if (!value::isNativeArray(array) && !value::isFlatMultiArray(array) && !value::isSparseMultiArray(array))
            {
                ReflectionErrors::raise(ctx.env, Kind::IllegalArgument, std::string("Array.") + operation + ": " +
                                            ReflectedValues::typeNameOf(array) + " is not an array");
            }
        }

        // The first dimension's length.
        size_t lengthOf(const Value& array)
        {
            if (value::isNativeArray(array)) return value::asNativeArray(array)->size();
            if (value::isFlatMultiArray(array)) return value::asFlatMultiArray(array)->size();
            return value::asSparseMultiArray(array)->size();
        }

        void requireIndex(environment::NativeContext& ctx, const Value& array, int64_t index)
        {
            const size_t size = lengthOf(array);
            if (index < 0 || static_cast<uint64_t>(index) >= size)
            {
                // The compiled code's message (ArrayBoundsChecker).
                ReflectionErrors::raise(ctx.env, Kind::IndexOutOfBounds,
                                        "Array index out of bounds: " + std::to_string(index) +
                                            " for array of size " + std::to_string(size));
            }
        }

        // `newValue` as an element of type `elementName` of `arrayName`.
        Value converted(environment::NativeContext& ctx, const std::string& elementName, const std::string& arrayName,
                        const Value& newValue)
        {
            const ParameterCheck check = InvocationPlan::forArrayElement(elementName, ctx.env);
            if (value::isNullType(newValue) || value::isVoid(newValue))
            {
                if (!check.nullable)
                {
                    ReflectionErrors::raise(ctx.env, Kind::IllegalArgument,
                                            "Cannot set element of " + arrayName + " to null");
                }
                return newValue;
            }
            std::optional<Value> bound = InvocationBinder::convert(ctx, check, newValue);
            if (!bound)
            {
                ReflectionErrors::raise(ctx.env, Kind::IllegalArgument, "Cannot set element of " + arrayName +
                                                                            " to " + ReflectedValues::typeNameOf(newValue));
            }
            return *bound;
        }

        // A one-dimensional view of a multi-dimensional array takes an
        // element; anything of higher rank has rows, which are views.
        template<typename Multi>
        void writeMulti(environment::NativeContext& ctx, const std::shared_ptr<Multi>& multi, size_t index,
                        const std::string& arrayName, const Value& newValue)
        {
            if (multi->getRank() != 1)
            {
                ReflectionErrors::raise(ctx.env, Kind::IllegalArgument,
                                        "Cannot replace a row of " + arrayName + ": rows are views");
            }
            const std::string elementName = arrayName.substr(0, arrayName.size() - 2);
            const Value element = converted(ctx, elementName, arrayName, newValue);
            if constexpr (std::is_same_v<Multi, value::FlatMultiArray>)
            {
                multi->set(index, element);
            }
            else
            {
                multi->set(std::vector<size_t>{index}, element);
            }
        }

        void writeNative(environment::NativeContext& ctx, value::NativeArray& array, size_t index,
                         const std::string& arrayName, const Value& newValue)
        {
            const std::string elementName = arrayName.substr(0, arrayName.size() - 2);
            const Value element = converted(ctx, elementName, arrayName, newValue);
            // The compiled store's checks (an array into an array slot, a
            // parameterized element type), shared with ArrayExecutor and the JIT.
            std::string mismatch;
            if (!NativeArrayAccess::checkStore(array, index, element, ctx.env.get(), mismatch))
            {
                ReflectionErrors::raise(ctx.env, Kind::IllegalArgument, mismatch);
            }
            try
            {
                array.setUnchecked(index, element);
            }
            catch (const std::runtime_error& e)
            {
                ReflectionErrors::raise(ctx.env, Kind::IllegalArgument, e.what());
            }
        }

        // Why `componentHandle` cannot be an array's component, or empty.
        void requireComponent(environment::NativeContext& ctx, ReflectionContext& context, int64_t componentHandle,
                              const std::string& component)
        {
            const TypeMirrorRecord* record = context.typeMirror(componentHandle);
            if (!record) return;  // a class, open or closed
            switch (record->kind)
            {
            case TypeMirrorKind::Array:
                ReflectionErrors::raise(ctx.env, Kind::UnsupportedOperation,
                                        "Array.newInstance: multi-dimensional arrays are not supported "
                                        "(component type " + component + ")");
            case TypeMirrorKind::TypeParameter:
                ReflectionErrors::raise(ctx.env, Kind::IllegalArgument,
                                        "Array.newInstance: cannot create an array of type parameter " + component);
            case TypeMirrorKind::Primitive:
                if (component == "void" || component == "lambda")
                {
                    ReflectionErrors::raise(ctx.env, Kind::IllegalArgument,
                                            "Array.newInstance: cannot create an array of " + component);
                }
                return;
            case TypeMirrorKind::Interface:
                return;
            case TypeMirrorKind::Promise:
                // MYT-653: no array of the built-in Promise is created reflectively.
                ReflectionErrors::raise(ctx.env, Kind::IllegalArgument,
                                        "Array.newInstance: cannot create an array of " + component);
            }
        }
    }

    Value ArrayAccessor::newInstance(environment::NativeContext& ctx, ReflectionContext& context,
                                     int64_t componentHandle, int64_t length)
    {
        const std::string component = context.canonicalClassName(componentHandle);
        requireComponent(ctx, context, componentHandle, component);
        if (length < 0)
        {
            ReflectionErrors::raise(ctx.env, Kind::IllegalArgument,
                                    "Array size cannot be negative: " + std::to_string(length));
        }
        // As jit_new_array builds one: the element type from the name.
        const value::ValueType elementType = ::types::TypeConversionUtils::stringToValueType(component);
        return std::make_shared<value::NativeArray>(static_cast<size_t>(length), elementType, component);
    }

    int64_t ArrayAccessor::length(environment::NativeContext& ctx, const Value& array)
    {
        requireArray(ctx, array, "getLength");
        return static_cast<int64_t>(lengthOf(array));
    }

    Value ArrayAccessor::read(environment::NativeContext& ctx, const Value& array, int64_t index)
    {
        requireArray(ctx, array, "get");
        requireIndex(ctx, array, index);
        const auto at = static_cast<size_t>(index);
        if (value::isNativeArray(array)) return NativeArrayAccess::loadElement(*value::asNativeArray(array), at);
        if (value::isFlatMultiArray(array)) return NativeArrayAccess::multiArrayElement(value::asFlatMultiArray(array), at);
        return NativeArrayAccess::multiArrayElement(value::asSparseMultiArray(array), at);
    }

    void ArrayAccessor::write(environment::NativeContext& ctx, const Value& array, int64_t index,
                              const Value& newValue)
    {
        requireArray(ctx, array, "set");
        requireIndex(ctx, array, index);
        const auto at = static_cast<size_t>(index);
        const std::string arrayName = ClassMirrors::arrayTypeName(array);
        if (value::isNativeArray(array))
        {
            writeNative(ctx, *value::asNativeArray(array), at, arrayName, newValue);
        }
        else if (value::isFlatMultiArray(array))
        {
            writeMulti(ctx, value::asFlatMultiArray(array), at, arrayName, newValue);
        }
        else
        {
            writeMulti(ctx, value::asSparseMultiArray(array), at, arrayName, newValue);
        }
    }
}
