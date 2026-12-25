#include "NullAssignmentScan.hpp"
#include <cstddef>
#include <memory>
#include "NullFactKey.hpp"
#include "NullNarrowingTracker.hpp"
#include "../../../ast/nodes/classes/SuperMemberAssignmentNode.hpp"
#include "../../../ast/nodes/statements/AssignmentNode.hpp"
#include "../../../ast/nodes/statements/BlockNode.hpp"
#include "../../../ast/nodes/statements/CaseNode.hpp"
#include "../../../ast/nodes/statements/CatchNode.hpp"
#include "../../../ast/nodes/statements/DefaultCaseNode.hpp"
#include "../../../ast/nodes/statements/DoWhileNode.hpp"
#include "../../../ast/nodes/statements/ForEachNode.hpp"
#include "../../../ast/nodes/statements/ForNode.hpp"
#include "../../../ast/nodes/statements/IfNode.hpp"
#include "../../../ast/nodes/statements/MatchCaseNode.hpp"
#include "../../../ast/nodes/statements/MatchDefaultNode.hpp"
#include "../../../ast/nodes/statements/MatchNode.hpp"
#include "../../../ast/nodes/statements/MemberAssignmentNode.hpp"
#include "../../../ast/nodes/statements/SwitchNode.hpp"
#include "../../../ast/nodes/statements/TryNode.hpp"
#include "../../../ast/nodes/statements/WhileNode.hpp"
#include "../../../ast/utils/Reachability.hpp"

namespace vm::compiler::types
{
    namespace
    {
        namespace stmt = ast::nodes::statements;

        void collectAll(const std::vector<std::unique_ptr<ast::ASTNode>>& statements, std::vector<std::string>& keys)
        {
            // What never runs assigns nothing.
            const size_t reachable = ast::utils::reachableCount(statements);
            for (size_t i = 0; i < reachable; ++i)
            {
                NullAssignmentScan::collect(statements[i].get(), keys);
            }
        }

        // Statements that hold other statements.
        bool collectNested(ast::ASTNode* node, std::vector<std::string>& keys)
        {
            if (auto* block = dynamic_cast<stmt::BlockNode*>(node))
            {
                collectAll(block->getStatements(), keys);
            }
            else if (auto* ifNode = dynamic_cast<stmt::IfNode*>(node))
            {
                NullAssignmentScan::collect(ifNode->getThenStatement(), keys);
                NullAssignmentScan::collect(ifNode->getElseStatement(), keys);
            }
            else if (auto* whileNode = dynamic_cast<stmt::WhileNode*>(node))
            {
                NullAssignmentScan::collect(whileNode->getBody(), keys);
            }
            else if (auto* doWhile = dynamic_cast<stmt::DoWhileNode*>(node))
            {
                NullAssignmentScan::collect(doWhile->getBody(), keys);
            }
            else if (auto* forNode = dynamic_cast<stmt::ForNode*>(node))
            {
                NullAssignmentScan::collect(forNode->getInitialization(), keys);
                NullAssignmentScan::collect(forNode->getUpdate(), keys);
                NullAssignmentScan::collect(forNode->getBody(), keys);
            }
            else if (auto* forEach = dynamic_cast<stmt::ForEachNode*>(node))
            {
                keys.push_back(forEach->getVariableName());
                NullAssignmentScan::collect(forEach->getBody(), keys);
            }
            else if (auto* tryNode = dynamic_cast<stmt::TryNode*>(node))
            {
                NullAssignmentScan::collect(tryNode->getTryBlock(), keys);
                for (const auto& catchNode : tryNode->getCatchBlocks())
                {
                    NullAssignmentScan::collect(catchNode->getBody(), keys);
                }
                NullAssignmentScan::collect(tryNode->getFinallyBlock(), keys);
            }
            else
            {
                return false;
            }
            return true;
        }

        // switch and match arms.
        bool collectArms(ast::ASTNode* node, std::vector<std::string>& keys)
        {
            if (auto* switchNode = dynamic_cast<stmt::SwitchNode*>(node))
            {
                for (const auto& arm : switchNode->getCases())
                {
                    NullAssignmentScan::collect(arm.get(), keys);
                }
            }
            else if (auto* caseNode = dynamic_cast<stmt::CaseNode*>(node))
            {
                collectAll(caseNode->getStatements(), keys);
            }
            else if (auto* defaultNode = dynamic_cast<stmt::DefaultCaseNode*>(node))
            {
                collectAll(defaultNode->getStatements(), keys);
            }
            else if (auto* match = dynamic_cast<stmt::MatchNode*>(node))
            {
                for (const auto& arm : match->getCases())
                {
                    NullAssignmentScan::collect(arm.get(), keys);
                }
            }
            else if (auto* matchCase = dynamic_cast<stmt::MatchCaseNode*>(node))
            {
                NullAssignmentScan::collect(matchCase->getBody(), keys);
            }
            else if (auto* matchDefault = dynamic_cast<stmt::MatchDefaultNode*>(node))
            {
                NullAssignmentScan::collect(matchDefault->getBody(), keys);
            }
            else
            {
                return false;
            }
            return true;
        }
    }

    void NullAssignmentScan::collect(ast::ASTNode* statement, std::vector<std::string>& keys)
    {
        if (!statement)
        {
            return;
        }
        if (auto* assignment = dynamic_cast<stmt::AssignmentNode*>(statement))
        {
            // A typed declaration is a new variable; the store drops the
            // name's facts as it compiles (StatementCompiler).
            if (assignment->getVariableType() == value::ValueType::VOID)
            {
                keys.push_back(assignment->getVariableName());
            }
            return;
        }
        if (auto* member = dynamic_cast<stmt::MemberAssignmentNode*>(statement))
        {
            if (auto key = NullFactKey::ofMember(member->getObject(), member->getMemberName(), member->getIsSafe()))
            {
                keys.push_back(*key);
            }
            return;
        }
        if (auto* superField = dynamic_cast<ast::SuperMemberAssignmentNode*>(statement))
        {
            keys.push_back(NullFactKey::ofSuperField(superField->getMemberName()));
            return;
        }
        if (!collectNested(statement, keys))
        {
            collectArms(statement, keys);
        }
    }

    void NullAssignmentScan::invalidateLoop(NullNarrowingTracker& tracker, std::initializer_list<ast::ASTNode*> parts)
    {
        std::vector<std::string> keys;
        for (auto* part : parts)
        {
            collect(part, keys);
        }
        for (const auto& key : keys)
        {
            tracker.invalidate(key);
        }
    }
}
