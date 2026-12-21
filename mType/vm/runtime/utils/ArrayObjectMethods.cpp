#include "ArrayObjectMethods.hpp"
#include <cstddef>
#include <cstdint>
#include "../../../value/ValueShim.hpp"
#include "../../../environment/registry/SignatureUtils.hpp"
#include "../../../reflection/core/ClassMirrors.hpp"

namespace vm::runtime::utils
{
    namespace
    {
        // "int[3]". NativeArray exposes its element type name; FlatMultiArray,
        // SparseMultiArray and FlatMultiObjectArray show "array" until they
        // grow an accessor.
        std::string describe(const value::Value& array)
        {
            std::string elementName = "array";
            size_t length = 0;
            if (value::isNativeArray(array))
            {
                const auto& native = value::asNativeArray(array);
                elementName = native->getElementTypeName();
                length = native->size();
            }
            else if (value::isFlatMultiArray(array))
            {
                length = value::asFlatMultiArray(array)->size();
            }
            else if (value::isSparseMultiArray(array))
            {
                length = value::asSparseMultiArray(array)->size();
            }
            return elementName + "[" + std::to_string(length) + "]";
        }

        // Identity hash from the bridge pointer. The high bit is masked so the
        // conversion to int64_t is well defined above INT64_MAX.
        int64_t identityHash(const value::Value& array)
        {
            constexpr uintptr_t kSignMask = static_cast<uintptr_t>(0x7FFFFFFFFFFFFFFFULL);
            const auto address = reinterpret_cast<uintptr_t>(array.rawBridge());
            return static_cast<int64_t>(address & kSignMask);
        }
    }

    bool ArrayObjectMethods::tryInvoke(const value::Value& array,
                                       const std::string& methodName,
                                       std::span<const value::Value> args,
                                       const std::shared_ptr<environment::Environment>& environment,
                                       value::Value& out)
    {
        const std::string simpleName = runtimeTypes::klass::SignatureUtils::extractSimpleName(methodName);
        if (simpleName == "toString")
        {
            out = value::Value(describe(array));
            return true;
        }
        if (simpleName == "getClass")
        {
            out = reflection::ClassMirrors::mirrorOfValue(environment, array);
            return true;
        }
        if (simpleName == "hashCode")
        {
            out = value::Value(identityHash(array));
            return true;
        }
        if (simpleName == "equals")
        {
            const bool same = !args.empty() && args[0].tag() == value::ValueType::ARRAY &&
                              args[0].rawBridge() == array.rawBridge();
            out = value::Value(same);
            return true;
        }
        return false;
    }

    std::string ArrayObjectMethods::notFoundMessage(const std::string& methodName)
    {
        return "method '" + runtimeTypes::klass::SignatureUtils::extractSimpleName(methodName) +
               "' not found on array";
    }
}
