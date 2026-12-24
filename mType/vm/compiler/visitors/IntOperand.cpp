#include "IntOperand.hpp"
#include <string>
#include "BoxUnboxing.hpp"
#include "NullableValueCheck.hpp"
#include "VoidValueCheck.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    using ::types::TypeConversionUtils;

    void IntOperand::compile(CompilerContext& ctx, ast::ASTNode* operand, const char* role)
    {
        VoidValueCheck::requireValue(ctx, operand);
        const value::ValueType type = ctx.typeInference.inferExpressionType(operand);
        const std::string className =
            type == value::ValueType::OBJECT ? ctx.typeInference.inferExpressionClassName(operand) : "";
        const bool isNull = ctx.typeInference.isEffectivelyNullLiteral(operand);
        // VOID: the type is not known here (requireValue refused a void call).
        const bool isInt = type == value::ValueType::INT || type == value::ValueType::VOID ||
                           TypeConversionUtils::isBoxClassFor(value::ValueType::INT,
                                                              TypeConversionUtils::stripNullable(className));
        if (isNull || !isInt)
        {
            throw errors::TypeException(
                std::string(role) + " must be an int, got " +
                    (isNull ? "null" : className.empty() ? TypeConversionUtils::getTypeDisplayName(type) : className),
                operand->getLocation());
        }
        NullableValueCheck::requireNonNull(ctx, operand, "int", operand->getLocation());
        operand->accept(ctx.visitor);
        BoxUnboxing::unboxTo(ctx, value::ValueType::INT, operand);
    }
}
