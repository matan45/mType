#include "TypeInferenceEngine.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/classes/NewNode.hpp"
#include "../../../ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../ast/nodes/expressions/BoolNode.hpp"
#include "../../../ast/nodes/expressions/FloatNode.hpp"
#include "../../../ast/nodes/expressions/IntegerNode.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../../ast/nodes/expressions/StringNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../ast/nodes/statements/AssignmentNode.hpp"

// How long inferences are kept while a chain of operations or calls compiles.
namespace vm::compiler::types
{
    namespace
    {
        // Compiled in a ChainScope of its own.
        bool isLink(ast::ASTNode* node)
        {
            return dynamic_cast<ast::BinaryOpNode*>(node) || dynamic_cast<ast::FunctionCallNode*>(node) ||
                   dynamic_cast<ast::NewNode*>(node) || dynamic_cast<ast::AssignmentNode*>(node) ||
                   ast::nodes::classes::methodCallOf(node);
        }

        // Compiling it changes nothing that is known about the program.
        bool isPlainValue(ast::ASTNode* node)
        {
            return dynamic_cast<ast::VariableNode*>(node) || dynamic_cast<ast::StringNode*>(node) ||
                   dynamic_cast<ast::IntegerNode*>(node) || dynamic_cast<ast::FloatNode*>(node) ||
                   dynamic_cast<ast::BoolNode*>(node) || dynamic_cast<ast::NullNode*>(node);
        }
    }

    void TypeInferenceEngine::goDownTo(ast::ASTNode* operand) const
    {
        if (chainOpen && !isPlainValue(operand) && !isLink(operand))
        {
            endChain();
        }
    }

    void TypeInferenceEngine::endChain() const
    {
        chainOpen = false;
        if (inferenceDepth == 0)
        {
            forgetInferences();
        }
    }
}
