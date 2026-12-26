#include "ExpectedTypeScope.hpp"
#include "GenericScopeHelper.hpp"
#include "../types/NullableSpelling.hpp"
#include "../types/TypeParameterSpelling.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../ast/nodes/expressions/ArrayLiteralNode.hpp"
#include "../../../ast/nodes/expressions/AwaitExpression.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"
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

        // A call, awaited or not, or a conditional expression with one in a branch.
        bool isCall(ast::ASTNode* value)
        {
            if (auto* awaited = dynamic_cast<ast::nodes::expressions::AwaitExpression*>(value))
            {
                return isCall(awaited->getExpressionPtr());
            }
            if (auto* conditional = dynamic_cast<ast::nodes::expressions::TernaryExpNode*>(value))
            {
                return isCall(conditional->getTrueExpression()) || isCall(conditional->getFalseExpression());
            }
            return dynamic_cast<ast::nodes::functions::FunctionCallNode*>(value) ||
                   ast::nodes::classes::methodCallOf(value);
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

    types::ExpectedTypeContext ExpectedTypeScope::forLiteral(const CompilerContext& context, ast::ASTNode* value,
                                                             const std::string& targetType)
    {
        if (isLambda(value))
        {
            return forLambda(context, targetType);
        }
        if (!literalIn(value) ||
            !::types::TypeConversionUtils::hasArraySuffix(::types::TypeConversionUtils::stripNullable(targetType)))
        {
            return types::ExpectedTypeContext::none();
        }
        return types::ExpectedTypeContext(value::ValueType::ARRAY, targetType);
    }

    types::ExpectedTypeContext ExpectedTypeScope::forLambda(const CompilerContext& context,
                                                            const std::string& targetType)
    {
        const std::string type = ::types::TypeConversionUtils::stripNullable(targetType);
        if (types::TypeParameterSpelling::isIn(*context.env, type) ||
            ::types::TypeConversionUtils::hasArraySuffix(type))
        {
            return types::ExpectedTypeContext::openType(type);
        }
        const value::ValueType valueType = ::types::TypeConversionUtils::stringToValueType(type);
        return type.empty() || valueType == value::ValueType::VOID ? types::ExpectedTypeContext::unknown()
                                                                   : types::ExpectedTypeContext(valueType, type);
    }

    types::ExpectedTypeContext ExpectedTypeScope::forCall(const CompilerContext& context,
                                                          const std::string& targetType)
    {
        const std::string type = ::types::TypeConversionUtils::stripNullable(targetType);
        return type.empty() || types::NullableSpelling::isPrimitive(type) || !namesKnownTypes(context, type)
            ? types::ExpectedTypeContext::unknown()
            : types::ExpectedTypeContext(value::ValueType::OBJECT, type);
    }

    types::ExpectedTypeContext ExpectedTypeScope::forOwnTarget(const CompilerContext& context, ast::ASTNode* value,
                                                               const std::string& targetType)
    {
        if (!literalIn(value) && isCall(value))
        {
            return forCall(context, targetType);
        }
        const auto expected = forLiteral(context, value, targetType);
        if (expected.expectedClassName.empty() || expected.isActive ||
            ::types::TypeConversionUtils::hasArraySuffix(expected.expectedClassName))
        {
            return expected;
        }
        return namesKnownTypes(context, expected.expectedClassName)
            ? types::ExpectedTypeContext(value::ValueType::OBJECT, expected.expectedClassName) : expected;
    }

    types::ExpectedTypeContext ExpectedTypeScope::forArgument(const CompilerContext& context, ast::ASTNode* argument,
                                                              const types::ExpectedParameter& parameter)
    {
        const std::string& parameterType = parameter.type;
        if (isLambda(argument))
        {
            return parameter.isOpen ? types::ExpectedTypeContext::openType(
                                          ::types::TypeConversionUtils::stripNullable(parameterType))
                                    : forOwnTarget(context, argument, parameterType);
        }
        const bool saysNothing = parameterType.empty() || parameter.isOpen || !namesKnownTypes(context, parameterType);
        if (saysNothing && !literalIn(argument) && isCall(argument))
        {
            // What the call around it is expected to be is not what this one is.
            return types::ExpectedTypeContext::unknown();
        }
        if (parameterType.empty() ||
            ::types::TypeConversionUtils::stringToValueType(parameterType) != value::ValueType::OBJECT)
        {
            return types::ExpectedTypeContext::none();
        }
        if (saysNothing)
        {
            return forLiteral(context, argument, parameterType);
        }
        return types::ExpectedTypeContext(value::ValueType::OBJECT, parameterType);
    }

    types::ExpectedTypeContext ExpectedTypeScope::forAwaited(const CompilerContext& context)
    {
        auto expected = context.getCurrentExpectedTypeContext();
        expected.isAwaited = true;
        return expected;
    }

    types::ExpectedTypeContext ExpectedTypeScope::forArrayElement(const CompilerContext& context, ast::ASTNode* element,
                                                                  const std::string& elementType)
    {
        if (isLambda(element))
        {
            return forOwnTarget(context, element, elementType);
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
