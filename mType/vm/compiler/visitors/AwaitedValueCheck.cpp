#include "AwaitedValueCheck.hpp"
#include <string>
#include "CompilerContext.hpp"
#include "ConditionalBranches.hpp"
#include "GenericScopeHelper.hpp"
#include "../types/OperatorErrorText.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    using ::types::TypeConversionUtils;
    using types::TypeValidator;

    namespace
    {
        // A `T` can stand for a promise, and a name that is no class here is
        // another declaration's type parameter.
        bool isKnown(const CompilerContext& ctx, value::ValueType type, const std::string& className)
        {
            if (type != value::ValueType::OBJECT)
            {
                return type == value::ValueType::INT || type == value::ValueType::FLOAT ||
                       type == value::ValueType::BOOL || type == value::ValueType::STRING ||
                       type == value::ValueType::ARRAY;
            }
            const std::string name = TypeConversionUtils::extractBaseTypeName(className);
            return !isTypeParamInScope(ctx, name) && (ctx.env->findClass(name) || ctx.env->findInterface(name));
        }
    }

    void AwaitedValueCheck::require(CompilerContext& ctx, ast::ASTNode* awaited)
    {
        ConditionalBranches::forEach(ctx, awaited, awaited->getLocation(), [&ctx](ast::ASTNode* value, const auto& place) {
            requirePromise(ctx, value, place);
        });
    }

    void AwaitedValueCheck::requirePromise(CompilerContext& ctx, ast::ASTNode* value,
                                           const ast::SourceLocation& location)
    {
        const value::ValueType type = ctx.typeInference.inferExpressionType(value);
        const std::string className = TypeConversionUtils::stripNullable(ctx.typeInference.inferExpressionClassName(value));
        // An async function gives the built-in promise also in a program that
        // declares a class Promise, so the name is enough.
        if (isKnown(ctx, type, className) && !::types::BuiltinPromise::isInstanceOf(className, nullptr))
        {
            throw errors::TypeException(
                types::OperatorErrorText::notAPromise(TypeValidator::operandText(type, className)), location);
        }
    }
}
