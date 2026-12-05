#include "NullableValueCheck.hpp"
#include "CompilerContext.hpp"
#include "GenericScopeHelper.hpp"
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
        if (!ctx.typeInference.inferExpressionNullable(value))
        {
            return;
        }
        // A primitive cannot be declared `?` (MT-E0005), so that advice is left out.
        const bool primitive = target == "int" || target == "float" || target == "bool" || target == "string";
        throw errors::TypeException(
            "Cannot assign nullable value to non-nullable type '" + target + "'. " +
            (primitive ? std::string("Add a null check first.")
                       : "Add a null check, or use '" + target + "?' to make it nullable."),
            location);
    }
}
