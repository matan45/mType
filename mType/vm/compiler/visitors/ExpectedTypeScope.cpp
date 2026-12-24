#include "ExpectedTypeScope.hpp"
#include <algorithm>
#include "GenericScopeHelper.hpp"
#include "../../../ast/nodes/expressions/ArrayLiteralNode.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        using ast::nodes::expressions::ArrayLiteralNode;
        using ast::nodes::expressions::LambdaNode;

        // The lambda or array literal that `value` is, or that a branch of it
        // is when it is a conditional expression; else null.
        ast::ASTNode* literalIn(ast::ASTNode* value)
        {
            if (auto* conditional = dynamic_cast<ast::nodes::expressions::TernaryExpNode*>(value))
            {
                auto* literal = literalIn(conditional->getTrueExpression());
                return literal ? literal : literalIn(conditional->getFalseExpression());
            }
            return dynamic_cast<LambdaNode*>(value) || dynamic_cast<ArrayLiteralNode*>(value) ? value : nullptr;
        }

        bool isLambda(ast::ASTNode* value)
        {
            return dynamic_cast<LambdaNode*>(literalIn(value)) != nullptr;
        }
    }

    ExpectedTypeScope::ExpectedTypeScope(CompilerContext& context, const types::ExpectedTypeContext& expected)
        : ctx(context)
        , pushed(expected.isActive || expected.hidesOuter)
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

    types::ExpectedTypeContext ExpectedTypeScope::forLiteral(ast::ASTNode* value, const std::string& targetType)
    {
        if (isLambda(value))
        {
            return forLambda(targetType);
        }
        if (!literalIn(value) ||
            !::types::TypeConversionUtils::hasArraySuffix(::types::TypeConversionUtils::stripNullable(targetType)))
        {
            return types::ExpectedTypeContext::none();
        }
        return types::ExpectedTypeContext(value::ValueType::ARRAY, targetType);
    }

    types::ExpectedTypeContext ExpectedTypeScope::forLambda(const std::string& targetType)
    {
        const std::string type = ::types::TypeConversionUtils::stripNullable(targetType);
        if (::types::TypeConversionUtils::containsGenericTypeParameter(type) ||
            ::types::TypeConversionUtils::hasArraySuffix(type))
        {
            return types::ExpectedTypeContext::openType(type);
        }
        const value::ValueType valueType = ::types::TypeConversionUtils::stringToValueType(type);
        return type.empty() || valueType == value::ValueType::VOID ? types::ExpectedTypeContext::unknown()
                                                                   : types::ExpectedTypeContext(valueType, type);
    }

    types::ExpectedTypeContext ExpectedTypeScope::forOwnTarget(const CompilerContext& context, ast::ASTNode* value,
                                                               const std::string& targetType)
    {
        const auto expected = forLiteral(value, targetType);
        if (expected.expectedClassName.empty() || expected.isActive ||
            ::types::TypeConversionUtils::hasArraySuffix(expected.expectedClassName))
        {
            return expected;
        }
        const auto names = ::types::TypeConversionUtils::typeIdentifiers(expected.expectedClassName);
        const bool allKnown = std::all_of(names.begin(), names.end(), [&context](const std::string& name) {
            return isTypeParamInScope(context, name) || context.env->findClass(name) || context.env->findInterface(name) ||
                name == "Promise" ||
                ::types::TypeConversionUtils::stringToValueType(name) != value::ValueType::OBJECT;
        });
        return allKnown ? types::ExpectedTypeContext(value::ValueType::OBJECT, expected.expectedClassName) : expected;
    }

    types::ExpectedTypeContext ExpectedTypeScope::forArgument(ast::ASTNode* argument, const std::string& parameterType)
    {
        if (isLambda(argument))
        {
            return forLambda(parameterType);
        }
        if (parameterType.empty() ||
            ::types::TypeConversionUtils::stringToValueType(parameterType) != value::ValueType::OBJECT)
        {
            return types::ExpectedTypeContext::none();
        }
        if (::types::TypeConversionUtils::containsGenericTypeParameter(parameterType))
        {
            return forLiteral(argument, parameterType);
        }
        return types::ExpectedTypeContext(value::ValueType::OBJECT, parameterType);
    }

    types::ExpectedTypeContext ExpectedTypeScope::forArrayElement(ast::ASTNode* element, const std::string& elementType)
    {
        if (isLambda(element))
        {
            return forLambda(elementType);
        }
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
