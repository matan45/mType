#pragma once
#include <string>
#include "../../../ast/ASTNode.hpp"
#include "../../../token/TokenType.hpp"

namespace vm::compiler::visitors
{
    struct CompilerContext;

    /**
     * MYT-624: a value that may be null cannot be stored where null is not
     * allowed: a variable or a field declared without `?`. Only a literal
     * `null` was rejected there, so `Int b = a;` (with `Int? a`) and
     * `Int x = maybe();` (declared to return `Int?`) compiled and failed at
     * the first use. A value narrowed by a null check is not nullable
     * (TypeInferenceEngine::inferExpressionNullable), so
     * `if (a != null) { Int b = a; }` compiles.
     *
     * Arguments and return values have their own checks with the same rule
     * (ParameterValidator, FunctionCompiler::validateReturnType).
     */
    class NullableValueCheck
    {
    public:
        // Throws a TypeException when `value` may be null. `targetTypeName`
        // is the declared type of the slot, which was declared without `?`.
        static void requireNonNull(CompilerContext& ctx, ast::ASTNode* value,
                                   const std::string& targetTypeName,
                                   const ast::SourceLocation& location);

        // The same for `array[i] = value`, a literal null too. What takes null
        // is then the element of the array: the array is an `Apple?[]`.
        static void requireNonNullElement(CompilerContext& ctx, ast::ASTNode* value,
                                          const std::string& elementTypeName, const ast::SourceLocation& location);

        // Throws a TypeException when `operand` may be null: for the operators
        // that read its value, every binary one but `==`, `!=` and the `+` of a
        // string.
        static void requireNonNullOperand(CompilerContext& ctx, ast::ASTNode* operand, token::TokenType op);
        // The same for an operator given as it is written: "!", "++".
        static void requireNonNullOperand(CompilerContext& ctx, ast::ASTNode* operand, const std::string& symbol);

        // The same for a value known by its type: `valueTypeName` is nullable.
        static void requireNonNullType(CompilerContext& ctx, const std::string& valueTypeName,
                                       const std::string& targetTypeName, const ast::SourceLocation& location);

    private:
        [[noreturn]] static void reject(const std::string& target, const ast::SourceLocation& location);
    };
}
