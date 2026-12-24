#pragma once
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include "../../../value/ValueType.hpp"

namespace environment { class Environment; }

namespace vm::runtime::utils
{
    /**
     * MYT-723: Object's methods on a lambda, for ClasslessObjectMethods. A
     * lambda has no ClassDefinition and used to run its body for a call of any
     * name, so `Object o = f; o.toString()` gave the body's result.
     *
     * Only a name qualified with Object ("Object::toString") is answered: a
     * bare one is a method of the interface the lambda implements, which may
     * itself be called toString.
     *
     *  - toString: the text a lambda has in a string concatenation.
     *  - hashCode, equals: identity, as for arrays (ArrayObjectMethods).
     *  - getClass: the lambda's Class mirror.
     */
    class LambdaObjectMethods
    {
    public:
        // Whether a call by this name can be one of Object's methods at all.
        static bool isObjectCall(std::string_view methodName) noexcept
        {
            return methodName.starts_with("Object::");
        }

        // False, leaving `out` untouched, when the call is not one of these.
        static bool tryInvoke(const value::Value& lambda, const std::string& methodName,
                              std::span<const value::Value> args,
                              const std::shared_ptr<environment::Environment>& environment, value::Value& out);
    };
}
