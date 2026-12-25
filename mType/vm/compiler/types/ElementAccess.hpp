#pragma once
#include <string>

namespace environment { class Environment; }

namespace vm::compiler::types
{
    /**
     * Whether `a[i]` can be an element of `a`, by the static type of `a`, and
     * what is reported when it cannot. Shared by the compiler and the language
     * server.
     */
    class ElementAccess
    {
    public:
        // MYT-619: NotArray needs positive evidence, a registered class or
        // interface other than Object: `Object`, a type parameter and an
        // unknown type can all hold an array, so they are Unknown.
        enum class ArrayShape { Array, NotArray, Unknown };
        static ArrayShape shapeOf(const environment::Environment& environment, const std::string& typeName);

        // The error for `a[i]` when `a` is a `typeName`, which has no elements.
        static std::string errorText(const environment::Environment& environment, const std::string& typeName);
    };
}
