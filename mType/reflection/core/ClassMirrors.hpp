#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include "../../types/UnifiedType.hpp"
#include "../../value/ValueType.hpp"

namespace environment
{
    class Environment;
}

namespace reflection
{
    class ReflectionContext;
    struct TypeScope;

    /**
     * @brief MYT-547: the canonical Class mirror of a value's runtime type,
     * and of a static type
     *
     * getClass() compiles to the native __reflect_getClassMirror, which asks
     * here; so do the paths that still reach getClass by name (a reflective
     * Method.invoke of Object.getClass, bytecode compiled before MYT-547,
     * ScriptAPI::getClass). One answer for every receiver kind:
     *  - an object (heap or stack-promoted): its class, closed with its type
     *    arguments when it has them (`new Box<Int>(..)` -> Box<Int>);
     *  - a value object: likewise;
     *  - a raw int / float / bool / string: the box class (Int, Float, Bool,
     *    String), as a method call on the value dispatches to it; the
     *    primitive's own mirror when the box class is not loaded;
     *  - an array: its array mirror ("int[]", "Animal[]", "int[][]");
     *  - a lambda: the one "lambda" mirror (lambdas do not record the
     *    interface they implement).
     * Anything else (null, a promise, ...) raises IllegalArgumentException
     * (catchable).
     */
    class ClassMirrors
    {
    public:
        static int64_t handleOfValue(ReflectionContext& context,
                                     const std::shared_ptr<environment::Environment>& env,
                                     const value::Value& value);

        /// What getClass() answers. An object whose class was unloaded raises
        /// IllegalStateException (MYT-745).
        static value::Value mirrorOfValue(ReflectionContext& context,
                                          const std::shared_ptr<environment::Environment>& env,
                                          const value::Value& value);

        static value::Value mirrorOfValue(const std::shared_ptr<environment::Environment>& env,
                                          const value::Value& value);

        /// The mirror of a static type (MYT-43's T::class / LOAD_CLASS_OBJECT).
        static value::Value mirrorFor(const std::shared_ptr<environment::Environment>& env,
                                      const ::types::UnifiedTypePtr& type, const TypeScope* scope = nullptr);

        /// The mirror of a type name, as Class::forName resolves it.
        static value::Value mirrorFor(const std::shared_ptr<environment::Environment>& env,
                                      const std::string& typeName);

        /// The runtime type name of an array ("int[]", "Animal[][]") as far as it
        /// is known (a Box[] where nothing bound the T of Box<T>); empty when the
        /// array's element type cannot be told.
        static std::string arrayTypeName(const value::Value& array);
    };
}
