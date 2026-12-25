#include "NumericOperand.hpp"
#include "BoxUnboxing.hpp"
#include "GenericScopeHelper.hpp"
#include "NullableValueCheck.hpp"
#include "../types/OperatorErrorText.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    std::string NumericOperand::boxClass(CompilerContext& ctx, ast::ASTNode* operand, const std::string& symbol)
    {
        const value::ValueType type = dynamic_cast<ast::NullNode*>(operand)
            ? value::ValueType::NULL_TYPE : ctx.typeInference.inferExpressionType(operand);
        const std::string name = type == value::ValueType::OBJECT
            ? ::types::TypeConversionUtils::stripNullable(ctx.typeInference.inferOperandClassName(operand)) : "";
        const types::OperandKind kind = ctx.typeValidator.operandKinds().of(type, name);
        const auto op = symbol == "~" ? token::TokenType::BITWISE_NOT : token::TokenType::MINUS;
        if (!types::OperatorTable::takes(op, kind))
        {
            throw errors::TypeException(
                types::OperatorErrorText::notANumber(symbol, types::TypeValidator::operandText(type, name)),
                operand->getLocation());
        }
        if (name != "Int" && name != "Float")
        {
            return "";
        }
        NullableValueCheck::requireNonNullOperand(ctx, operand, symbol);
        return BoxUnboxing::isLoaded(ctx, name) ? name : "";
    }
}
