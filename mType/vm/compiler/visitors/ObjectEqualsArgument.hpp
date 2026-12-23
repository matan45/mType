#pragma once
#include <memory>
#include <string>
#include <vector>
#include "CompilerContext.hpp"
#include "../../../ast/ASTNode.hpp"

namespace vm::compiler::visitors
{
    /**
     * MYT-734: a primitive is no Object, and only its box class (Int, Float,
     * Bool, String) converts to one. `o.equals(5)` on Object's own equals took
     * the int all the same: neither the built-in method nor a generated one has
     * a signature the parameter check reads.
     */
    class ObjectEqualsArgument
    {
    public:
        // Throws when the call is `equals` with one primitive argument and no
        // equals of `receiverType` takes that primitive or its box.
        static void require(CompilerContext& ctx, const std::string& receiverType, const std::string& methodName,
                            const std::vector<std::unique_ptr<ast::ASTNode>>& arguments,
                            const ast::SourceLocation& location);
    };
}
