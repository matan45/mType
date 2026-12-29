#include "TypeInferenceEngine.hpp"
#include "NullFlowPreview.hpp"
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
        return answerConditional(ternary, &Answers::conditional, [&] { return inferConditional(ternary); });
    }

    ConditionalType::Result TypeInferenceEngine::inferConditional(
        ast::nodes::expressions::TernaryExpNode* ternary) const
    {
        // Compiled already: the type is what its branches left, whatever has
        // become known about null since.
        if (resolvedTypes)
        {
            if (const auto compiled = resolvedTypes->find(ternary); compiled != resolvedTypes->end())
            {
                const std::string& type = compiled->second;
                const bool mayBeNull = !ConditionalType::isPrimitive(type) &&
                                       (branchMayBeNull(ternary, true) || branchMayBeNull(ternary, false));
                return {type.empty() ? ConditionalType::Kind::Unknown : ConditionalType::Kind::Known, type, mayBeNull};
            }
        }
        const ConditionalType::Branch left = conditionalBranch(ternary, true);
        const ConditionalType::Branch right = conditionalBranch(ternary, false);
        if (!environment || !typeValidator)
        {
            return {ConditionalType::Kind::Unknown, "", left.mayBeNull || right.mayBeNull};
        }
        const std::string shared = typeSharedWithDiamond(ternary, left.type, right.type);
        return shared.empty() ? ConditionalType(*environment, *typeValidator).of(left, right)
                              : ConditionalType::Result{ConditionalType::Kind::Known, shared,
                                                        left.mayBeNull || right.mayBeNull};
    }

    bool TypeInferenceEngine::branchMayBeNull(ast::nodes::expressions::TernaryExpNode* ternary, bool holds) const
    {
        // A long `a ? b : c ? d : ...` is not walked again after each of its parts.
        auto* nested = dynamic_cast<ast::nodes::expressions::TernaryExpNode*>(
            holds ? ternary->getTrueExpression() : ternary->getFalseExpression());
        const auto kept = keptNullness.find(nested);
        return kept != keptNullness.end() ? kept->second.mayBeNull : conditionalBranch(ternary, holds).mayBeNull;
    }

    ConditionalType::Branch TypeInferenceEngine::conditionalBranch(ast::nodes::expressions::TernaryExpNode* ternary,
                                                                   bool holds) const
    {
        ast::ASTNode* branch = holds ? ternary->getTrueExpression() : ternary->getFalseExpression();
        NullFlowPreview flow(nullNarrowingTracker, *this);
        flow.enterBranch(ternary->getCondition(), holds);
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
