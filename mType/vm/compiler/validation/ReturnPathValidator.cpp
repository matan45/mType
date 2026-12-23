#include "ReturnPathValidator.hpp"
#include "../../../ast/nodes/statements/IfNode.hpp"
#include "../../../ast/nodes/statements/BlockNode.hpp"
#include "../../../ast/nodes/functions/ReturnNode.hpp"
#include "../../../ast/nodes/statements/ThrowNode.hpp"
#include "../../../ast/nodes/statements/SwitchNode.hpp"
#include "../../../ast/nodes/statements/CaseNode.hpp"
#include "../../../ast/nodes/statements/DefaultCaseNode.hpp"
#include "../../../ast/nodes/statements/TryNode.hpp"
#include "../../../ast/nodes/statements/BreakNode.hpp"
#include "../../../ast/nodes/statements/ContinueNode.hpp"
#include "../../../ast/nodes/statements/WhileNode.hpp"
#include "../../../ast/nodes/statements/DoWhileNode.hpp"
#include "../../../ast/nodes/statements/ForNode.hpp"
#include "../../../ast/nodes/statements/MatchNode.hpp"
#include "../../../ast/nodes/statements/MatchCaseNode.hpp"
#include "../../../ast/nodes/statements/MatchDefaultNode.hpp"
#include "../../../ast/nodes/expressions/BoolNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include <algorithm>

namespace vm::compiler::validation
{
    void ReturnPathValidator::validateMethodReturns(
        ast::ASTNode* body,
        value::ValueType returnType,
        const std::string& returnTypeStr,
        const std::string& methodName,
        const errors::SourceLocation& location,
        const char* kind
    )
    {
        // Void methods don't need validation (implicit return is added by compiler)
        if (returnType == value::ValueType::VOID)
        {
            return;
        }

        // Async void methods (Promise<void>) also don't need validation
        if (returnTypeStr == "Promise<void>")
        {
            return;
        }

        // Check if the method body always returns
        if (!pathAlwaysReturns(body))
        {
            throw errors::TypeException(
                std::string(kind) + " '" + methodName + "' must return a value of type '" +
                returnTypeStr +
                "' on all code paths, but some paths are missing a return statement",
                location
            );
        }
    }

    bool ReturnPathValidator::pathAlwaysReturns(ast::ASTNode* node)
    {
        // Only return/throw count as exits — continue/break do not return.
        return pathAlwaysExits(node, {/*continueExits=*/false, /*breakExits=*/false});
    }

    bool ReturnPathValidator::pathAlwaysExitsLoopIteration(ast::ASTNode* node, bool breakExits)
    {
        // continue always ends the iteration; break does so only when it binds
        // to the loop (breakExits) rather than an enclosing switch.
        return pathAlwaysExits(node, {/*continueExits=*/true, breakExits});
    }

    bool ReturnPathValidator::pathAlwaysExits(ast::ASTNode* node, ExitCriteria crit)
    {
        if (!node)
        {
            return false;
        }

        // return/throw always leave the function; continue/break exit per crit.
        if (dynamic_cast<ast::ReturnNode*>(node))
        {
            return true;
        }

        if (dynamic_cast<ast::ThrowNode*>(node))
        {
            return true;
        }

        if (dynamic_cast<ast::ContinueNode*>(node))
        {
            return crit.continueExits;
        }

        if (dynamic_cast<ast::BreakNode*>(node))
        {
            return crit.breakExits;
        }

        if (auto* block = dynamic_cast<ast::BlockNode*>(node))
        {
            return blockAlwaysExits(block, crit);
        }

        if (auto* ifNode = dynamic_cast<ast::IfNode*>(node))
        {
            return ifAlwaysExits(ifNode, crit);
        }

        if (auto* switchNode = dynamic_cast<ast::SwitchNode*>(node))
        {
            return switchAlwaysExits(switchNode, crit);
        }

        if (auto* tryNode = dynamic_cast<ast::TryNode*>(node))
        {
            return tryAlwaysExits(tryNode, crit);
        }

        if (auto* matchNode = dynamic_cast<ast::MatchNode*>(node))
        {
            return matchAlwaysExits(matchNode, crit);
        }

        // Other statements (including loops that may end) don't guarantee an exit
        return neverEnds(node);
    }

    bool ReturnPathValidator::endsInEndlessLoop(ast::ASTNode* body)
    {
        auto* block = dynamic_cast<ast::BlockNode*>(body);
        return block && !block->getStatements().empty() && neverEnds(block->getStatements().back().get());
    }

    bool ReturnPathValidator::neverEnds(ast::ASTNode* loop)
    {
        const auto isTrue = [](ast::ASTNode* condition)
        {
            const auto* literal = dynamic_cast<ast::BoolNode*>(condition);
            return literal && literal->getValue();
        };
        if (auto* whileNode = dynamic_cast<ast::WhileNode*>(loop))
        {
            return isTrue(whileNode->getCondition()) && !mayBreak(whileNode->getBody());
        }
        if (auto* doWhile = dynamic_cast<ast::DoWhileNode*>(loop))
        {
            return isTrue(doWhile->getCondition()) && !mayBreak(doWhile->getBody());
        }
        if (auto* forNode = dynamic_cast<ast::ForNode*>(loop))
        {
            return (!forNode->getCondition() || isTrue(forNode->getCondition())) && !mayBreak(forNode->getBody());
        }
        return false;
    }

