#include "ArrayOperand.hpp"
#include <string>
#include "GenericScopeHelper.hpp"
#include "../types/BoxOperatorPlan.hpp"
#include "../types/ElementAccess.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    using ::types::TypeConversionUtils;

    namespace
    {
        // The type of `operand` when it cannot be an array, else "".
        std::string typeWithoutElements(const CompilerContext& ctx, ast::ASTNode* operand)
        {
            const std::string className =
                TypeConversionUtils::stripNullable(ctx.typeInference.inferExpressionClassName(operand));
            const value::ValueType type = ctx.typeInference.inferExpressionType(operand);
            if (!types::boxOfPrimitive(type).empty())
            {
                return TypeConversionUtils::getTypeDisplayName(type);
            }
            const bool isArray = ctx.typeInference.staticArrayShape(operand) !=
                                 types::ElementAccess::ArrayShape::NotArray;
            return isArray || isTypeParamInScope(ctx, className) ? "" : className;
        }
    }

    void ArrayOperand::compile(CompilerContext& ctx, ast::ASTNode* operand)
    {
        const std::string typeName = typeWithoutElements(ctx, operand);
        if (!typeName.empty())
        {
            throw errors::TypeException(types::ElementAccess::errorText(*ctx.env, typeName), operand->getLocation());
        }
        if (ctx.typeInference.inferExpressionNullable(operand))
        {
            throw errors::TypeException("Cannot index an array that may be null. Add a null check "
                                        "(if (x != null) { ... }) or change its declared type to non-nullable.",
                                        operand->getLocation());
        }
        operand->accept(ctx.visitor);
    }
}
