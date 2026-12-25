#pragma once
#include <string>
#include <vector>
#include "CompilerContext.hpp"
#include "ConcatSegments.hpp"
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
        void compileBranch(ast::ASTNode* branch, const std::vector<std::string>& nonNull, const std::string& type);

        CompilerContext& ctx;
        LiteralCompiler& literalCompiler;
        ArrayCompiler& arrayCompiler;

        bool tryEmitOperatorOverloading(ast::BinaryOpNode* node,
                                       ast::ASTNode* left,
                                       ast::ASTNode* right,
                                       token::TokenType op);

        // MYT-744: whether `operand` has an interface type that is a `target`
        // anyway. Such a cast has nothing to check, and would refuse a lambda
        // that was made for no interface (reflection passes those on).
        bool isInterfaceUpcast(ast::ASTNode* operand, const std::string& target) const;

        // Boxes the primitive literal just compiled into `boxClass`.
        void emitBoxLiteral(const std::string& boxClass, ast::ASTNode* literal);
        value::Value compileShortCircuit(ast::BinaryOpNode* node, value::ValueType leftType,
                                         const std::string& leftClassName);
        value::Value compilePrimitiveBinaryOp(ast::BinaryOpNode* node, value::ValueType leftType,
                                              const std::string& leftClassName, value::ValueType rightType,
                                              const std::string& rightClassName);
        // `compiled` is the operand's type once compiled
        // (types::BoxOperatorPlan::unboxedOperand); `otherCompiled` the other's.
        void convertBinaryOperand(ast::ASTNode* operand, value::ValueType type,
                                  value::ValueType compiled, value::ValueType otherCompiled,
                                  token::TokenType op);

        void compileSegment(const ConcatSegment& segment);
        void emitConcatenation(const std::vector<ConcatSegment>& segments, ast::ASTNode* node);
        // Flattens PLUS chains into a single STRING_BUILD when any operand is a string.
        bool tryEmitStringBuild(ast::BinaryOpNode* node);
        void flattenStringConcat(ast::ASTNode* node, std::vector<ast::ASTNode*>& segments);

        // Compiles a left operand. Ends the chain's kept inferences unless the
        // operand is the next operation of the chain.
        void compileLeftOperand(ast::ASTNode* left);
    };
}
