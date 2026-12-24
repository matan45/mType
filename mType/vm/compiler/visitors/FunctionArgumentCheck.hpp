#pragma once
#include <cstddef>
#include <string>
#include <unordered_set>
#include "CompilerContext.hpp"
#include "../../../ast/ASTNode.hpp"

namespace vm::compiler::visitors
{
    /**
     * An argument of a function call against the parameter it is passed to.
     * Methods and constructors have ParameterValidator.
     */
    class FunctionArgumentCheck
    {
    public:
        struct Parameter
        {
            const std::string& functionName;
            size_t position;  // the first one is 1
            std::string type; // as this call binds it, without `?`
            bool nullable;
            // The function's own type parameters: one that is left in `type` is not bound.
            const std::unordered_set<std::string>& typeParameters;
        };

        FunctionArgumentCheck(CompilerContext& context, Parameter parameter);

        // Throws a TypeException when the value does not fit; every branch of
        // a conditional expression is asked (MYT-744).
        void require(ast::ASTNode* argument, const ast::SourceLocation& location) const;

    private:
        CompilerContext& ctx;
        Parameter parameter;

        void requireValue(ast::ASTNode* value, const ast::SourceLocation& location) const;
        void requireNonNull(ast::ASTNode* value, const ast::SourceLocation& location) const;
        void requireReference(ast::ASTNode* value, value::ValueType type, const ast::SourceLocation& location) const;
        void requireClass(ast::ASTNode* value, const ast::SourceLocation& location) const;
        void requirePrimitive(ast::ASTNode* value, value::ValueType type, const ast::SourceLocation& location) const;
        [[noreturn]] void reject(const std::string& actualType, const ast::SourceLocation& location) const;
    };
}
