#pragma once
#include <string>
#include "CompilerContext.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../overload/OverloadResolutionHelper.hpp"

namespace vm::compiler::visitors
{
    /**
     * MYT-721: the arguments of a method call whose receiver is `this` without
     * being written as one: `super.m(...)`, and `m(...)` for the class's own
     * instance method. The overload is chosen and the arguments are checked,
     * boxed, unboxed and widened as for `x.m(...)`. These calls checked
     * nothing, and took the first overload with that many parameters.
     */
    class ImplicitReceiverCall
    {
    public:
        // Compiles the arguments of `call`, a method of `receiverType`
        // ("Crate<Int>"), and stages its type arguments. Returns the name the
        // call instruction carries: the overload's ("Crate::put/T"), or the
        // method's own when it has no parameters or is unknown.
        static std::string compileArguments(CompilerContext& ctx, overload::OverloadResolutionHelper& overloads,
                                            const std::string& receiverType, ast::MethodCallNode& call);
    };
}
