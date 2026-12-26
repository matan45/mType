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
        using Keys = std::vector<std::string>;

        bool contains(const Keys& keys, const std::string& key)
        {
            return std::find(keys.begin(), keys.end(), key) != keys.end();
        }

        Keys both(Keys left, const Keys& right)
        {
            for (const auto& key : right)
            {
                if (!contains(left, key))
                {
                    left.push_back(key);
                }
            }
            return left;
        }

        Keys common(const Keys& left, const Keys& right)
        {
            Keys result;
            std::copy_if(left.begin(), left.end(), std::back_inserter(result),
                         [&](const std::string& key) { return contains(right, key); });
            return result;
        }

        // Drops the keys of what `later`, which runs after them, assigns.
        void eraseAssigned(Keys& keys, ast::ASTNode* later)
        {
            const Keys assigned = NullAssignmentScan::keysAssignedIn({later});
            std::erase_if(keys, [&](const std::string& key) {
                return std::any_of(assigned.begin(), assigned.end(), [&](const std::string& other) {
                    return NullFactKey::mayBeBelow(key, other);
                });
            });
        }

        void forgetAssigned(NullConditionFacts& left, ast::ASTNode* right)
        {
            eraseAssigned(left.whenTrueNonNull, right);
            eraseAssigned(left.whenFalseNonNull, right);
        }

        NullConditionFacts negated(NullConditionFacts facts)
        {
            std::swap(facts.whenTrueNonNull, facts.whenFalseNonNull);
            std::swap(facts.neverTrue, facts.neverFalse);
            return facts;
        }

        NullConditionFacts conjunction(ast::BinaryOpNode* node)
        {
            NullConditionFacts left = analyzeNullCondition(node->getLeft());
            const NullConditionFacts right = analyzeNullCondition(node->getRight());
            forgetAssigned(left, node->getRight());
            NullConditionFacts result;
            result.whenTrueNonNull = both(left.whenTrueNonNull, right.whenTrueNonNull);
            result.whenFalseNonNull = common(left.whenFalseNonNull,
                                             both(left.whenTrueNonNull, right.whenFalseNonNull));
            result.neverTrue = left.neverTrue || right.neverTrue;
            result.neverFalse = left.neverFalse && right.neverFalse;
            return result;
        }

        // `a || b` is `!(!a && !b)`.
        NullConditionFacts disjunction(ast::BinaryOpNode* node)
        {
            NullConditionFacts left = analyzeNullCondition(node->getLeft());
            const NullConditionFacts right = analyzeNullCondition(node->getRight());
            forgetAssigned(left, node->getRight());
            NullConditionFacts result;
            result.whenFalseNonNull = both(left.whenFalseNonNull, right.whenFalseNonNull);
            result.whenTrueNonNull = common(left.whenTrueNonNull,
                                            both(left.whenFalseNonNull, right.whenTrueNonNull));
            result.neverFalse = left.neverFalse || right.neverFalse;
            result.neverTrue = left.neverTrue && right.neverTrue;
            return result;
        }

        // What has a value when `node` has one: the node, and what it is read
        // from (`k?.v != null` says that k is not null either).
        void addProven(ast::ASTNode* node, Keys& keys)
        {
            const auto assigned = NullFactKey::ofAssigned(node);
            if (const auto key = assigned ? assigned : NullFactKey::throughSafe(node))
            {
                keys.push_back(*key);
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
                    eraseAssigned(receiver, argument.get());
                }
                keys.insert(keys.end(), receiver.begin(), receiver.end());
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

    NullConditionFacts analyzeNullCondition(ast::ASTNode* node)
    {
        if (auto* binary = dynamic_cast<ast::BinaryOpNode*>(node))
        {
            switch (binary->getOperator())
            {
            case token::TokenType::AND:
                return conjunction(binary);
            case token::TokenType::OR:
                return disjunction(binary);
            default:
                return comparison(binary);
            }
        }
        NullConditionFacts result;
        if (auto* negation = dynamic_cast<ast::UnaryOpNode*>(node))
        {
            return negation->getOperator() == token::TokenType::NOT
                ? negated(analyzeNullCondition(negation->getOperand())) : result;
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
