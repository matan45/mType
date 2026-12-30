#include "LoopGuardFacts.hpp"
#include <algorithm>
#include "NullAssignmentScan.hpp"
#include "NullConditionFacts.hpp"
#include "NullFactKey.hpp"
#include "../validation/ReturnPathValidator.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/statements/AssignmentNode.hpp"
#include "../../../ast/nodes/statements/BlockNode.hpp"
#include "../../../ast/nodes/statements/BreakNode.hpp"
#include "../../../ast/nodes/statements/ContinueNode.hpp"
#include "../../../ast/nodes/statements/DoWhileNode.hpp"
#include "../../../ast/nodes/statements/ForEachNode.hpp"
#include "../../../ast/nodes/statements/ForNode.hpp"
#include "../../../ast/nodes/statements/IfNode.hpp"
#include "../../../ast/nodes/statements/WhileNode.hpp"
#include "../../../ast/utils/AstChildren.hpp"

namespace vm::compiler::types
{
    namespace
    {
        std::vector<ast::ASTNode*> statementsOf(ast::ASTNode* body)
        {
            auto* block = dynamic_cast<ast::BlockNode*>(body);
            if (!block)
            {
                return {body};
            }
            std::vector<ast::ASTNode*> statements;
            for (const auto& statement : block->getStatements())
            {
                statements.push_back(statement.get());
            }
            return statements;
        }

        // Whether a `continue` of the loop itself is in `node`.
        bool mayContinue(ast::ASTNode* node)
        {
            if (dynamic_cast<ast::ContinueNode*>(node))
            {
                return true;
            }
            if (dynamic_cast<ast::WhileNode*>(node) || dynamic_cast<ast::DoWhileNode*>(node) ||
                dynamic_cast<ast::ForNode*>(node) || dynamic_cast<ast::ForEachNode*>(node) ||
                dynamic_cast<ast::LambdaNode*>(node))
            {
                return false;
            }
            bool found = false;
            ast::utils::AstChildren::forEach(node, [&](ast::ASTNode* child) { found = found || mayContinue(child); });
            return found;
        }

        // `{ break; }`, or a branch that returns or throws.
        bool leavesLoop(ast::ASTNode* branch)
        {
            const auto statements = statementsOf(branch);
            return branch && !mayContinue(branch) &&
                   (std::any_of(statements.begin(), statements.end(),
                                [](ast::ASTNode* statement) { return dynamic_cast<ast::BreakNode*>(statement); }) ||
                    validation::ReturnPathValidator::pathAlwaysReturns(branch));
        }

        // The name of a variable that the statement declares: from there on the
        // name is not the loop's variable.
        std::string declaredName(ast::ASTNode* statement)
        {
            auto* assignment = dynamic_cast<ast::AssignmentNode*>(statement);
            const bool declares = assignment && assignment->getVariableType() != value::ValueType::VOID;
            return declares ? assignment->getVariableName() : "";
        }

        void eraseAssigned(std::vector<std::string>& keys, ast::ASTNode* node)
        {
            const auto assigned = NullAssignmentScan::keysAssignedIn({node});
            std::erase_if(keys, [&](const std::string& key) {
                return std::any_of(assigned.begin(), assigned.end(),
                                   [&](const std::string& changed) { return NullFactKey::mayBeBelow(key, changed); });
            });
        }

        // What holds after an `if` of which one branch leaves the loop.
        std::vector<std::string> knownAfter(ast::IfNode& guard)
        {
            const NullConditionFacts facts = analyzeNullCondition(guard.getCondition());
            std::vector<std::string> known;
            if (leavesLoop(guard.getThenStatement()))
            {
                known.assign(facts.whenFalseNonNull.begin(), facts.whenFalseNonNull.end());
                eraseAssigned(known, guard.getElseStatement());
            }
            else if (leavesLoop(guard.getElseStatement()))
            {
                known.assign(facts.whenTrueNonNull.begin(), facts.whenTrueNonNull.end());
                eraseAssigned(known, guard.getThenStatement());
            }
            return known;
        }
    }

    std::vector<std::string> LoopGuardFacts::nonNullAtUpdate(ast::ASTNode* body)
    {
        std::vector<std::string> known;
        std::vector<std::string> declared;
        bool allArrive = body != nullptr;  // no `continue` so far
        for (ast::ASTNode* statement : body ? statementsOf(body) : std::vector<ast::ASTNode*>())
        {
            eraseAssigned(known, statement);
            declared.push_back(declaredName(statement));
            allArrive = allArrive && !mayContinue(statement);
            if (auto* guard = allArrive ? dynamic_cast<ast::IfNode*>(statement) : nullptr)
            {
                const auto after = knownAfter(*guard);
                known.insert(known.end(), after.begin(), after.end());
            }
        }
        std::erase_if(known, [&](const std::string& key) {
            return std::find(declared.begin(), declared.end(), NullFactKey::rootName(key)) != declared.end();
        });
        return known;
    }
}
