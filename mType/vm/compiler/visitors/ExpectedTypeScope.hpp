#pragma once
#include <string>
#include "CompilerContext.hpp"
#include "../../../ast/ASTNode.hpp"
#include "../types/ExpectedTypeContext.hpp"

namespace vm::compiler::visitors
{
    /**
     * Pushes an expected-type context for the compile of one value and pops
     * it on scope exit. An inactive context pushes nothing, so any outer
     * context stays visible exactly as before.
     */
    class ExpectedTypeScope
    {
    public:
        ExpectedTypeScope(CompilerContext& context, const types::ExpectedTypeContext& expected);
        ~ExpectedTypeScope();

        ExpectedTypeScope(const ExpectedTypeScope&) = delete;
        ExpectedTypeScope& operator=(const ExpectedTypeScope&) = delete;

        // MYT-606: the context an array literal needs to be built with the
        // target's element type (`a = [new Dog()]` on an `Animal[] a` builds
        // an Animal[]). Inactive unless `value` is an array literal and
        // `targetType` an array type, so other values compile as before.
        static types::ExpectedTypeContext forArrayLiteral(ast::ASTNode* value, const std::string& targetType);

        // MYT-606: the context for one element of a literal built as
        // `elementType`; inactive for `Object`.
        static types::ExpectedTypeContext forArrayElement(const std::string& elementType);

        // The context for an argument passed to a parameter declared
        // `parameterType`: an object type without type parameters, as call
        // sites always pushed (lambdas need it). MYT-606: for a type such as
        // `T[]`, an array literal still gets the context, so it is never given
        // primitive storage the generic callee could store objects into.
        static types::ExpectedTypeContext forArgument(ast::ASTNode* argument, const std::string& parameterType);

    private:
        CompilerContext& ctx;
        bool pushed;
    };
}
