#pragma once
#include "CompilerContext.hpp"
#include "../../../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/expressions/CastExpression.hpp"
#include "../../../ast/nodes/expressions/InstanceOfExpression.hpp"
#include "../../../value/ValueType.hpp"

namespace vm::compiler::visitors
{
    // Forward declarations
    class LiteralCompiler;
    class ArrayCompiler;

    /**
     * Compiles expression nodes to bytecode
     * Handles: binary ops, unary ops, ternary ops, variables, casts, instanceof
     */
    class ExpressionCompiler
    {
    public:
        ExpressionCompiler(CompilerContext& context,
                          LiteralCompiler& literalComp,
                          ArrayCompiler& arrayComp);
        ~ExpressionCompiler() = default;

        value::Value compileBinaryOp(ast::BinaryOpNode* node);
        value::Value compileUnaryOp(ast::UnaryOpNode* node);
        value::Value compileTernaryOp(ast::TernaryOpNode* node);
        value::Value compileVariable(ast::VariableNode* node);
        value::Value compileCast(ast::CastExpression* node);
        value::Value compileInstanceOf(ast::InstanceOfExpression* node);

    private:
        CompilerContext& ctx;
        LiteralCompiler& literalCompiler;
        ArrayCompiler& arrayCompiler;

        bool tryEmitOperatorOverloading(ast::BinaryOpNode* node,
                                       ast::ASTNode* left,
                                       ast::ASTNode* right,
                                       token::TokenType op);

        // MYT-609: the type a binary operand has once compiled: an ordering
        // comparison unboxes an Int/Float operand to the int or float.
        // MYT-611: `==` / `!=` unbox a box that faces its own primitive
        // (`otherType` is the other operand's static type).
        static value::ValueType operandType(value::ValueType type, const std::string& className,
                                            value::ValueType otherType, token::TokenType op);
        // `compiled` is the operand's operandType; `otherCompiled` the other's.
        void compileBinaryOperand(ast::ASTNode* operand, value::ValueType type,
                                  value::ValueType compiled, value::ValueType otherCompiled,
                                  token::TokenType op);

        // Flattens PLUS chains into a single STRING_BUILD when any operand is a string.
        bool tryEmitStringBuild(ast::BinaryOpNode* node);
        void flattenStringConcat(ast::ASTNode* node, std::vector<ast::ASTNode*>& segments);
    };
}
