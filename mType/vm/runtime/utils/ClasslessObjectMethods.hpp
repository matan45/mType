#pragma once
#include <memory>
#include <span>
#include <string>
#include "../../../value/ValueType.hpp"

namespace environment { class Environment; }

namespace vm::runtime::utils
{
    /**
     * MYT-724: Object's methods on a value that is an Object but has no
     * ClassDefinition: an array (ArrayObjectMethods), a promise
     * (PromiseObjectMethods) or a lambda (LambdaObjectMethods). The
     * interpreter, the JIT and Method.invoke all ask here, so they agree on
     * which values these are and what they answer.
     *
     * A lambda answers only a name qualified with Object ("Object::toString"):
     * a bare one is the method of its interface, which runs the body.
     */
    class ClasslessObjectMethods
    {
    public:
        static bool accepts(const value::Value& receiver) noexcept;

        // Returns false, leaving `out` untouched, when `methodName` is not one
        // of Object's methods. `receiver` must be one `accepts` takes.
        static bool tryInvoke(const value::Value& receiver,
                              const std::string& methodName,
                              std::span<const value::Value> args,
                              const std::shared_ptr<environment::Environment>& environment,
                              value::Value& out);

        // The message of the RuntimeException a call of any other method raises.
        static std::string notFoundMessage(const value::Value& receiver, const std::string& methodName);
    };
}
