#include "FunctionArgumentCheck.hpp"
#include <utility>
#include "ArrayLiteralRetype.hpp"
#include "ConditionalBranches.hpp"
#include "ElementRead.hpp"
#include "GenericScopeHelper.hpp"
#include "../types/NullableSpelling.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    using ::types::TypeConversionUtils;

    FunctionArgumentCheck::FunctionArgumentCheck(CompilerContext& context, Parameter parameter)
        : ctx(context)
        , parameter(std::move(parameter))
    {
    }

    void FunctionArgumentCheck::require(ast::ASTNode* argument, const ast::SourceLocation& location) const
    {
        ConditionalBranches::forEach(ctx, argument, location, [this](ast::ASTNode* value, const auto& place) {
            requireValue(value, place);
        });
    }

    void FunctionArgumentCheck::requireValue(ast::ASTNode* value, const ast::SourceLocation& location) const
    {
        requireNonNull(value, location);
        const value::ValueType type = ctx.typeInference.inferExpressionType(value);
        if (type == value::ValueType::VOID)
        {
            return; // not known
        }
        if (types::NullableSpelling::isPrimitive(parameter.type) || parameter.type == "void")
        {
            requirePrimitive(value, type, location);
        }
        else
        {
            requireReference(value, type, location);
        }
    }

    void FunctionArgumentCheck::requireNonNull(ast::ASTNode* value, const ast::SourceLocation& location) const
    {
        // A type parameter of the code being compiled can stand for a nullable type.
        const bool mayBeNull = parameter.nullable || typeParamInScopeMayBeNullable(ctx, parameter.type);
        ElementRead::setTakesNull(value, mayBeNull);
        if (!mayBeNull && ctx.typeInference.inferExpressionNullable(value))
        {
            throw errors::TypeException(
                "Cannot pass nullable value to non-nullable parameter " + std::to_string(parameter.position) +
                    " of '" + parameter.functionName + "'. Parameter type is '" + parameter.type + "', use " +
                    types::NullableSpelling::of(parameter.type) + " to allow null.",
                location);
        }
    }

    void FunctionArgumentCheck::requireReference(ast::ASTNode* value, value::ValueType type,
                                                 const ast::SourceLocation& location) const
    {
        const bool expectsArray =
            TypeConversionUtils::hasArraySuffix(parameter.type) || parameter.type.starts_with("Array<");
        if (type == value::ValueType::ARRAY && expectsArray)
        {
            // MYT-602: same rule as an assignment (it used to accept any array).
            if (auto mismatch = mismatchedArrayArgument(ctx, value, parameter.type, nullptr, location))
            {
                reject(*mismatch, location);
            }
            return;
        }
        if (type == value::ValueType::OBJECT)
        {
            requireClass(value, location);
            return;
        }
        // MYT-281: arrays widen to `Object` as the universal heap-typed slot.
        const bool fits = (type == value::ValueType::ARRAY && parameter.type == "Object") ||
            TypeConversionUtils::isBoxClassFor(type, parameter.type) ||  // PHASE 4: auto-boxing
            ctx.typeInference.givesBoxFor(value, parameter.type);
        if (!fits)
        {
            reject(TypeConversionUtils::getTypeDisplayName(type), location);
        }
    }

    // MYT-600: the shared assignability rule. A generic argument of the
    // parameter's own class used to be accepted without comparing type
    // arguments ("validates at runtime").
    void FunctionArgumentCheck::requireClass(ast::ASTNode* value, const ast::SourceLocation& location) const
    {
        const std::string className = ctx.typeInference.classNameFor(value, parameter.type);
        if (parameter.type != "object" && !className.empty() && !dynamic_cast<ast::NullNode*>(value) &&
            ctx.typeValidator.classifyObjectAssignment(parameter.type, className) !=
                types::TypeValidator::ObjectAssignability::Ok)
        {
            reject(className, location);
        }
    }

    void FunctionArgumentCheck::requirePrimitive(ast::ASTNode* value, value::ValueType type,
                                                 const ast::SourceLocation& location) const
    {
        // A box is unboxed for it (MYT-721), as for a method parameter. int ->
        // float widens (MYT-610: TypeConversionUtils::canImplicitlyConvert).
        const value::ValueType expected = TypeConversionUtils::stringToValueType(parameter.type);
        const bool unboxes = type == value::ValueType::OBJECT &&
            TypeConversionUtils::isBoxClassFor(expected, ctx.typeInference.inferExpressionClassName(value));
        if (!unboxes && !TypeConversionUtils::canImplicitlyConvert(type, expected))
        {
            reject(TypeConversionUtils::getTypeDisplayName(type), location);
        }
    }

    void FunctionArgumentCheck::reject(const std::string& actualType, const ast::SourceLocation& location) const
    {
        throw errors::TypeException("Function '" + parameter.functionName + "' parameter " +
                                        std::to_string(parameter.position) + " expects " + parameter.type +
                                        " but got " + actualType +
                                        ctx.typeValidator.typeParameterNote(parameter.type, actualType),
                                    location);
    }
}
