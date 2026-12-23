#include "LambdaObjectMethods.hpp"
#include <cstdint>
#include <string_view>
#include "ValueConcat.hpp"
#include "../../../environment/registry/SignatureUtils.hpp"
#include "../../../reflection/core/ClassMirrors.hpp"
#include "../../../value/ValueShim.hpp"

namespace vm::runtime::utils
{
    namespace
    {
        constexpr std::string_view OBJECT_SCOPE = "Object::";

        // The high bit is masked so the conversion to int64_t is well defined.
        int64_t identityHash(const value::Value& lambda)
        {
            constexpr uintptr_t kSignMask = static_cast<uintptr_t>(0x7FFFFFFFFFFFFFFFULL);
            return static_cast<int64_t>(reinterpret_cast<uintptr_t>(value::asLambda(lambda).get()) & kSignMask);
        }
    }

    bool LambdaObjectMethods::tryInvoke(const value::Value& lambda, const std::string& methodName,
                                        std::span<const value::Value> args,
                                        const std::shared_ptr<environment::Environment>& environment,
                                        value::Value& out)
    {
        if (!std::string_view(methodName).starts_with(OBJECT_SCOPE))
        {
            return false;
        }
        const std::string simpleName = runtimeTypes::klass::SignatureUtils::extractSimpleName(methodName);
        if (simpleName == "toString" && args.empty())
        {
            out = value::Value(ValueConcat::toString(lambda));
            return true;
        }
        if (simpleName == "hashCode" && args.empty())
        {
            out = value::Value(identityHash(lambda));
            return true;
        }
        if (simpleName == "getClass" && args.empty())
        {
            out = reflection::ClassMirrors::mirrorOfValue(environment, lambda);
            return true;
        }
        if (simpleName == "equals" && args.size() == 1)
        {
            const bool same = value::isLambda(args[0]) &&
                              value::asLambda(args[0]).get() == value::asLambda(lambda).get();
            out = value::Value(same);
            return true;
        }
        return false;
    }
}
