#pragma once

#include <cstddef>
#include <string>
#include "../../../constants/StdlibContract.hpp"

namespace environment
{
    class Environment;
}

namespace vm::compiler::types
{
    /**
     * @brief MYT-659: lib/reflect's one-line wrappers without their frame
     *
     * `m.invoke(receiver, args)` on a receiver whose static type is
     * lib/reflect's Method (likewise Field.get / Field.set and
     * Constructor.newInstance: constants::stdlib::reflect::FORWARDERS)
     * compiles to `CALL <native>` with the receiver as its first argument,
     * after every check of an instance call (overload, arguments, nullable
     * receiver, `?.`). The wrapper's own frame was about a third of a
     * reflective call (MYT-560). The wrappers are final, so no override is
     * skipped, and the natives raise the NullPointerException a method call
     * on null raises. A receiver of any other static type (Object, an
     * interface, a type parameter) keeps the method call, which runs the
     * wrapper.
     */
    class ReflectForwarderIntrinsic
    {
    public:
        /// The forwarder the call compiles to, or null. `receiverClassName`
        /// is the receiver's static class without `?` or type arguments and
        /// `callName` the resolved (possibly mangled) call name.
        static const constants::stdlib::reflect::NativeForwarder* match(
            const environment::Environment& env, const std::string& receiverClassName,
            const std::string& methodName, const std::string& callName, std::size_t argCount,
            bool hasTypeArguments);
    };
}
