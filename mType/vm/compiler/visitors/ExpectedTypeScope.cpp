#include "ExpectedTypeScope.hpp"
#include "GenericScopeHelper.hpp"
#include "../types/BoxOperatorPlan.hpp"
#include "../types/DiamondSpelling.hpp"
#include "../types/NullableSpelling.hpp"
#include "../types/TypeParameterRename.hpp"
#include "../types/TypeParameterSpelling.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/classes/NewNode.hpp"
#include "../../../ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../ast/nodes/expressions/ArrayLiteralNode.hpp"
#include "../../../ast/nodes/expressions/AwaitExpression.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../constants/StdlibContract.hpp"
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

        // A call or a `new K<>(...)`, awaited or not, or a conditional expression
        // with one in a branch.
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
            const auto* created = dynamic_cast<ast::nodes::classes::NewNode*>(value);
            return (created && types::DiamondSpelling::isDiamond(created->getClassName())) ||
                   dynamic_cast<ast::nodes::functions::FunctionCallNode*>(value) ||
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
            return types::ExpectedTypeContext::unknown();
        }
        return types::ExpectedTypeContext(value::ValueType::ARRAY, targetType);
    }

    types::ExpectedTypeContext ExpectedTypeScope::forLambda(const CompilerContext& context,
                                                            const std::string& targetType)
    {
        const std::string type = ::types::TypeConversionUtils::stripNullable(targetType);
        if (types::TypeParameterSpelling::isIn(*context.env, type) || types::TypeParameterRename::isIn(type) ||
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
        if (type.empty() || types::NullableSpelling::isPrimitive(type) || !namesKnownTypes(context, type))
        {
            return types::ExpectedTypeContext::unknown();
        }
        types::ExpectedTypeContext expected(value::ValueType::OBJECT, type);
        expected.takesNull = ::types::TypeConversionUtils::isNullableType(targetType);
        return expected;
    }

    types::ExpectedTypeContext ExpectedTypeScope::forLoopSource(const CompilerContext& context, ast::ASTNode* source,
                                                                const std::string& elementType)
    {
        const std::string element = ::types::TypeConversionUtils::stripNullable(elementType);
        // An `Object` takes any element: it says nothing of them.
        if (!isCall(source) || element.empty() || element == "Object")
        {
            return types::ExpectedTypeContext::unknown();
        }
        const std::string box = types::boxOfPrimitive(::types::TypeConversionUtils::stringToValueType(element));
        auto expected = forCall(context, std::string(::constants::stdlib::iterable::NAME) + "<" +
                                             (box.empty() ? elementType : box) + ">");
        expected.place = types::ExpectedTypeContext::Place::LOOP_SOURCE;
        return expected;
    }

    types::ExpectedTypeContext ExpectedTypeScope::forCastOperand(const CompilerContext& context, ast::ASTNode* operand,
                                                                 const std::string& castType)
    {
        if (literalIn(operand) || !isCall(operand))
        {
            return types::ExpectedTypeContext::unknown();
        }
        auto expected = forCall(context, castType);
        expected.place = types::ExpectedTypeContext::Place::CAST_OPERAND;
        return expected;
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
        // What the call around it is expected to be is not what an argument is.
        if (parameterType.empty() ||
            ::types::TypeConversionUtils::stringToValueType(parameterType) != value::ValueType::OBJECT)
        {
            return types::ExpectedTypeContext::unknown();
        }
        if (parameter.isOpen || !namesKnownTypes(context, parameterType))
        {
            return forLiteral(context, argument, parameterType);
        }
        types::ExpectedTypeContext expected(value::ValueType::OBJECT, parameterType);
        expected.takesNull = parameter.takesNull || ::types::TypeConversionUtils::isNullableType(parameterType);
        return expected;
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
        if (elementType == "Object" && !literalIn(element) && isCall(element))
        {
            return forCall(context, elementType);
        }
        if (elementType.empty() || elementType == "Object")
        {
            // A row of an `Object[]` literal is built as one, too.
            return literalIn(element) ? types::ExpectedTypeContext::none() : types::ExpectedTypeContext::unknown();
        }
        const value::ValueType type = ::types::TypeConversionUtils::hasArraySuffix(elementType)
            ? value::ValueType::ARRAY
            : ::types::TypeConversionUtils::stringToValueType(elementType);
        return types::ExpectedTypeContext(type, elementType);
    }
}
