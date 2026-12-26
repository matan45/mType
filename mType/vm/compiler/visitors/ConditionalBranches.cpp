#include "ConditionalBranches.hpp"
#include "../types/NullFlowPreview.hpp"
#include "../../../ast/nodes/expressions/TernaryExpNode.hpp"

namespace vm::compiler::visitors
{
    void ConditionalBranches::forEach(CompilerContext& ctx, ast::ASTNode* value, const ast::SourceLocation& location,
                                      const Check& check)
    {
        auto* conditional = dynamic_cast<ast::TernaryOpNode*>(value);
        if (!conditional)
        {
            check(value, location);
            return;
        }
        for (const bool holds : {true, false})
        {
            ast::ASTNode* branch = holds ? conditional->getTrueExpression() : conditional->getFalseExpression();
            types::NullFlowPreview flow(&ctx.nullNarrowing, ctx.typeInference);
            flow.enterBranch(conditional->getCondition(), holds);
            forEach(ctx, branch, branch->getLocation(), check);
        }
    }
}
