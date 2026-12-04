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

        bool isEquality(token::TokenType op)
        {
            return op == token::TokenType::EQUALS || op == token::TokenType::NOT_EQUALS;
        }
    }

    value::ValueType ExpressionCompiler::operandType(value::ValueType type, const std::string& className,
                                                     value::ValueType otherType, token::TokenType op)
    {
        if (type != value::ValueType::OBJECT)
        {
            return type;
        }
        const bool otherIsNumber = otherType == value::ValueType::INT || otherType == value::ValueType::FLOAT;
        if (isOrderingComparison(op) || (isEquality(op) && otherIsNumber))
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
        // MYT-611: `flag == b` and `name == s`, a box against its primitive.
        if (isEquality(op))
        {
            if (className == "Bool" && otherType == value::ValueType::BOOL)
            {
                return value::ValueType::BOOL;
            }
            if (className == "String" && otherType == value::ValueType::STRING)
            {
                return value::ValueType::STRING;
            }
        }
        return type;
    }

    // Compiles one operand of a non-overloaded binary operator. A comparison
    // unboxes a box operand (operandType). MYT-606: in a comparison or
    // + - * /, an int operand facing a float is widened; MYT-609: so is one
    // unboxed from Int.
    void ExpressionCompiler::compileBinaryOperand(ast::ASTNode* operand, value::ValueType type,
                                                  value::ValueType compiled, value::ValueType otherCompiled,
                                                  token::TokenType op)
    {
        operand->accept(ctx.visitor);

        if (compiled != type)
        {
            size_t getValueIndex = ctx.program.getConstantPool().addString("getValue");
            ctx.emitter.emitWithLocation(bytecode::OpCode::CALL_METHOD,
                                         static_cast<uint64_t>(getValueIndex),
                                         0u, operand);
        }

        if (NumericWidening::widensMixedOperands(op) && compiled == value::ValueType::INT &&
            otherCompiled == value::ValueType::FLOAT)
        {
            NumericWidening::emitIntToFloat(ctx, operand);
        }
    }
}
