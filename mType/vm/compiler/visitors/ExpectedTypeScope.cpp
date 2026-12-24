#include "ExpectedTypeScope.hpp"
#include <algorithm>
#include "GenericScopeHelper.hpp"
#include "../types/TypeParameterSpelling.hpp"
#include "../../../ast/nodes/expressions/ArrayLiteralNode.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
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
        if (dynamic_cast<ast::nodes::expressions::LambdaNode*>(value))
        {
            return forLambda(context, targetType);
        }
        if (!dynamic_cast<ast::nodes::expressions::ArrayLiteralNode*>(value) ||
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

    types::ExpectedTypeContext ExpectedTypeScope::forOwnTarget(const CompilerContext& context, ast::ASTNode* value,
                                                               const std::string& targetType)
    {
        const auto expected = forLiteral(context, value, targetType);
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

    types::ExpectedTypeContext ExpectedTypeScope::forArgument(const CompilerContext& context, ast::ASTNode* argument,
                                                              const std::string& parameterType)
    {
        if (dynamic_cast<ast::nodes::expressions::LambdaNode*>(argument))
        {
            return forLambda(context, parameterType);
        }
        if (parameterType.empty() ||
            ::types::TypeConversionUtils::stringToValueType(parameterType) != value::ValueType::OBJECT)
        {
            return types::ExpectedTypeContext::none();
        }
        if (types::TypeParameterSpelling::isIn(*context.env, parameterType))
        {
            return forLiteral(context, argument, parameterType);
        }
        return types::ExpectedTypeContext(value::ValueType::OBJECT, parameterType);
    }

    types::ExpectedTypeContext ExpectedTypeScope::forArrayElement(const CompilerContext& context, ast::ASTNode* element,
                                                                  const std::string& elementType)
    {
        if (dynamic_cast<ast::nodes::expressions::LambdaNode*>(element))
        {
            return forLambda(context, elementType);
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
