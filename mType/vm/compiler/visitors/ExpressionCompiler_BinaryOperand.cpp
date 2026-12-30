#include "ExpressionCompiler.hpp"
#include "BoxUnboxing.hpp"
#include "NullableValueCheck.hpp"
#include "NumericWidening.hpp"
#include "OpenValueCheck.hpp"
#include "../types/BoxOperatorPlan.hpp"

namespace vm::compiler::visitors
{
    // Converts one operand, just compiled, of a binary operator that is not a
    // box call. A box may be unboxed (types::BoxOperatorPlan::unboxedOperand);
    // in `==` and `!=` null stays null. MYT-606: in a comparison or + - * /,
    // an int operand facing a float is widened; MYT-609: so is one unboxed from
    // Int (INT_TO_FLOAT leaves null alone).
    void ExpressionCompiler::convertBinaryOperand(ast::ASTNode* operand, value::ValueType type,
                                                  value::ValueType compiled, value::ValueType otherCompiled,
                                                  token::TokenType op)
    {
        const bool isEquality = types::OperatorTable::isEquality(op);
        // Beside a string null is a text.
        const bool takesNull = isEquality || (op == token::TokenType::PLUS && otherCompiled == value::ValueType::STRING);
        if (!takesNull)
        {
            NullableValueCheck::requireNonNullOperand(ctx, operand, op);
        }
        if (compiled != type && type == value::ValueType::VOID)
        {
            OpenValueCheck::emit(ctx, compiled, isEquality, operand);
        }
        else if (compiled != type && isEquality)
        {
            BoxUnboxing::emitGetValueOrNull(ctx, operand);
        }
        else if (compiled != type)
        {
            BoxUnboxing::emitGetValue(ctx, operand);
        }

        if (NumericWidening::widensMixedOperands(op) && compiled == value::ValueType::INT &&
            otherCompiled == value::ValueType::FLOAT)
        {
            NumericWidening::emitIntToFloat(ctx, operand);
        }
    }
}
