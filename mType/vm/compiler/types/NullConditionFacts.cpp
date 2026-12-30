#include "NullConditionFacts.hpp"
#include <algorithm>
#include "NullAssignmentScan.hpp"
#include "NullFactKey.hpp"
#include "../../../ast/NodeClassesDeclaration.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../ast/nodes/expressions/BoolNode.hpp"
#include "../../../ast/nodes/expressions/InstanceOfExpression.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../../ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../token/TokenType.hpp"

namespace vm::compiler::types
{
    namespace
    {
        using Keys = std::unordered_set<std::string>;

        // Drops the keys of what `assigned`, stored after they were read, changes.
        void eraseAssigned(Keys& keys, const std::vector<std::string>& assigned)
        {
            if (keys.empty() || assigned.empty())
            {
                return;
            }
            std::erase_if(keys, [&](const std::string& key) {
                return std::any_of(assigned.begin(), assigned.end(), [&](const std::string& other) {
                    return NullFactKey::mayBeBelow(key, other);
                });
            });
        }

        // `node` when it is a `&&` or a `||`.
        ast::BinaryOpNode* logicalOperation(ast::ASTNode* node)
        {
            auto* binary = dynamic_cast<ast::BinaryOpNode*>(node);
            const bool isLogical = binary && (binary->getOperator() == token::TokenType::AND ||
                                              binary->getOperator() == token::TokenType::OR);
            return isLogical ? binary : nullptr;
        }

        void negate(NullConditionFacts& facts)
        {
            std::swap(facts.whenTrueNonNull, facts.whenFalseNonNull);
            std::swap(facts.neverTrue, facts.neverFalse);
        }

        // `left && right`. It is false when `left` is, or when `left` is true
        // and `right` is false.
        void conjunction(NullConditionFacts& left, const NullConditionFacts& right)
        {
            std::erase_if(left.whenFalseNonNull, [&](const std::string& key) {
                return !left.whenTrueNonNull.contains(key) && !right.whenFalseNonNull.contains(key);
            });
            left.whenTrueNonNull.insert(right.whenTrueNonNull.begin(), right.whenTrueNonNull.end());
            left.neverTrue = left.neverTrue || right.neverTrue;
            left.neverFalse = left.neverFalse && right.neverFalse;
        }

        // What has a value when `node` has one: the node, and what it is read
        // from (`k?.v != null` says that k is not null either).
        void addProven(ast::ASTNode* node, Keys& keys)
        {
            const auto assigned = NullFactKey::ofAssigned(node);
            if (const auto key = assigned ? assigned : NullFactKey::throughSafe(node))
            {
                keys.insert(*key);
            }
            auto* member = dynamic_cast<ast::MemberAccessNode*>(node);
            auto* call = dynamic_cast<ast::MethodCallNode*>(node);
            if (member && member->getIsSafe())
            {
                addProven(member->getObject(), keys);
            }
            else if (call && call->getIsSafe())
            {
                Keys receiver;
                addProven(call->getObject(), receiver);
                for (const auto& argument : call->getArguments())
                {
                    eraseAssigned(receiver, NullAssignmentScan::keysAssignedIn({argument.get()}));
                }
                keys.merge(receiver);
            }
        }

        // `key == null`, `null != key`.
        NullConditionFacts comparison(ast::BinaryOpNode* node)
        {
            const bool equals = node->getOperator() == token::TokenType::EQUALS;
            if (!equals && node->getOperator() != token::TokenType::NOT_EQUALS)
            {
                return {};
            }
            ast::ASTNode* const left = node->getLeft();
            ast::ASTNode* const right = node->getRight();
            NullConditionFacts result;
            Keys& nonNull = equals ? result.whenFalseNonNull : result.whenTrueNonNull;
            if (dynamic_cast<ast::NullNode*>(right))
            {
                addProven(left, nonNull);
            }
            else if (dynamic_cast<ast::NullNode*>(left))
            {
                addProven(right, nonNull);
            }
            return result;
        }
    }

    void combineNullOperands(NullOperandFacts& left, token::TokenType op, const NullOperandFacts& right)
    {
        eraseAssigned(left.facts.whenTrueNonNull, right.assigned);
        eraseAssigned(left.facts.whenFalseNonNull, right.assigned);
        if (op == token::TokenType::AND)
        {
            conjunction(left.facts, right.facts);
        }
        else  // `a || b` is `!(!a && !b)`
        {
            NullConditionFacts other = right.facts;
            negate(other);
            negate(left.facts);
            conjunction(left.facts, other);
            negate(left.facts);
        }
        left.assigned.insert(left.assigned.end(), right.assigned.begin(), right.assigned.end());
    }

    std::vector<ast::BinaryOpNode*> logicalChain(ast::ASTNode* node)
    {
        std::vector<ast::BinaryOpNode*> chain;
        while (auto* operation = logicalOperation(node))
        {
            chain.push_back(operation);
            node = operation->getLeft();
        }
        std::reverse(chain.begin(), chain.end());
        return chain;
    }

    NullOperandFacts analyzeNullOperand(ast::ASTNode* node)
    {
        if (const auto chain = logicalChain(node); !chain.empty())
        {
            NullOperandFacts result = analyzeNullOperand(chain.front()->getLeft());
            for (auto* operation : chain)
            {
                combineNullOperands(result, operation->getOperator(), analyzeNullOperand(operation->getRight()));
            }
            return result;
        }
        if (auto* negation = dynamic_cast<ast::UnaryOpNode*>(node);
            negation && negation->getOperator() == token::TokenType::NOT)
        {
            NullOperandFacts result = analyzeNullOperand(negation->getOperand());
            negate(result.facts);
            return result;
        }
        return {analyzeNullCondition(node), NullAssignmentScan::keysAssignedIn({node})};
    }

    NullConditionFacts analyzeNullCondition(ast::ASTNode* node)
    {
        NullConditionFacts result;
        if (auto* binary = dynamic_cast<ast::BinaryOpNode*>(node))
        {
            return logicalOperation(node) ? analyzeNullOperand(node).facts : comparison(binary);
        }
        if (auto* negation = dynamic_cast<ast::UnaryOpNode*>(node))
        {
            if (negation->getOperator() == token::TokenType::NOT)
            {
                result = analyzeNullCondition(negation->getOperand());
                negate(result);
            }
            return result;
        }
        if (auto* literal = dynamic_cast<ast::BoolNode*>(node))
        {
            result.neverFalse = literal->getValue();
            result.neverTrue = !literal->getValue();
        }
        else if (auto* test = dynamic_cast<ast::InstanceOfExpression*>(node))
        {
            // MYT-735: false for a null x.
            addProven(test->getExpression(), result.whenTrueNonNull);
        }
        return result;
    }
}
