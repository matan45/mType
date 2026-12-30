#pragma once
#include <string>
#include "../../../value/ValueType.hpp"

namespace environment { class Environment; }

namespace vm::runtime
{
    struct BytecodeLambda;
}

namespace vm::runtime::utils
{
    /**
     * MYT-744: the interface a lambda implements, as casts, `isClassOf` and
     * reflection see it: the type its place asked for when it was compiled,
     * "Fn<Int, T>", with the type parameters of the code that made it bound as
     * they were then. Put together only when somebody asks.
     */
    class LambdaInterface
    {
    public:
        // Empty for a lambda made where only an Object was asked for. A type
        // parameter that nothing binds is an UNKNOWN_TYPE_ARGUMENT.
        static std::string of(const BytecodeLambda& lambda);

        // `lambda isClassOf targetType`.
        static bool isInstance(const value::Value& lambda, const std::string& targetType,
                               const environment::Environment* env);

        // Whether a cast to `targetType` lets it through: like isInstance, but
        // a type argument that is not known proves no mismatch.
        static bool canCast(const value::Value& lambda, const std::string& targetType,
                            const environment::Environment* env);
    };
}
