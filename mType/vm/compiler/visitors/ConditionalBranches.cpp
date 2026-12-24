#include "ConditionalBranches.hpp"
#include "../types/NullConditionFacts.hpp"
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
        const types::NullConditionFacts facts = types::analyzeNullCondition(conditional->getCondition());
        visitBranch(ctx, conditional->getTrueExpression(), facts.whenTrueNonNull, check);
        visitBranch(ctx, conditional->getFalseExpression(), facts.whenFalseNonNull, check);
    }

    void ConditionalBranches::visitBranch(CompilerContext& ctx, ast::ASTNode* branch,
                                          const std::vector<std::string>& nonNull, const Check& check)
    {
        types::ScopedNullNarrowing narrowing(ctx.nullNarrowing, nonNull);
        forEach(ctx, branch, branch->getLocation(), check);
    }
}
