#pragma once

#include <cstdint>
#include <memory>
#include <string>

namespace environment
{
    class Environment;
}

namespace reflection
{
    class ReflectionContext;

    /**
     * @brief MYT-543: the class handle of a type name, as Class::forName
     * resolves it
     *
     * Accepts "Box", "Box<Int>", "Map<String, List<Int>>", "Num[]",
     * "Box<Int>[]" (whitespace tolerated). An array type gets an array
     * mirror, a parameterized type a closed handle distinct from the open
     * one, any other name the open handle. Unknown and malformed names raise
     * ClassNotFoundException (MYT-541). Shared by __reflect_forName and
     * ScriptAPI (getClass, classOf), so both see the same handles.
     */
    class ClassNameResolver
    {
    public:
        static int64_t resolve(ReflectionContext& context, const std::shared_ptr<environment::Environment>& env,
                               const std::string& typeName);
    };
}
