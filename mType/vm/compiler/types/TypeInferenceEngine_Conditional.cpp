#include "TypeInferenceEngine.hpp"
#include "NullConditionFacts.hpp"
#include "TypeValidator.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"

// The type of `c ? a : b` (the rule itself is ConditionalType).
namespace vm::compiler::types
{
    void TypeInferenceEngine::setTypeValidator(const TypeValidator* validator)
    {
        typeValidator = validator;
    }

    ConditionalType::Result TypeInferenceEngine::conditionalType(
        ast::nodes::expressions::TernaryExpNode* ternary) const
    {
        const NullConditionFacts facts = analyzeNullCondition(ternary->getCondition());
        const ConditionalType::Branch left = conditionalBranch(ternary->getTrueExpression(), facts.whenTrueNonNull);
        const ConditionalType::Branch right = conditionalBranch(ternary->getFalseExpression(), facts.whenFalseNonNull);
        // Compiled already: the type is what its branches left, whatever has
        // become known about null since.
        if (resolvedTypes)
        {
            if (const auto compiled = resolvedTypes->find(ternary); compiled != resolvedTypes->end())
            {
                const std::string& type = compiled->second;
                return {type.empty() ? ConditionalType::Kind::Unknown : ConditionalType::Kind::Known, type,
                        !ConditionalType::isPrimitive(type) && (left.mayBeNull || right.mayBeNull)};
            }
        }
        if (!environment || !typeValidator)
        {
            return {ConditionalType::Kind::Unknown, "", left.mayBeNull || right.mayBeNull};
        }
        return ConditionalType(*environment, *typeValidator).of(left, right);
    }

    ConditionalType::Branch TypeInferenceEngine::conditionalBranch(ast::ASTNode* branch,
                                                                   const std::vector<std::string>& nonNull) const
    {
        std::optional<ScopedNullNarrowing> narrowing;
        if (nullNarrowingTracker)
        {
            narrowing.emplace(*nullNarrowingTracker, nonNull);
        }
        if (auto* nested = dynamic_cast<ast::nodes::expressions::TernaryExpNode*>(branch))
        {
            const ConditionalType::Result result = conditionalType(nested);
            return {result.type, result.mayBeNull};
        }
        if (dynamic_cast<ast::NullNode*>(branch))
        {
            return {"null", true};
        }
        const value::ValueType type = inferExpressionType(branch);
        const bool isReference = type == value::ValueType::OBJECT || type == value::ValueType::ARRAY;
        if (isReference || type == value::ValueType::VOID)
        {
            return {isReference ? inferExpressionClassName(branch) : "", inferExpressionNullable(branch)};
        }
        return {::types::TypeConversionUtils::getTypeDisplayName(type), false};
    }

    value::ValueType TypeInferenceEngine::inferTernaryType(ast::nodes::expressions::TernaryExpNode* ternary) const
    {
        const ConditionalType::Result result = conditionalType(ternary);
        if (result.kind == ConditionalType::Kind::Unknown)
        {
            // Two objects of a class that is not known, as two lambdas, are objects.
            const value::ValueType left = inferExpressionType(ternary->getTrueExpression());
            return left == inferExpressionType(ternary->getFalseExpression()) ? left : value::ValueType::VOID;
        }
        return result.type == "null" ? value::ValueType::OBJECT : valueTypeOfName(result.type);
    }

    std::string TypeInferenceEngine::inferTernaryClassName(ast::nodes::expressions::TernaryExpNode* ternary) const
    {
        const std::string type = conditionalType(ternary).type;
        return type == "null" || ConditionalType::isPrimitive(type) ? "" : type;
    }

    bool TypeInferenceEngine::inferTernaryNullable(ast::nodes::expressions::TernaryExpNode* ternary) const
    {
        return conditionalType(ternary).mayBeNull;
    }
}
