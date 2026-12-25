#include "NestedReferenceCollector.hpp"

#include "../../../ast/utils/AstChildren.hpp"
#include "../../../ast/ASTNode.hpp"
#include "../../../ast/nodes/statements/AssignmentNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/functions/FunctionNode.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../ast/nodes/classes/ConstructorNode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"

namespace vm::compiler::analysis
{
    namespace
    {
        // The bodies that are a nested context: a function, method or
        // constructor body, a field initializer, and a lambda body. A lambda
        // counts too: only the immediately enclosing frame's locals are
        // captured (captureScopeVariables), so a lambda in a lambda reaches
        // a top-level name through the Environment (LOAD_VAR), and promoting
        // a name any lambda reads would break that lookup.
        bool opensNestedContext(ast::ASTNode* node)
        {
            return dynamic_cast<ast::FunctionNode*>(node) || dynamic_cast<ast::MethodNode*>(node) ||
                   dynamic_cast<ast::ConstructorNode*>(node) || dynamic_cast<ast::FieldNode*>(node) ||
                   dynamic_cast<ast::LambdaNode*>(node);
        }

        // MYT-612: walks the complete child table (AstChildren) instead of
        // its own partial one, which gave up on switch, match and super
        // nodes and so disabled top-level promotion for the whole program.
        // `pessimistic` is still raised on a node kind the table does not
        // know: the caller then treats every top-level name as referenced.
        struct Walker
        {
            std::unordered_set<std::string> names;
            bool pessimistic = false;
            bool inNestedFn = false;

            void walk(ast::ASTNode* node)
            {
                if (!node || pessimistic)
                {
                    return;
                }
                if (inNestedFn)
                {
                    record(node);
                }
                const bool outer = inNestedFn;
                inNestedFn = inNestedFn || opensNestedContext(node);
                if (!ast::utils::AstChildren::forEach(node, [this](ast::ASTNode* child) { walk(child); }))
                {
                    pessimistic = true;
                }
                inNestedFn = outer;
            }

            // A name read (a variable) or written (an assignment's target).
            void record(ast::ASTNode* node)
            {
                if (auto* variable = dynamic_cast<ast::VariableNode*>(node))
                {
                    names.insert(variable->getName());
                }
                else if (auto* assignment = dynamic_cast<ast::AssignmentNode*>(node))
                {
                    if (!assignment->getVariableName().empty())
                    {
                        names.insert(assignment->getVariableName());
                    }
                }
            }
        };
    }

    NestedReferenceResult NestedReferenceCollector::collect(ast::ASTNode* root)
    {
        Walker w;
        w.walk(root);
        NestedReferenceResult result;
        result.pessimistic = w.pessimistic;
        if (!w.pessimistic)
            result.names = std::move(w.names);
        return result;
    }
}
