#pragma once
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include "../../../value/ValueType.hpp"

namespace environment { class Environment; }

namespace vm::runtime::utils
{
    /**
     * MYT-724: the Object methods (toString, hashCode, equals, getClass) on a
     * promise, which has no ClassDefinition to dispatch through. Covers both
     * forms: the heap promise and the inline resolved Promise<Int>.
     *
     *  - toString: the text `print` shows ("[Promise:fulfilled]").
     *  - equals: what `==` answers between promises: identity, and for the
     *    inline form, which has none, the resolved int.
     *  - hashCode: agrees with equals.
     *  - getClass: the built-in Promise class.
     */
    class PromiseObjectMethods
    {
    public:
        // Returns false, leaving `out` untouched, when `methodName` (simple or
        // class-qualified) is none of the four.
        static bool tryInvoke(const value::Value& promise,
                              const std::string& methodName,
                              std::span<const value::Value> args,
                              const std::shared_ptr<environment::Environment>& environment,
                              value::Value& out);

        static std::string describe(const value::Value& promise);
        static int64_t hash(const value::Value& promise);
    };
}