    bool ReturnPathValidator::mayBreak(ast::ASTNode* node)
    {
        if (dynamic_cast<ast::BreakNode*>(node))
        {
            return true;
        }
        if (auto* matchNode = dynamic_cast<ast::MatchNode*>(node))
        {
            const auto& cases = matchNode->getCases();
            return std::any_of(cases.begin(), cases.end(),
                               [](const auto& arm) { return mayBreak(matchArmBody(arm.get())); });
        }
        if (auto* block = dynamic_cast<ast::BlockNode*>(node))
        {
            const auto& statements = block->getStatements();
            return std::any_of(statements.begin(), statements.end(),
                               [](const auto& statement) { return mayBreak(statement.get()); });
        }
        if (auto* ifNode = dynamic_cast<ast::IfNode*>(node))
        {
            return mayBreak(ifNode->getThenStatement()) || mayBreak(ifNode->getElseStatement());
        }
        if (auto* tryNode = dynamic_cast<ast::TryNode*>(node))
        {
            const auto& catches = tryNode->getCatchBlocks();
            return mayBreak(tryNode->getTryBlock()) || mayBreak(tryNode->getFinallyBlock()) ||
                   std::any_of(catches.begin(), catches.end(),
                               [](const auto& handler) { return mayBreak(handler->getBody()); });
        }
        // A `break` in a nested loop or switch ends that one.
        return false;
    }

    bool ReturnPathValidator::blockAlwaysExits(ast::BlockNode* block, ExitCriteria crit)
    {
        if (!block)
        {
            return false;
        }

        // A block exits once any of its statements definitely exits.
        for (const auto& stmt : block->getStatements())
        {
            if (pathAlwaysExits(stmt.get(), crit))
            {
                return true;
            }
        }

        return false;
    }

    bool ReturnPathValidator::ifAlwaysExits(ast::IfNode* ifNode, ExitCriteria crit)
    {
        if (!ifNode)
        {
            return false;
        }

        // Both branches must exist and exit, otherwise a path falls through.
        auto* elseBranch = ifNode->getElseStatement();
        if (!elseBranch)
        {
            return false;
        }

        return pathAlwaysExits(ifNode->getThenStatement(), crit)
            && pathAlwaysExits(elseBranch, crit);
    }

    bool ReturnPathValidator::switchAlwaysExits(ast::SwitchNode* switchNode, ExitCriteria crit)
    {
        if (!switchNode)
        {
            return false;
        }

        // Inside the switch a `break` binds to the switch itself and falls
        // through to the code after it — it never exits the analyzed path, so
        // recurse with breakExits=false regardless of the caller.
        const ExitCriteria inner{crit.continueExits, /*breakExits=*/false};
        const auto& cases = switchNode->getCases();
        bool hasDefault = false;

        for (const auto& caseNode : cases)
        {
            const std::vector<std::unique_ptr<ast::ASTNode>>* statements = nullptr;
            if (auto* casePtr = dynamic_cast<ast::CaseNode*>(caseNode.get()))
            {
                statements = &casePtr->getStatements();
            }
            else if (auto* defaultPtr = dynamic_cast<ast::DefaultCaseNode*>(caseNode.get()))
            {
                hasDefault = true;
                statements = &defaultPtr->getStatements();
            }

            if (!statements)
            {
                continue;
            }

            bool caseExits = false;
            for (const auto& stmt : *statements)
            {
                if (pathAlwaysExits(stmt.get(), inner))
                {
                    caseExits = true;
                    break;
                }
            }

            if (!caseExits)
            {
                return false;
            }
        }

        // Without a default an unmatched value falls past the switch.
        return hasDefault;
    }

    ast::ASTNode* ReturnPathValidator::matchArmBody(ast::ASTNode* arm)
    {
        if (auto* caseNode = dynamic_cast<ast::MatchCaseNode*>(arm))
        {
            return caseNode->getBody();
        }
        auto* defaultNode = dynamic_cast<ast::MatchDefaultNode*>(arm);
        return defaultNode ? defaultNode->getBody() : nullptr;
    }

    bool ReturnPathValidator::matchAlwaysExits(ast::MatchNode* matchNode, ExitCriteria crit)
    {
        // As for a switch: every arm exits, and a default takes what no case does.
        const auto& cases = matchNode->getCases();
        const bool hasDefault = std::any_of(cases.begin(), cases.end(), [](const auto& arm)
        {
            return dynamic_cast<ast::MatchDefaultNode*>(arm.get()) != nullptr;
        });
        return hasDefault && std::all_of(cases.begin(), cases.end(), [crit](const auto& arm)
        {
            return pathAlwaysExits(matchArmBody(arm.get()), crit);
        });
    }

    bool ReturnPathValidator::tryAlwaysExits(ast::TryNode* tryNode, ExitCriteria crit)
    {
        if (!tryNode)
        {
            return false;
        }

        // finally always runs, so if it exits the whole try exits.
        auto* finallyBlock = tryNode->getFinallyBlock();
        if (finallyBlock && pathAlwaysExits(finallyBlock, crit))
        {
            return true;
        }

        // Otherwise the try block and every catch block must exit.
        if (!pathAlwaysExits(tryNode->getTryBlock(), crit))
        {
            return false;
        }

        for (const auto& catchBlock : tryNode->getCatchBlocks())
        {
            if (!pathAlwaysExits(catchBlock->getBody(), crit))
            {
                return false;
            }
        }

        return true;
    }
}
