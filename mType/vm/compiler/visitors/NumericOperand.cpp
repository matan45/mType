#include "NumericOperand.hpp"
#include "BoxUnboxing.hpp"
#include "GenericScopeHelper.hpp"
#include "NullableValueCheck.hpp"
#include "../types/TypeParameterSpelling.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    std::string NumericOperand::boxClass(CompilerContext& ctx, ast::ASTNode* operand, const std::string& symbol)
    {
        const value::ValueType type = ctx.typeInference.inferExpressionType(operand);
        if (type == value::ValueType::INT || type == value::ValueType::FLOAT || type == value::ValueType::VOID)
        {
            return "";
        }
        const std::string name = type == value::ValueType::OBJECT
            ? ::types::TypeConversionUtils::stripNullable(ctx.typeInference.inferExpressionClassName(operand))
            : ::types::TypeConversionUtils::getTypeDisplayName(type);
        if (name.empty() || (types::TypeParameterSpelling::matches(*ctx.env, name) && !isTypeParamInScope(ctx, name)))
        {
            return "";
        }
        if (name != "Int" && name != "Float")
        {
            throw errors::TypeException("The operand of '" + symbol + "' must be a number, not " + name,
                                        operand->getLocation());
        }
        NullableValueCheck::requireNonNullOperand(ctx, operand, symbol);
        return BoxUnboxing::isLoaded(ctx, name) ? name : "";
    }
}
