#pragma once
#include <span>
#include <string>
#include "../../../value/ValueType.hpp"

namespace vm::runtime::utils
{
    /**
     * MYT-723: Object's methods (toString, hashCode, equals) on a lambda. A
     * lambda has no ClassDefinition and used to run its body for a call of any
     * name, so `Object o = f; o.toString()` gave the body's result. The
     * interpreter (ObjectExecutor::handleCallMethod) and the JIT
     * (jit_call_method, jit_call_method_ic) both ask here first.
     *
     * Only a name qualified with Object ("Object::toString") is answered: a
     * bare one is a method of the interface the lambda implements, which may
     * itself be called toString.
     *
     *  - toString: the text a lambda has in a string concatenation.
     *  - hashCode, equals: identity, as for arrays (ArrayObjectMethods).
     */
    class LambdaObjectMethods
    {
    public:
        // False, leaving `out` untouched, when the call is not one of these.
        static bool tryInvoke(const value::Value& lambda, const std::string& methodName,
                              std::span<const value::Value> args, value::Value& out);
    };
}
