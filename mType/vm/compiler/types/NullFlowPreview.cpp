#include "NullFlowPreview.hpp"
#include <utility>
#include "NullAssignmentScan.hpp"
#include "NullConditionFacts.hpp"
#include "NullFactKey.hpp"
#include "NullNarrowingTracker.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../ast/nodes/statements/MemberAssignmentNode.hpp"
#include "../../../ast/utils/AstChildren.hpp"
#include "../../../token/TokenType.hpp"

namespace vm::compiler::types
{
    NullFlowPreview::NullFlowPreview(NullNarrowingTracker* tracker, const TypeInferenceEngine& inference)
        : tracker(tracker), inference(inference), before(tracker ? tracker->state() : NullFlowState())
    {
    }

    NullFlowPreview::~NullFlowPreview()
    {
        if (tracker)
        {
            tracker->setState(std::move(before));
        }
    }

    void NullFlowPreview::evaluate(ast::ASTNode* node)
    {
        if (!tracker || !node || dynamic_cast<ast::LambdaNode*>(node))
        {
            return;
        }
        if (mayRunInPart(node))
        {
            if (const auto assigned = NullAssignmentScan::keysAssignedIn({node}); !assigned.empty())
            {
                tracker->invalidate(assigned);
                stateChanged();
            }
            return;
        }
        const auto stored = NullFactKey::ofAssigned(node);
        const bool isKnown = stored && inference.isKnownNonNull(node);
        // The children are listed in the order in which they run.
        ast::utils::AstChildren::forEach(node, [this](ast::ASTNode* part) { evaluate(part); });
        if (stored)
        {
            tracker->store(*stored, isKnown);
            stateChanged();
        }
    }

    void NullFlowPreview::stateChanged()
    {
        inferences.reset();
        if (tracker->state().facts() != before.facts())
        {
            inferences.emplace(inference, tracker->state());
        }
    }

    void NullFlowPreview::enterBranch(ast::ASTNode* condition, bool holds)
    {
        if (!tracker)
        {
            return;
        }
        evaluate(condition);
        const NullConditionFacts facts = analyzeNullCondition(condition);
        for (const auto& key : holds ? facts.whenTrueNonNull : facts.whenFalseNonNull)
        {
            tracker->narrowToNonNull(key);
        }
        stateChanged();
    }

    bool NullFlowPreview::mayRunInPart(ast::ASTNode* node)
    {
        if (const auto* binary = dynamic_cast<const ast::BinaryOpNode*>(node))
        {
            return binary->getOperator() == token::TokenType::AND || binary->getOperator() == token::TokenType::OR;
        }
        if (const auto* call = dynamic_cast<const ast::MethodCallNode*>(node))
        {
            return call->getIsSafe();
        }
        if (const auto* store = dynamic_cast<const ast::MemberAssignmentNode*>(node))
        {
            return store->getIsSafe();
        }
        return dynamic_cast<const ast::TernaryOpNode*>(node) != nullptr;
    }
}
