#include "LambdaCaptureStability.hpp"

#include <vector>
#include "AstChildren.hpp"
#include "../../../ast/ASTNode.hpp"
#include "../../../ast/nodes/classes/ConstructorNode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/functions/FunctionNode.hpp"
#include "../../../ast/nodes/statements/AssignmentNode.hpp"
#include "../../../ast/nodes/statements/CatchNode.hpp"
#include "../../../ast/nodes/statements/DoWhileNode.hpp"
#include "../../../ast/nodes/statements/ForEachNode.hpp"
#include "../../../ast/nodes/statements/ForNode.hpp"
#include "../../../ast/nodes/statements/WhileNode.hpp"
#include "../../../token/TokenType.hpp"
#include "../../../value/ValueType.hpp"

namespace vm::compiler::analysis
{
    namespace
    {
        using namespace ast;

        bool isLoop(ASTNode* node)
        {
            return dynamic_cast<WhileNode*>(node) || dynamic_cast<DoWhileNode*>(node) ||
                   dynamic_cast<ForNode*>(node) || dynamic_cast<ForEachNode*>(node);
        }

        // Code that runs whenever it is called, not where it is written.
        bool isCallable(ASTNode* node)
        {
            return dynamic_cast<LambdaNode*>(node) || dynamic_cast<FunctionNode*>(node) ||
                   dynamic_cast<MethodNode*>(node) || dynamic_cast<ConstructorNode*>(node) ||
                   dynamic_cast<FieldNode*>(node);
        }

        // The nodes from `body` down to `lambda`, the lambda excluded; empty
        // when the lambda is not under `body` or a node kind is unknown.
        struct AncestorFinder
        {
            const ASTNode* lambda;
            std::vector<const ASTNode*> open;
            std::unordered_set<const ASTNode*> ancestors;
            bool found = false;
            bool unknownNode = false;

            void walk(ASTNode* node)
            {
                if (!node || found || unknownNode)
                {
                    return;
                }
                if (node == lambda)
                {
                    found = true;
                    ancestors.insert(open.begin(), open.end());
                    return;
                }
                open.push_back(node);
                if (!AstChildren::forEach(node, [this](ASTNode* child) { walk(child); }))
                {
                    unknownNode = true;
                }
                open.pop_back();
            }
        };

        // Walks the body in source order and classifies every store.
        struct StoreWalker
        {
            const ASTNode* lambda;
            const std::unordered_set<const ASTNode*>& ancestors;
            std::unordered_set<std::string> unstable;
            bool unknownNode = false;
            bool reachedLambda = false;
            int openCallables = 0;        // any callable, the lambda's own included
            int openForeignCallables = 0; // callables that do not enclose the lambda
            int openEnclosingLoops = 0;   // loops that enclose the lambda

            void walk(ASTNode* node)
            {
                if (!node || unknownNode)
                {
                    return;
                }
                reachedLambda = reachedLambda || node == lambda;
                const bool encloses = ancestors.count(node) > 0;
                const bool callable = isCallable(node);
                const bool enclosingLoop = encloses && isLoop(node);
                openCallables += callable ? 1 : 0;
                openForeignCallables += (callable && !encloses && node != lambda) ? 1 : 0;
                openEnclosingLoops += enclosingLoop ? 1 : 0;

                storeOnEntry(node);
                if (!AstChildren::forEach(node, [this](ASTNode* child) { walk(child); }))
                {
                    unknownNode = true;
                }
                storeOnExit(node);

                openEnclosingLoops -= enclosingLoop ? 1 : 0;
                openForeignCallables -= (callable && !encloses && node != lambda) ? 1 : 0;
                openCallables -= callable ? 1 : 0;
            }

            // A for-each or catch variable is written when its body starts.
            void storeOnEntry(ASTNode* node)
            {
                if (auto* forEach = dynamic_cast<ForEachNode*>(node))
                {
                    store(forEach->getVariableName(), true);
                }
                else if (auto* catchNode = dynamic_cast<CatchNode*>(node))
                {
                    store(catchNode->getVariableName(), true);
                }
            }

            // An assignment stores after its value is evaluated, so a lambda
            // inside that value is created before the store.
            void storeOnExit(ASTNode* node)
            {
                if (auto* assignment = dynamic_cast<AssignmentNode*>(node))
                {
                    store(assignment->getVariableName(), assignment->getVariableType() != value::ValueType::VOID);
                }
                else if (auto* unary = dynamic_cast<UnaryOpNode*>(node))
                {
                    const bool steps = unary->getOperator() == token::TokenType::INCREMENT ||
                                       unary->getOperator() == token::TokenType::DECREMENT;
                    auto* variable = steps ? dynamic_cast<VariableNode*>(unary->getOperand()) : nullptr;
                    if (variable)
                    {
                        store(variable->getName(), false);
                    }
                }
            }

            // `declares`: a typed declaration, a for-each or a catch variable.
            void store(const std::string& name, bool declares)
            {
                if (name.empty())
                {
                    return;
                }
                if (declares)
                {
                    // A declaration names the captured variable only when it
                    // is the lambda's own surroundings that declare it, and it
                    // is written again only by a loop around the lambda.
                    if (!reachedLambda && openForeignCallables == 0 && openEnclosingLoops > 0)
                    {
                        unstable.insert(name);
                    }
                    return;
                }
                // An assignment keeps the variable stable only in straight-line
                // code of the body, before the lambda and outside its loops.
                if (reachedLambda || openCallables > 0 || openEnclosingLoops > 0)
                {
                    unstable.insert(name);
                }
            }
        };
    }

    CaptureStability LambdaCaptureStability::analyze(ast::ASTNode* body, const ast::ASTNode* lambda)
    {
        CaptureStability result;
        AncestorFinder finder{lambda};
        finder.walk(body);
        if (!finder.found || finder.unknownNode)
        {
            result.allUnstable = true;
            return result;
        }
        StoreWalker stores{lambda, finder.ancestors};
        stores.walk(body);
        if (stores.unknownNode)
        {
            result.allUnstable = true;
            return result;
        }
        result.unstableNames = std::move(stores.unstable);
        return result;
    }
}
