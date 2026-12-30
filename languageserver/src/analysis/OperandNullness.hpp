#pragma once

#include <string>
#include <vector>

namespace ast { class ASTNode; }

namespace mtype::lsp::analysis
{
    // MYT-756 — whether an operand whose declared type is nullable may have been
    // checked for null. The compiler follows every branch (NullNarrowingTracker);
    // this only looks for a check anywhere in the function, method or script, so
    // it answers yes too often and never no by mistake.
    class OperandNullness
    {
    public:
        // `path`: root -> the operation.
        static bool mayBeChecked(const std::vector<const ast::ASTNode*>& path, const ast::ASTNode* operand);

    private:
        // Whether `node` compares, tests or stores the variable or field `name`.
        static bool checks(const ast::ASTNode* node, const std::string& name, bool inTest);
        static bool isTest(const ast::ASTNode* node);
        static bool stores(const ast::ASTNode* node, const std::string& name);
    };
}
