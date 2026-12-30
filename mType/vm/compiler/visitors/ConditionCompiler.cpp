#include "ConditionCompiler.hpp"
#include "BoxUnboxing.hpp"
#include "GenericScopeHelper.hpp"
#include "NullableValueCheck.hpp"
#include "../types/OperatorErrorText.hpp"
#include "../types/TypeParameterSpelling.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    using ::types::TypeConversionUtils;

    void ConditionCompiler::compile(CompilerContext& ctx, ast::ASTNode* condition, const std::string& statement)
    {
        const std::string place = types::OperatorErrorText::conditionOf(statement);
        condition->accept(ctx.visitor);
        const value::ValueType type = ctx.typeInference.inferExpressionType(condition);
        const std::string className =
            type == value::ValueType::OBJECT ? ctx.typeInference.inferExpressionClassName(condition) : "";
        if (requireBool(ctx, condition, type, className, place) && ctx.typeInference.inferExpressionNullable(condition))
        {
            throw errors::TypeException(types::OperatorErrorText::conditionMayBeNull(place), condition->getLocation());
        }
        BoxUnboxing::unboxTo(ctx, value::ValueType::BOOL, condition, type,
                             ctx.typeValidator.operandKinds().readAs(TypeConversionUtils::stripNullable(className)));
    }

    void ConditionCompiler::operandToBool(CompilerContext& ctx, ast::ASTNode* operand, value::ValueType type,
                                          const std::string& className, const std::string& symbol)
    {
        const std::string place = types::OperatorErrorText::logicalOperand(symbol);
        if (requireBool(ctx, operand, type, className, place))
        {
            NullableValueCheck::requireNonNullOperand(ctx, operand, symbol);
        }
        BoxUnboxing::unboxTo(ctx, value::ValueType::BOOL, operand, type,
                             ctx.typeValidator.operandKinds().readAs(TypeConversionUtils::stripNullable(className)));
    }

    bool ConditionCompiler::requireBool(CompilerContext& ctx, ast::ASTNode* condition, value::ValueType type,
                                        const std::string& className, const std::string& place)
    {
        if (types::TypeInferenceEngine::isEffectivelyNullLiteral(condition))
        {
            throw errors::TypeException(types::OperatorErrorText::notABool(place, "null", false, false),
                                        condition->getLocation());
        }
        const std::string name = TypeConversionUtils::stripNullable(className);
        if (type == value::ValueType::BOOL ||
            (type == value::ValueType::OBJECT && ctx.typeValidator.operandKinds().readAs(name) == "Bool"))
        {
            return true;
        }
        // A type that is not known here, also another declaration's type
        // parameter that was not replaced, proves nothing.
        const bool isUnknown = type == value::ValueType::VOID ||
            (type == value::ValueType::OBJECT &&
             (name.empty() || (types::TypeParameterSpelling::matches(*ctx.env, name) && !isTypeParamInScope(ctx, name))));
        if (isUnknown)
        {
            return false;
        }
        const bool isObject = type == value::ValueType::OBJECT;
        throw errors::TypeException(
            types::OperatorErrorText::notABool(place, isObject ? name : TypeConversionUtils::getTypeDisplayName(type),
                                               isObject, ::types::BuiltinPromise::isNamedBy(name, ctx.env.get())),
            condition->getLocation());
    }
}
