#pragma once
#include <memory>
#include <string>
#include <vector>
#include "CompilerContext.hpp"
#include "../types/TypeArgumentInference.hpp"
#include "../../../ast/ASTNode.hpp"

namespace vm::compiler::visitors
{
    /**
     * The type arguments of a call that does not write them: what its
     * arguments say, then, for what they leave open, what the call is used for.
     */
    class CallTypeArguments
    {
    public:
        struct Call
        {
            std::string kind; // "function", "method" or "constructor", for messages
            std::string name; // as it is written
            const std::vector<std::unique_ptr<ast::ASTNode>>& arguments;
            const ast::SourceLocation& location;
            // Whether a type parameter is left out when nothing but a lambda or
            // an argument of unknown type could bind it: the `R` of
            // `stream.map(x -> x * 2)`.
            bool mayStayOpen = false;
            // The same whatever could bind it: `new K<>()` makes a K of anything.
            bool mayBeUnknown = false;
        };
        using Bindings = types::TypeArgumentInference::Bindings;
        using FunctionMetadata = bytecode::BytecodeProgram::FunctionMetadata;

        // One for every type parameter of `callee`, whose types are in the names
        // of the caller. Throws a TypeException when one is not known, unless the
        // call allows that, or when the arguments and the use disagree.
        static Bindings infer(const CompilerContext& ctx, const Call& call, const FunctionMetadata& callee);

        // MYT-43: throws a TypeException when a type argument, written or
        // inferred, does not satisfy a bound of its type parameter.
        static void requireBounds(const CompilerContext& ctx, const Call& call, const FunctionMetadata& callee,
                                  const Bindings& bindings);
    };
}
