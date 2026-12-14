#pragma once

#include <memory>
#include <string>
#include "../../types/UnifiedType.hpp"

namespace environment
{
    class Environment;
}

namespace reflection
{
    /**
     * @brief MYT-544: the one string-to-type resolver of reflection
     * (Class::forName, ScriptAPI::classOf, type-parameter bounds)
     *
     * Grammar: `base ('<' type (',' type)* '>')? ('[]')*`, whitespace
     * tolerated. `int`, `float`, `bool`, `string` and (MYT-544) `void` are
     * primitives at the top level, `int` to `string` also as an array element
     * ("int[]"); as a type argument they are not types (no boxing: "Class not
     * found: int"). Any other base names a class or an interface; a class
     * wins over an interface of the same name. The result is interned through
     * the class registry's ReifiedTypeRegistry. A class or interface is
     * spelled as a class type: what a name is comes from the registry, not
     * from the UnifiedType kind (interning keys on the canonical string).
     *
     * Unknown and malformed names raise ClassNotFoundException (MYT-541),
     * naming the innermost unknown base ("Class not found: Nope" for
     * "Box<Nope>[]").
     */
    class TypeNameResolver
    {
    public:
        static ::types::UnifiedTypePtr resolve(const std::string& typeName,
                                               const std::shared_ptr<environment::Environment>& env);

        /// Whether `name` (trimmed) is a top-level primitive name forName accepts.
        static bool isPrimitiveName(const std::string& name);
    };
}
