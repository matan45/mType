#pragma once
#include <string>

namespace environment { class Environment; }

namespace vm::compiler::types
{
    /**
     * The spelling of a type parameter outside the scope that declares it: one
     * capital letter that names no class or interface. With a class `P`
     * declared, `P` is that class. Where the scope is known, ask that first
     * (isTypeParamInScope).
     */
    class TypeParameterSpelling
    {
    public:
        static bool matches(const environment::Environment& environment, const std::string& name);

        // Whether any name in the type is one: "T", "T[]", "Map<K, List<V>>".
        static bool isIn(const environment::Environment& environment, const std::string& typeName);
    };
}
