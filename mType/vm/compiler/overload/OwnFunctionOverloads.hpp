#pragma once
#include "../../../environment/registry/FunctionDefinition.hpp"
#include "../../../value/ParameterType.hpp"
#include <functional>
#include <memory>
#include <vector>

namespace environment::registry
{
    class TypeCatalog;
}

namespace vm::compiler::overload
{
    /**
     * MYT-718: a program may declare a function whose name a linked library's
     * function has. A call in the program goes to the program's own overload
     * when one accepts the arguments; a library's better match must not take
     * it silently. The library's overloads answer the other calls.
     */
    class OwnFunctionOverloads
    {
    public:
        using Overloads = std::vector<std::shared_ptr<runtimeTypes::global::FunctionDefinition>>;
        using ArgumentTypes = std::function<std::vector<value::ParameterType>()>;

        // The overloads a call chooses from. `argumentTypes` is only asked
        // when `overloads` has both the program's and a library's.
        static Overloads forCall(const Overloads& overloads, const ArgumentTypes& argumentTypes,
                                 const ast::SourceLocation& location,
                                 const environment::registry::TypeCatalog& catalog);
    };
}
