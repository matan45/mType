#pragma once

#include <cstdint>
#include <memory>
#include "../../value/ValueType.hpp"

namespace environment
{
    class Environment;
}

namespace reflection
{
    class ReflectionContext;

    /**
     * @brief MYT-544: Class.isAssignableFrom and Class.isInstance for every
     * kind of mirror, matching the runtime's isClassOf
     *
     * isAssignableFrom(target, source):
     *  - the same mirror: true;
     *  - a type-parameter target: only itself;
     *  - a type-parameter source: Object, or what one of its bounds is
     *    assignable to;
     *  - primitives: only themselves (no boxing: `int` and `Int` differ);
     *  - arrays: invariant (MYT-137: `Animal[]` does not accept `Dog[]`), and
     *    Object accepts every array;
     *  - Object accepts every interface;
     *  - otherwise the runtime subtype rule (RuntimeSubtypeChecker): the
     *    superclass chain and every interface implemented or extended,
     *    transitively, with closed generics compared by their arguments.
     *
     * isInstance(target, value): null is never an instance; a type parameter
     * tests each bound; everything else is the INSTANCEOF opcode's own test
     * (TypeExecutor::checkInstanceOfByName), so `5` is an instance of `int`
     * and `Int` and not of `Object`, and a value object of its class.
     */
    class Assignability
    {
    public:
        static bool isAssignableFrom(ReflectionContext& context, int64_t target, int64_t source,
                                     const std::shared_ptr<environment::Environment>& env);

        static bool isInstance(ReflectionContext& context, int64_t target, const value::Value& value,
                               const std::shared_ptr<environment::Environment>& env);
    };
}
