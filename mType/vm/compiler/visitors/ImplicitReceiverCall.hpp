#pragma once
#include <memory>
#include <string>
#include <vector>
#include "CompilerContext.hpp"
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
        using Arguments = std::vector<std::unique_ptr<ast::ASTNode>>;

        // Compiles `arguments` for method `name` of `receiverType` ("Crate<Int>")
        // and returns the name the call instruction carries: the overload's
        // ("Crate::put/T"), or `name` when it has no parameters or is unknown.
        static std::string compileArguments(CompilerContext& ctx, overload::OverloadResolutionHelper& overloads,
                                            const std::string& receiverType, const std::string& name,
                                            const Arguments& arguments, const ast::SourceLocation& location);
    };
}
