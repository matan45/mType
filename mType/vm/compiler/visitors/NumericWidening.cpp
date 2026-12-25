#include "NumericWidening.hpp"
#include <cstddef>
#include <cstdint>
#include "../../bytecode/OpCode.hpp"
#include "../../../ast/nodes/expressions/IntegerNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    void NumericWidening::widenTo(CompilerContext& ctx, value::ValueType targetType, ast::ASTNode* value)
    {
        if (targetType != value::ValueType::FLOAT || !value)
        {
            return;
        }
        const value::ValueType valueType = ctx.typeInference.inferExpressionType(value);
        if (valueType == value::ValueType::INT || valueType == value::ValueType::VOID)
        {
            emitIntToFloat(ctx, value);
        }
    }

    void NumericWidening::widenTo(CompilerContext& ctx, const std::string& targetTypeName, ast::ASTNode* value)
    {
        std::string baseName = targetTypeName;
        if (!baseName.empty() && baseName.back() == '?')
        {
            baseName.pop_back();
        }
        widenTo(ctx, ::types::TypeConversionUtils::stringToValueType(baseName), value);
    }

    void NumericWidening::emitIntToFloat(CompilerContext& ctx, ast::ASTNode* value)
    {
        if (tryRewriteIntLiteral(ctx, value))
        {
            return;
        }
        ctx.emitter.emitWithLocation(bytecode::OpCode::INT_TO_FLOAT, value);
    }

    bool NumericWidening::widensMixedOperands(token::TokenType op)
    {
        switch (op)
        {
        case token::TokenType::LESS:
        case token::TokenType::GREATER:
        case token::TokenType::LESS_EQUALS:
        case token::TokenType::GREATER_EQUALS:
        case token::TokenType::EQUALS:
        case token::TokenType::NOT_EQUALS:
        case token::TokenType::PLUS:
        case token::TokenType::MINUS:
        case token::TokenType::MULTIPLY:
        case token::TokenType::DIVIDE:
        case token::TokenType::MODULO:
            return true;
        default:
            return false;
        }
    }

    bool NumericWidening::isMixedIntFloat(value::ValueType left, value::ValueType right)
    {
        return (left == value::ValueType::INT && right == value::ValueType::FLOAT) ||
               (left == value::ValueType::FLOAT && right == value::ValueType::INT);
    }

    bool NumericWidening::tryRewriteIntLiteral(CompilerContext& ctx, ast::ASTNode* value)
    {
        // Only a lone literal: its compile is exactly one PUSH_INT. Rewriting
        // "the last PUSH_INT" without this check would convert just one branch
        // of `c ? 1 : 2`.
        auto* literal = dynamic_cast<ast::IntegerNode*>(value);
        const size_t count = ctx.program.getInstructionCount();
        if (!literal || count == 0)
        {
            return false;
        }
        auto& last = ctx.program.getMutableInstruction(count - 1);
        if (last.opcode != bytecode::OpCode::PUSH_INT || last.numOperands() != 1)
        {
            return false;
        }
        const size_t floatIndex = ctx.program.getConstantPool().addFloat(
            static_cast<double>(literal->getValue()));
        last.opcode = bytecode::OpCode::PUSH_FLOAT;
        last.setOperand0(static_cast<uint64_t>(floatIndex));
        return true;
    }
}
