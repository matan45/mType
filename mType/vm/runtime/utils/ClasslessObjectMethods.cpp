#include "ClasslessObjectMethods.hpp"
#include "ArrayObjectMethods.hpp"
#include "LambdaObjectMethods.hpp"
#include "PromiseObjectMethods.hpp"
#include "../../../environment/registry/SignatureUtils.hpp"

namespace vm::runtime::utils
{
    bool ClasslessObjectMethods::accepts(const value::Value& receiver) noexcept
    {
        return receiver.tag() == value::ValueType::ARRAY || value::isAnyPromise(receiver) ||
               value::isLambda(receiver);
    }

    bool ClasslessObjectMethods::tryInvoke(const value::Value& receiver,
                                           const std::string& methodName,
                                           std::span<const value::Value> args,
                                           const std::shared_ptr<environment::Environment>& environment,
                                           value::Value& out)
    {
        if (value::isLambda(receiver))
        {
            return LambdaObjectMethods::tryInvoke(receiver, methodName, args, environment, out);
        }
        return value::isAnyPromise(receiver)
                   ? PromiseObjectMethods::tryInvoke(receiver, methodName, args, environment, out)
                   : ArrayObjectMethods::tryInvoke(receiver, methodName, args, environment, out);
    }

    std::string ClasslessObjectMethods::notFoundMessage(const value::Value& receiver, const std::string& methodName)
    {
        if (receiver.tag() == value::ValueType::ARRAY)
        {
            return ArrayObjectMethods::notFoundMessage(methodName);
        }
        return "method '" + runtimeTypes::klass::SignatureUtils::extractSimpleName(methodName) +
               "' not found on " + (value::isLambda(receiver) ? "a lambda" : "Promise");
    }
}
