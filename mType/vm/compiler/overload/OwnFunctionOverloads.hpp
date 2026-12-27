#pragma once
#include "OverloadResolver.hpp"
#include "../../../environment/registry/FunctionDefinition.hpp"
#include <functional>
#include <memory>
#include <vector>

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
        using Function = runtimeTypes::global::FunctionDefinition;
        using Overloads = std::vector<std::shared_ptr<Function>>;
        using Resolve = std::function<OverloadResolutionResult<Function>(const Overloads&)>;

        // The overloads a call chooses from. `resolve` is what it chooses among
        // some of them, asked only when `overloads` has both the program's and
        // a library's.
        static Overloads forCall(const Overloads& overloads, const Resolve& resolve);
    };
}
