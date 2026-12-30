#pragma once
#include <string>
#include "CompilerContext.hpp"
#include "../../../ast/ASTNode.hpp"

namespace vm::compiler::visitors
{
    /**
     * A returned value against the declared result of the function, or of the
     * method that a lambda implements.
     */
    class ReturnValueCheck
    {
    public:
        struct Target
        {
            std::string declared; // without `?`
            std::string value;    // the X of a Promise<X> in an async function, else `declared`
            bool nullable;
        };

        ReturnValueCheck(CompilerContext& context, Target target);

        // Throws a TypeException when the value does not fit; every branch of
        // a conditional expression is asked (MYT-744).
        void require(ast::ASTNode* returned, const ast::SourceLocation& location) const;

        static value::ValueType valueTypeOf(const std::string& typeName);

    private:
        CompilerContext& ctx;
        Target target;

        void requireValue(ast::ASTNode* value, const ast::SourceLocation& location) const;
        void requireNonNull(ast::ASTNode* value, const ast::SourceLocation& location) const;
        // Throws when `value` is known not to be a Promise, where the frame has
        // to return one and is not async.
        void requirePromise(ast::ASTNode* value, const ast::SourceLocation& location) const;
        void requireAssignable(ast::ASTNode* value, value::ValueType type, const ast::SourceLocation& location) const;
        // Whether a value of another kind becomes the declared type: an int a
        // float, a primitive its box, a box its primitive, an array an Object.
        bool isConverted(ast::ASTNode* value, value::ValueType type) const;
    };
}
