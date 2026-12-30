#pragma once

#include <string>
#include <unordered_set>
#include <vector>
#include "NullNarrowingTracker.hpp"
#include "../../../ast/NodeClassesDeclaration.hpp"
#include "../../../token/TokenType.hpp"

namespace ast { class ASTNode; }

namespace vm::compiler::types
{
    // What a condition says once it has been evaluated.
    struct NullConditionFacts
    {
        std::unordered_set<std::string> whenTrueNonNull;
        std::unordered_set<std::string> whenFalseNonNull;
        // MYT-749: `while (true)` goes on past the loop only by a break.
        bool neverTrue = false;
        bool neverFalse = false;
    };

    /**
     * MYT-608, MYT-735, MYT-749: the null facts of a condition: `x == null`,
     * `x != null` (x a variable, a field path or an assignment to one),
     * `x isClassOf T`, `!c`, `a && b`, `a || b`, `true` and `false`.
     * `k?.v != null` is also about k. A fact about what is assigned after it
     * was read is dropped: by the right operand, by an argument of `k?.m(..)`.
     */
    NullConditionFacts analyzeNullCondition(ast::ASTNode* node);

    // The operations `&&` and `||` of `a && b || c` down their left operands,
    // the innermost first; empty for any other expression.
    std::vector<ast::BinaryOpNode*> logicalChain(ast::ASTNode* node);

    // An operand of `&&` or `||`: what it says, and what it assigns.
    struct NullOperandFacts
    {
        NullConditionFacts facts;
        std::vector<std::string> assigned;
    };
    NullOperandFacts analyzeNullOperand(ast::ASTNode* node);

    // Makes `left` what `left op right` says and assigns. A chain
    // `a && b && c` adds one operand at a time and never walks the ones before.
    void combineNullOperands(NullOperandFacts& left, token::TokenType op, const NullOperandFacts& right);

    // MYT-608: a body of its own (NullNarrowingTracker::enterBody).
    class NullNarrowingBarrier
    {
    public:
        NullNarrowingBarrier(NullNarrowingTracker& tracker, NullNarrowingTracker::Barrier barrier)
            : tracker(tracker)
        {
            tracker.enterBody(barrier);
        }
        ~NullNarrowingBarrier() { tracker.exitBody(); }
        NullNarrowingBarrier(const NullNarrowingBarrier&) = delete;
        NullNarrowingBarrier& operator=(const NullNarrowingBarrier&) = delete;

    private:
        NullNarrowingTracker& tracker;
    };
}
