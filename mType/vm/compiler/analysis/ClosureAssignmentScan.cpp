#include "ClosureAssignmentScan.hpp"

#include <vector>
#include "../../../ast/utils/AstChildren.hpp"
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
#include "../../../ast/nodes/statements/ForEachNode.hpp"
#include "../../../token/TokenType.hpp"
#include "../../../value/ValueType.hpp"

namespace vm::compiler::analysis
{
    namespace
    {
        using namespace ast;

        // Per open callable: the names it declares, and the ones it stores.
        struct CallableFrame
        {
            std::unordered_set<std::string> declared;
            std::unordered_set<std::string> stored;
        };

        struct Scanner
        {
            std::vector<CallableFrame> frames;
            ClosureAssignmentScan::Result result;

            void walk(ASTNode* node)
            {
                if (!node || result.unknown)
                {
                    return;
                }
                const bool callable = isCallable(node);
                if (callable)
                {
                    frames.emplace_back();
                    declareParameters(node);
                }
                note(node);
                if (!ast::utils::AstChildren::forEach(node, [this](ASTNode* child) { walk(child); }))
                {
                    result.unknown = true;
                }
                if (callable)
                {
                    close();
                }
            }

            static bool isCallable(ASTNode* node)
            {
                return dynamic_cast<LambdaNode*>(node) || dynamic_cast<FunctionNode*>(node) ||
                       dynamic_cast<MethodNode*>(node) || dynamic_cast<ConstructorNode*>(node) ||
                       dynamic_cast<FieldNode*>(node);
            }

            void declareParameters(ASTNode* node)
            {
                auto& declared = frames.back().declared;
                if (auto* lambda = dynamic_cast<LambdaNode*>(node))
                {
                    for (const auto& param : lambda->getParameters()) declared.insert(param.name);
                }
                else if (auto* function = dynamic_cast<FunctionNode*>(node))
                {
                    for (const auto& param : function->getGenericParameters()) declared.insert(param.first);
                }
                else if (auto* method = dynamic_cast<MethodNode*>(node))
                {
                    for (const auto& param : method->getGenericParameters()) declared.insert(param.first);
                }
                else if (auto* ctor = dynamic_cast<ConstructorNode*>(node))
                {
                    for (const auto& param : ctor->getParametersWithTypes()) declared.insert(param.first);
                }
            }

            // Records what `node` declares or stores in the innermost callable.
            void note(ASTNode* node)
            {
                if (frames.empty())
                {
                    return;
                }
                auto& frame = frames.back();
                if (auto* assignment = dynamic_cast<AssignmentNode*>(node))
                {
                    const bool declares = assignment->getVariableType() != value::ValueType::VOID ||
                                          assignment->getDeclaresInferredLocal();
                    (declares ? frame.declared : frame.stored).insert(assignment->getVariableName());
                }
                else if (auto* unary = dynamic_cast<UnaryOpNode*>(node))
                {
                    auto* variable = dynamic_cast<VariableNode*>(unary->getOperand());
                    if (variable && (unary->getOperator() == token::TokenType::INCREMENT ||
                                     unary->getOperator() == token::TokenType::DECREMENT))
                    {
                        frame.stored.insert(variable->getName());
                    }
                }
                else if (auto* forEach = dynamic_cast<ForEachNode*>(node))
                {
                    frame.declared.insert(forEach->getVariableName());
                }
                else if (auto* catchNode = dynamic_cast<CatchNode*>(node))
                {
                    frame.declared.insert(catchNode->getVariableName());
                }
            }

            void close()
            {
                for (const auto& name : frames.back().stored)
                {
                    if (!name.empty() && frames.back().declared.count(name) == 0)
                    {
                        result.names.insert(name);
                    }
                }
                frames.pop_back();
            }
        };
    }

    ClosureAssignmentScan::Result ClosureAssignmentScan::storedByNestedCallables(ast::ASTNode* body)
    {
        Scanner scanner;
        scanner.walk(body);
        return scanner.result;
    }
}
