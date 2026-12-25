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
#include "../../../ast/utils/Reachability.hpp"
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
            return anyExits(block->getStatements(), crit);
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

    bool ReturnPathValidator::hasEndlessLoop(ast::ASTNode* node)
    {
        const auto anyOf = [](const Statements& statements) {
            const auto end = statements.begin() + static_cast<std::ptrdiff_t>(ast::utils::reachableCount(statements));
            const bool codeFollows = end != statements.begin() && ast::utils::isJump(*std::prev(end));
            return !codeFollows &&
                   std::any_of(statements.begin(), end,
                               [](const auto& statement) { return hasEndlessLoop(statement.get()); });
        };
        if (auto* block = dynamic_cast<ast::BlockNode*>(node))
        {
            return anyOf(block->getStatements());
        }
        if (auto* ifNode = dynamic_cast<ast::IfNode*>(node))
        {
            return hasEndlessLoop(ifNode->getThenStatement()) || hasEndlessLoop(ifNode->getElseStatement());
        }
        if (auto* switchNode = dynamic_cast<ast::SwitchNode*>(node))
        {
            const auto* last = switchNode->getCases().empty() ? nullptr
                                                              : caseStatements(switchNode->getCases().back().get());
            return last && anyOf(*last);
        }
        if (auto* matchNode = dynamic_cast<ast::MatchNode*>(node))
        {
            const auto& cases = matchNode->getCases();
            return std::any_of(cases.begin(), cases.end(),
                               [](const auto& arm) { return hasEndlessLoop(matchArmBody(arm.get())); });
        }
        if (auto* tryNode = dynamic_cast<ast::TryNode*>(node))
        {
            const auto& catches = tryNode->getCatchBlocks();
            return hasEndlessLoop(tryNode->getTryBlock()) || hasEndlessLoop(tryNode->getFinallyBlock()) ||
                   std::any_of(catches.begin(), catches.end(),
                               [](const auto& handler) { return hasEndlessLoop(handler->getBody()); });
        }
        return neverEnds(node);
    }

    bool ReturnPathValidator::neverEnds(ast::ASTNode* loop)
    {
        const auto isTrue = [](ast::ASTNode* condition) { return ast::utils::decidedCondition(condition) == true; };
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
            return mayBreak(block->getStatements());
        }
        if (auto* ifNode = dynamic_cast<ast::IfNode*>(node))
        {
            return mayBreak(ifNode->getThenStatement()) || mayBreak(ifNode->getElseStatement());
        }
        if (auto* tryNode = dynamic_cast<ast::TryNode*>(node))
        {
            // A finally that leaves runs instead of any `break` before it.
            if (pathAlwaysExits(tryNode->getFinallyBlock(), {/*continueExits=*/true, /*breakExits=*/false}))
            {
                return mayBreak(tryNode->getFinallyBlock());
            }
            const auto& catches = tryNode->getCatchBlocks();
            return mayBreak(tryNode->getTryBlock()) || mayBreak(tryNode->getFinallyBlock()) ||
                   std::any_of(catches.begin(), catches.end(),
                               [](const auto& handler) { return mayBreak(handler->getBody()); });
        }
        // A `break` in a nested loop or switch ends that one.
        return false;
    }

    bool ReturnPathValidator::mayBreak(const Statements& statements)
    {
        for (const auto& statement : statements)
        {
            if (mayBreak(statement.get()))
            {
                return true;
            }
            // What follows is never reached: the `break` of `return 1; break;`.
            if (pathAlwaysExits(statement.get(), {/*continueExits=*/true, /*breakExits=*/false}))
            {
                return false;
            }
        }
        return false;
    }

    bool ReturnPathValidator::anyExits(const Statements& statements, ExitCriteria crit)
    {
        return std::any_of(statements.begin(), statements.end(),
                           [crit](const auto& statement) { return pathAlwaysExits(statement.get(), crit); });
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

    const ReturnPathValidator::Statements* ReturnPathValidator::caseStatements(ast::ASTNode* arm)
    {
        if (auto* caseNode = dynamic_cast<ast::CaseNode*>(arm))
        {
            return &caseNode->getStatements();
        }
        auto* defaultNode = dynamic_cast<ast::DefaultCaseNode*>(arm);
        return defaultNode ? &defaultNode->getStatements() : nullptr;
    }

    bool ReturnPathValidator::switchAlwaysExits(ast::SwitchNode* switchNode, ExitCriteria crit)
    {
        // Without a default an unmatched value falls past the switch.
        const auto& cases = switchNode->getCases();
        const bool hasDefault = std::any_of(cases.begin(), cases.end(), [](const auto& arm)
        {
            return dynamic_cast<ast::DefaultCaseNode*>(arm.get()) != nullptr;
        });
        const bool endedByBreak = std::any_of(cases.begin(), cases.end(), [](const auto& arm)
        {
            const auto* statements = caseStatements(arm.get());
            return statements && mayBreak(*statements);
        });
        if (!hasDefault || endedByBreak)
        {
            return false;
        }
        // A case that does not leave runs into the next one (`case 1: case 2:`),
        // so only the end of the last one is the end of the switch. A `break`
        // in it binds to the switch, whatever it means to the caller.
        const auto* last = caseStatements(cases.back().get());
        return last && anyExits(*last, {crit.continueExits, /*breakExits=*/false});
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
