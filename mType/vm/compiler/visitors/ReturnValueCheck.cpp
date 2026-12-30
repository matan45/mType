#include "ReturnValueCheck.hpp"
#include <utility>
#include "ArrayLiteralRetype.hpp"
#include "ConditionalBranches.hpp"
#include "ElementRead.hpp"
#include "GenericScopeHelper.hpp"
#include "../types/NullableSpelling.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    using ::types::TypeConversionUtils;

    ReturnValueCheck::ReturnValueCheck(CompilerContext& context, Target target)
        : ctx(context)
        , target(std::move(target))
    {
    }

    value::ValueType ReturnValueCheck::valueTypeOf(const std::string& typeName)
    {
        return typeName.starts_with("Array<") || TypeConversionUtils::hasArraySuffix(typeName)
            ? value::ValueType::ARRAY
            : TypeConversionUtils::stringToValueType(typeName);
    }

    void ReturnValueCheck::require(ast::ASTNode* returned, const ast::SourceLocation& location) const
    {
        ConditionalBranches::forEach(ctx, returned, location, [this](ast::ASTNode* value, const auto& place) {
            requireValue(value, place);
        });
    }

    void ReturnValueCheck::requireValue(ast::ASTNode* value, const ast::SourceLocation& location) const
    {
        requireNonNull(value, location);
        requirePromise(value, location);
        if (types::TypeInferenceEngine::isEffectivelyNullLiteral(value))
        {
            return;  // `null` has no type of its own: an `int[]?` takes it too.
        }
        const value::ValueType actual = ctx.typeInference.inferExpressionType(value);
        const value::ValueType expected = valueTypeOf(target.value);
        if (actual == value::ValueType::VOID || expected == value::ValueType::VOID)
        {
            return;
        }
        if (actual == expected)
        {
            requireAssignable(value, actual, location);
        }
        else if (!isConverted(value, actual))
        {
            throw errors::TypeException("Return type mismatch: expected " + target.declared + " but got " +
                                            TypeConversionUtils::getTypeDisplayName(actual) +
                                            ctx.typeValidator.typeParameterNote(target.value, ""),
                                        location);
        }
    }

    void ReturnValueCheck::requireNonNull(ast::ASTNode* value, const ast::SourceLocation& location) const
    {
        // MYT-280: a type parameter that COULD be instantiated nullable
        // (unbound, or any constraint nullable) takes null. A T bound by a
        // non-nullable type cannot be null at any legal instantiation.
        const bool takesNull = target.nullable ||
            (TypeConversionUtils::isGenericTypeParameter(target.declared) &&
             typeParamInScopeMayBeNullable(ctx, target.declared));
        ElementRead::setTakesNull(value, takesNull);
        if (!takesNull && ctx.typeInference.inferExpressionNullable(value))
        {
            throw errors::TypeException(
                "Cannot return nullable value from function with non-nullable return type '" + target.declared +
                    "'. Use " + types::NullableSpelling::of(target.declared) + " to allow null returns.",
                location);
        }
    }

    // MYT-744: only an async body makes a Promise of its value. A plain one
    // that returned the value itself compiled, and `await` failed.
    void ReturnValueCheck::requirePromise(ast::ASTNode* value, const ast::SourceLocation& location) const
    {
        if (ctx.functionFrameManager.currentFrame().isAsync ||
            !::types::BuiltinPromise::isNamedBy(target.declared, ctx.env.get()))
        {
            return;
        }
        const value::ValueType actualType = ctx.typeInference.inferExpressionType(value);
        std::string actualName = ctx.typeInference.inferExpressionClassName(value);
        if (actualName.empty())
        {
            actualName = TypeConversionUtils::getTypeDisplayName(actualType);
        }
        const bool isUnknown = actualType == value::ValueType::VOID || actualType == value::ValueType::NULL_TYPE ||
            actualName == "object";
        if (!isUnknown && !::types::BuiltinPromise::isNamedBy(actualName, ctx.env.get()))
        {
            throw errors::TypeException(
                "Return type mismatch: expected " + target.declared + " but got " + actualName + ". Return a " +
                    target.declared + ", or make the " +
                    (ctx.functionFrameManager.isInLambda() ? "lambda" : "function") + " async.",
                location);
        }
    }

    void ReturnValueCheck::requireAssignable(ast::ASTNode* value, value::ValueType type,
                                             const ast::SourceLocation& location) const
    {
        const std::string className = ctx.typeInference.classNameFor(value, target.value);
        const bool isAnyArray = (target.declared == "Array" || target.declared.starts_with("Array<")) &&
            TypeConversionUtils::hasArraySuffix(className);
        if (className.empty() || isAnyArray || target.declared == "object")
        {
            return;
        }
        // MYT-606: `return [new Dog()]` from an `Animal[]` function is checked
        // like the declaration `Animal[] a = [new Dog()]` (MYT-137).
        ctx.typeValidator.validateAssignment(
            type, target.value, type, retypeArrayLiteralForTarget(ctx, value, target.value, className, location),
            ctx.typeInference.isEffectivelyNullLiteral(value), location);
    }

    bool ReturnValueCheck::isConverted(ast::ASTNode* value, value::ValueType type) const
    {
        switch (const value::ValueType expected = valueTypeOf(target.value))
        {
        case value::ValueType::OBJECT:
            return TypeConversionUtils::isBoxClassFor(type, target.value) ||
                (type == value::ValueType::ARRAY && target.value == "Object") ||  // MYT-281
                ctx.typeInference.givesBoxFor(value, target.value);
        default:
            return (expected == value::ValueType::FLOAT && type == value::ValueType::INT) ||
                (type == value::ValueType::OBJECT &&
                 TypeConversionUtils::isBoxClassFor(expected, ctx.typeInference.inferExpressionClassName(value)));
        }
    }
}
