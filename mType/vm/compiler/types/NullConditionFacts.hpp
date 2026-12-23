#pragma once

#include "NullFactKey.hpp"
#include "NullNarrowingTracker.hpp"
#include "../../../ast/ASTNode.hpp"
#include "../../../ast/NodeClassesDeclaration.hpp"
#include "../../../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../ast/nodes/expressions/InstanceOfExpression.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../../ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../token/TokenType.hpp"
#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace vm::compiler::types
{
    struct NullConditionFacts
    {
        std::vector<std::string> whenTrueNonNull;
        std::vector<std::string> whenFalseNonNull;
    };

    inline void addUniqueNullFact(std::vector<std::string>& facts,
                                  const std::string& varName)
    {
        if (varName.empty())
        {
            return;
        }
        if (std::find(facts.begin(), facts.end(), varName) == facts.end())
        {
            facts.push_back(varName);
        }
    }

    inline std::vector<std::string> mergeNullFacts(std::vector<std::string> left,
                                                   const std::vector<std::string>& right)
    {
        for (const auto& fact : right)
        {
            addUniqueNullFact(left, fact);
        }
        return left;
    }

    inline std::vector<std::string> intersectNullFacts(
        const std::vector<std::string>& left,
        const std::vector<std::string>& right)
    {
        std::vector<std::string> result;
        for (const auto& fact : left)
        {
            if (std::find(right.begin(), right.end(), fact) != right.end())
            {
                addUniqueNullFact(result, fact);
            }
        }
        return result;
    }

    inline bool extractVariableNullComparison(ast::BinaryOpNode* binExpr,
                                              std::string& varName,
                                              token::TokenType& op)
    {
        if (!binExpr)
        {
            return false;
        }

        auto* left = binExpr->getLeft();
        auto* right = binExpr->getRight();
        op = binExpr->getOperator();
        if (op != token::TokenType::EQUALS && op != token::TokenType::NOT_EQUALS)
        {
            return false;
        }

        // MYT-608: the checked side is a variable or a field path
        // (`this.f`, `x.f.g`): NullFactKey.
        const bool leftIsNull = dynamic_cast<ast::NullNode*>(left) != nullptr;
        const bool rightIsNull = dynamic_cast<ast::NullNode*>(right) != nullptr;
        std::optional<std::string> key;
        if (rightIsNull)
        {
            key = NullFactKey::of(left);
        }
        else if (leftIsNull)
        {
            key = NullFactKey::of(right);
        }
        if (!key)
        {
            return false;
        }
        varName = *key;
        return true;
    }

    NullConditionFacts analyzeNullCondition(ast::ASTNode* node);

    // MYT-735: `!cond` swaps the facts of `cond`; `x isClassOf T` is false
    // for a null x.
    inline NullConditionFacts analyzeUnaryNullCondition(ast::ASTNode* node)
    {
        NullConditionFacts result;
        if (auto* negation = dynamic_cast<ast::UnaryOpNode*>(node))
        {
            if (negation->getOperator() == token::TokenType::NOT)
            {
                result = analyzeNullCondition(negation->getOperand());
                std::swap(result.whenTrueNonNull, result.whenFalseNonNull);
            }
        }
        else if (auto* test = dynamic_cast<ast::InstanceOfExpression*>(node))
        {
            addUniqueNullFact(result.whenTrueNonNull, NullFactKey::of(test->getExpression()).value_or(""));
        }
        return result;
    }

    inline NullConditionFacts analyzeNullCondition(ast::ASTNode* node)
    {
        auto* binExpr = dynamic_cast<ast::BinaryOpNode*>(node);
        if (!binExpr)
        {
            return analyzeUnaryNullCondition(node);
        }

        const token::TokenType op = binExpr->getOperator();
        if (op == token::TokenType::AND)
        {
            NullConditionFacts left = analyzeNullCondition(binExpr->getLeft());
            NullConditionFacts right = analyzeNullCondition(binExpr->getRight());
            NullConditionFacts result;
            result.whenTrueNonNull = mergeNullFacts(left.whenTrueNonNull,
                                                    right.whenTrueNonNull);
            result.whenFalseNonNull = intersectNullFacts(
                left.whenFalseNonNull,
                mergeNullFacts(left.whenTrueNonNull, right.whenFalseNonNull));
            return result;
        }

        if (op == token::TokenType::OR)
        {
            NullConditionFacts left = analyzeNullCondition(binExpr->getLeft());
            NullConditionFacts right = analyzeNullCondition(binExpr->getRight());
            NullConditionFacts result;
            result.whenTrueNonNull = intersectNullFacts(
                left.whenTrueNonNull,
                mergeNullFacts(left.whenFalseNonNull, right.whenTrueNonNull));
            result.whenFalseNonNull = mergeNullFacts(left.whenFalseNonNull,
                                                     right.whenFalseNonNull);
            return result;
        }

        std::string varName;
        token::TokenType comparisonOp;
        if (!extractVariableNullComparison(binExpr, varName, comparisonOp))
        {
            return {};
        }

        NullConditionFacts result;
        if (comparisonOp == token::TokenType::NOT_EQUALS)
        {
            addUniqueNullFact(result.whenTrueNonNull, varName);
        }
        else
        {
            addUniqueNullFact(result.whenFalseNonNull, varName);
        }
        return result;
    }

    class ScopedNullNarrowing
    {
    public:
        // MYT-381: forceScope pushes a narrowing scope even with no facts, so
        // guard-clause narrowing registered inside a loop body cannot outlive
        // the loop (the break path lands right after it).
        ScopedNullNarrowing(NullNarrowingTracker& tracker,
                            const std::vector<std::string>& varNames,
                            bool forceScope = false)
            : tracker_(tracker)
            , active_(forceScope || !varNames.empty())
        {
            if (!active_)
            {
                return;
            }

            tracker_.enterScope();
            for (const auto& varName : varNames)
            {
                tracker_.narrowToNonNull(varName);
            }
        }

        ~ScopedNullNarrowing()
        {
            if (active_)
            {
                tracker_.exitScope();
            }
        }

        ScopedNullNarrowing(const ScopedNullNarrowing&) = delete;
        ScopedNullNarrowing& operator=(const ScopedNullNarrowing&) = delete;

    private:
        NullNarrowingTracker& tracker_;
        bool active_;
    };

    // MYT-608: a body compiled behind a barrier: a function or method body
    // sees no outer facts (All), a lambda body only variable ones (Paths).
    class NullNarrowingBarrier
    {
    public:
        NullNarrowingBarrier(NullNarrowingTracker& tracker, NullNarrowingTracker::Barrier barrier)
            : tracker_(tracker)
        {
            tracker_.enterScope(barrier);
        }

        ~NullNarrowingBarrier()
        {
            tracker_.exitScope();
        }

        NullNarrowingBarrier(const NullNarrowingBarrier&) = delete;
        NullNarrowingBarrier& operator=(const NullNarrowingBarrier&) = delete;

    private:
        NullNarrowingTracker& tracker_;
    };
}
