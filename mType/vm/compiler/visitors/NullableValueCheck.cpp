#include "NullableValueCheck.hpp"
#include "CompilerContext.hpp"
#include "GenericScopeHelper.hpp"
#include "../types/NullableSpelling.hpp"
#include "../types/OperatorErrorText.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    void NullableValueCheck::requireNonNull(CompilerContext& ctx, ast::ASTNode* value,
                                            const std::string& targetTypeName,
                                            const ast::SourceLocation& location)
    {
        // A literal null has its own message (TypeValidator::validateAssignment).
        if (!value || types::TypeInferenceEngine::isEffectivelyNullLiteral(value))
        {
            return;
        }
        const std::string target = ::types::TypeConversionUtils::stripNullable(targetTypeName);
        // MYT-280: a slot typed by a type parameter that may be instantiated
        // nullable (`T item`, T unbound) holds null legally.
        if (typeParamInScopeMayBeNullable(ctx, target))
        {
            return;
        }
        if (ctx.typeInference.inferExpressionNullable(value))
        {
            reject(target, location);
        }
    }

    void NullableValueCheck::requireNonNullElement(CompilerContext& ctx, ast::ASTNode* value,
                                                   const std::string& elementTypeName,
                                                   const ast::SourceLocation& location)
    {
        const bool isNull = types::TypeInferenceEngine::isEffectivelyNullLiteral(value);
        if (typeParamInScopeMayBeNullable(ctx, elementTypeName) ||
            (!isNull && !ctx.typeInference.inferExpressionNullable(value)))
        {
            return;
        }
        const bool primitive = types::NullableSpelling::isPrimitive(elementTypeName);
        if (!isNull && primitive)
        {
            reject(elementTypeName, location);
        }
        const std::string array = types::NullableSpelling::ofArray(elementTypeName);
        if (!isNull)
        {
            throw errors::TypeException("Cannot assign nullable value to non-nullable type '" + elementTypeName +
                                            "'. Add a null check, or declare the array as " + array + ".",
                                        location);
        }
        throw errors::TypeException(
            primitive ? "Cannot assign null to primitive type '" + elementTypeName +
                            "'. Use the box type and declare the array as " + array + "."
                      : "Cannot assign null to non-nullable type '" + elementTypeName + "'. Declare the array as " +
                            array + " to allow null.",
            location);
    }

    void NullableValueCheck::requireNonNullOperand(CompilerContext& ctx, ast::ASTNode* operand, token::TokenType op)
    {
        requireNonNullOperand(ctx, operand, types::TypeValidator::binaryOperatorText(op));
    }

    void NullableValueCheck::requireNonNullOperand(CompilerContext& ctx, ast::ASTNode* operand,
                                                   const std::string& symbol)
    {
        if (ctx.typeInference.inferExpressionNullable(operand))
        {
            throw errors::TypeException(types::OperatorErrorText::mayBeNull(symbol), operand->getLocation());
        }
    }

    void NullableValueCheck::requireNonNullType(CompilerContext& ctx, const std::string& valueTypeName,
                                                const std::string& targetTypeName,
                                                const ast::SourceLocation& location)
    {
        if (::types::TypeConversionUtils::isNullableType(valueTypeName) &&
            !typeParamInScopeMayBeNullable(ctx, targetTypeName))
        {
            reject(targetTypeName, location);
        }
    }

    void NullableValueCheck::reject(const std::string& target, const ast::SourceLocation& location)
    {
        // A primitive cannot be declared `?` (MT-E0005), so that advice is left out.
        const bool primitive = types::NullableSpelling::isPrimitive(target);
        throw errors::TypeException(
            "Cannot assign nullable value to non-nullable type '" + target + "'. " +
            (primitive ? std::string("Add a null check first.")
                       : "Add a null check, or use '" + target + "?' to make it nullable."),
            location);
    }
}
