#include "ExpectedTypeScope.hpp"
#include "../../../ast/nodes/expressions/ArrayLiteralNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    ExpectedTypeScope::ExpectedTypeScope(CompilerContext& context, const types::ExpectedTypeContext& expected)
        : ctx(context)
        , pushed(expected.isActive)
    {
        if (pushed)
        {
            ctx.pushExpectedTypeContext(expected);
        }
    }

    ExpectedTypeScope::~ExpectedTypeScope()
    {
        if (pushed)
        {
            ctx.popExpectedTypeContext();
        }
    }

    types::ExpectedTypeContext ExpectedTypeScope::forArrayLiteral(ast::ASTNode* value, const std::string& targetType)
    {
        if (!dynamic_cast<ast::nodes::expressions::ArrayLiteralNode*>(value) ||
            !::types::TypeConversionUtils::hasArraySuffix(::types::TypeConversionUtils::stripNullable(targetType)))
        {
            return types::ExpectedTypeContext::none();
        }
        return types::ExpectedTypeContext(value::ValueType::ARRAY, targetType);
    }

    types::ExpectedTypeContext ExpectedTypeScope::forArgument(ast::ASTNode* argument, const std::string& parameterType)
    {
        if (parameterType.empty() ||
            ::types::TypeConversionUtils::stringToValueType(parameterType) != value::ValueType::OBJECT)
        {
            return types::ExpectedTypeContext::none();
        }
        if (::types::TypeConversionUtils::containsGenericTypeParameter(parameterType))
        {
            return forArrayLiteral(argument, parameterType);
        }
        return types::ExpectedTypeContext(value::ValueType::OBJECT, parameterType);
    }

    types::ExpectedTypeContext ExpectedTypeScope::forArrayElement(const std::string& elementType)
    {
        if (elementType.empty() || elementType == "Object")
        {
            return types::ExpectedTypeContext::none();
        }
        const value::ValueType type = ::types::TypeConversionUtils::hasArraySuffix(elementType)
            ? value::ValueType::ARRAY
            : ::types::TypeConversionUtils::stringToValueType(elementType);
        return types::ExpectedTypeContext(type, elementType);
    }
}
