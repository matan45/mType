#include "NullFlowPreview.hpp"
#include <utility>
#include "NullAssignmentScan.hpp"
#include "NullConditionFacts.hpp"
#include "NullFactKey.hpp"
#include "NullFlowMemo.hpp"
#include "NullNarrowingTracker.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/expressions/BinaryExpNode.hpp"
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
        const TypeInferenceEngine::InferenceScope scope(inference);
        NullFlowMemo& memo = inference.nullFlowMemo();
        if (!tracker || !memo.stores(node))
        {
            return;
        }
        const NullFlowState start = tracker->state();
        if (const NullFlowState* known = memo.after(node, start))
        {
            tracker->setState(*known);
        }
        else
        {
            evaluateParts(node);
            memo.keep(node, start, tracker->state());
        }
        stateChanged();
    }

    void NullFlowPreview::evaluateParts(ast::ASTNode* node)
    {
        if (mayRunInPart(node))
        {
            tracker->invalidate(NullAssignmentScan::keysAssignedIn({node}));
            return;
        }
        const auto stored = NullFactKey::ofAssigned(node);
        const bool isKnown = stored && inference.isKnownNonNull(node);
        // The children are listed in the order in which they run.
        ast::utils::AstChildren::forEach(node, [this](ast::ASTNode* part) { evaluate(part); });
        if (stored)
        {
            tracker->store(*stored, isKnown);
        }
    }

    void NullFlowPreview::stateChanged()
    {
        inferences.reset();
        if (!tracker->state().hasSameFacts(before))
        {
            inferences.emplace(inference, tracker->state());
        }
    }

    void NullFlowPreview::enterBranch(ast::ASTNode* condition, bool holds)
    {
        evaluate(condition);
        assume(analyzeNullCondition(condition), holds);
    }

    void NullFlowPreview::assume(const NullConditionFacts& facts, bool holds)
    {
        if (!tracker)
        {
            return;
        }
        inferences.reset();  // it shares the state, which would be copied for the first fact
        for (const auto& key : holds ? facts.whenTrueNonNull : facts.whenFalseNonNull)
        {
            tracker->narrowToNonNull(key);
        }
        stateChanged();
    }

    void NullFlowPreview::narrow(const std::string& key)
    {
        if (tracker)
        {
            inferences.reset();
            tracker->narrowToNonNull(key);
            stateChanged();
        }
    }

    void NullFlowPreview::restart(const std::vector<std::string>& assigned)
    {
        if (tracker)
        {
            inferences.reset();
            tracker->setState(before);
            tracker->invalidate(assigned);
            stateChanged();
        }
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
