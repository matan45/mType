#pragma once
#include <memory>
#include <span>
#include <string>
#include "../../../value/ValueType.hpp"

namespace environment { class Environment; }

namespace vm::runtime::utils
{
    /**
     * MYT-654: the Object methods (toString, hashCode, equals, getClass) on an
     * array receiver. An array has no ClassDefinition, so no call on it can be
     * dispatched through a class. The interpreter
     * (ObjectExecutor::invokeClasslessObjectMethod, MYT-282) and the JIT
     * (jit_call_method, jit_call_method_ic) both answer here, so the two tiers
     * give the same result.
     *
     *  - toString: "<element type>[<length>]" ("int[3]"); a multi-dimensional
     *    array shows "array[<first dimension>]".
     *  - hashCode: identity, from the array's bridge (as Java's arrays).
     *  - equals: identity, the same bridge (element-wise comparison is not
     *    Object.equals).
     *  - getClass: the array's Class mirror (MYT-547).
     */
    class ArrayObjectMethods
    {
    public:
        // Returns false, leaving `out` untouched, when `methodName` (simple or
        // class-qualified, "Object::hashCode") is none of the four.
        static bool tryInvoke(const value::Value& array,
                              const std::string& methodName,
                              std::span<const value::Value> args,
                              const std::shared_ptr<environment::Environment>& environment,
                              value::Value& out);

        // The message of the RuntimeException a call of any other method raises.
        static std::string notFoundMessage(const std::string& methodName);
    };
}
