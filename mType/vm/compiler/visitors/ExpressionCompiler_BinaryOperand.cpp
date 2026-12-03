#include "ExpressionCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include "../../bytecode/OpCode.hpp"
#include "NumericWidening.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        bool isOrderingComparison(token::TokenType op)
        {
            return op == token::TokenType::LESS || op == token::TokenType::GREATER ||
                   op == token::TokenType::LESS_EQUALS || op == token::TokenType::GREATER_EQUALS;
        }
    }

    value::ValueType ExpressionCompiler::operandType(value::ValueType type, const std::string& className,
                                                     token::TokenType op)
    {
        if (isOrderingComparison(op) && type == value::ValueType::OBJECT)
        {
            if (className == "Int")
            {
                return value::ValueType::INT;
            }
            if (className == "Float")
            {
                return value::ValueType::FLOAT;
            }
        }
        return type;
    }

    // Compiles one operand of a non-overloaded binary operator. An ordering
    // comparison unboxes an Int/Float operand. MYT-606: in a comparison or
    // + - * /, an int operand facing a float is widened; MYT-609: so is one
    // unboxed from Int. `otherType` is the other operand's compiled type
    // (operandType).
    void ExpressionCompiler::compileBinaryOperand(ast::ASTNode* operand, value::ValueType type,
                                                  const std::string& className, value::ValueType otherType,
                                                  token::TokenType op)
    {
        operand->accept(ctx.visitor);

        const value::ValueType compiled = operandType(type, className, op);
        if (compiled != type)
        {
            size_t getValueIndex = ctx.program.getConstantPool().addString("getValue");
            ctx.emitter.emitWithLocation(bytecode::OpCode::CALL_METHOD,
                                         static_cast<uint64_t>(getValueIndex),
                                         0u, operand);
        }

        if (NumericWidening::widensMixedOperands(op) && compiled == value::ValueType::INT &&
            otherType == value::ValueType::FLOAT)
        {
            NumericWidening::emitIntToFloat(ctx, operand);
        }
    }
}
