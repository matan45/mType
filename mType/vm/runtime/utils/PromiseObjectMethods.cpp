#include "PromiseObjectMethods.hpp"
#include "../../../value/HashUtils.hpp"
#include "../../../value/ValueShim.hpp"
#include "../../../environment/registry/SignatureUtils.hpp"
#include "../../../reflection/core/ClassMirrors.hpp"

namespace vm::runtime::utils
{
    std::string PromiseObjectMethods::describe(const value::Value& promise)
    {
        // The inline form is fulfilled by construction.
        if (value::isPromiseInt(promise))
        {
            return "[Promise:fulfilled]";
        }
        const auto& state = value::asPromise(promise);
        if (!state)
        {
            return "null";
        }
        if (state->isFulfilled())
        {
            return "[Promise:fulfilled]";
        }
        return state->isPending() ? "[Promise:pending]" : "[Promise:rejected]";
    }

    int64_t PromiseObjectMethods::hash(const value::Value& promise)
    {
        if (value::isPromiseInt(promise))
        {
            return ::value::hashutils::intHash(value::asPromiseIntValue(promise));
        }
        const auto address = reinterpret_cast<uintptr_t>(value::asPromise(promise).get());
        return ::value::hashutils::intHash(static_cast<int64_t>(address));
    }

    bool PromiseObjectMethods::tryInvoke(const value::Value& promise,
                                         const std::string& methodName,
                                         std::span<const value::Value> args,
                                         const std::shared_ptr<environment::Environment>& environment,
                                         value::Value& out)
    {
        const std::string simpleName = runtimeTypes::klass::SignatureUtils::extractSimpleName(methodName);
        if (simpleName == "toString")
        {
            out = value::Value(describe(promise));
            return true;
        }
        if (simpleName == "getClass")
        {
            out = reflection::ClassMirrors::mirrorOfValue(environment, promise);
            return true;
        }
        if (simpleName == "hashCode")
        {
            out = value::Value(hash(promise));
            return true;
        }
        if (simpleName == "equals")
        {
            out = value::Value(!args.empty() && value::isAnyPromise(args[0]) && args[0] == promise);
            return true;
        }
        return false;
    }
}
