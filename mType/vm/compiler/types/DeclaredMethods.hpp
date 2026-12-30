#pragma once
#include <cstddef>
#include <string>
#include <vector>

namespace environment { class Environment; }

namespace vm::compiler::types
{
    /**
     * Whether a type declares or inherits an instance method, by name and
     * argument count. For the compile-time checks of calls whose receiver has
     * no class of its own to resolve them on: interfaces and type parameters.
     */
    class DeclaredMethods
    {
    public:
        // In ascending order: a better answer is greater.
        enum class Result { No, OtherArity, Yes };

        // The class `name` or an ancestor. No for an unknown class.
        static Result byClass(const environment::Environment& env, const std::string& name,
                              const std::string& methodName, size_t argCount);

        // The interface `name` or one it extends. A method of Object that the
        // interface only redeclares does not count as its own.
        static Result byInterface(const environment::Environment& env, const std::string& name,
                                  const std::string& methodName, size_t argCount);

        // Any of a type parameter's bounds, or Object. Yes when a bound is an
        // unknown type, which nothing can be checked against.
        static Result byBounds(const environment::Environment& env, const std::vector<std::string>& bounds,
                               const std::string& methodName, size_t argCount);
    };
}
