#pragma once
#include <initializer_list>
#include <string>
#include <vector>

namespace ast { class ASTNode; }

namespace vm::compiler::types
{
    /**
     * MYT-608, MYT-749: the null-fact keys the parts of a body assign: the
     * names stored by `x = ...` and the paths stored by `x.f = ...`, wherever
     * they stand, also inside an expression (`while ((k = next()) != null)`).
     * A loop drops their facts before it compiles: one that held before the
     * loop does not hold on its next iteration; so do catch and finally
     * blocks for what the try block assigns. Lambda bodies and calls are not
     * looked into (TypeScript's rule: they do not invalidate narrowing).
     */
    class NullAssignmentScan
    {
    public:
        static std::vector<std::string> keysAssignedIn(std::initializer_list<ast::ASTNode*> parts);

    private:
        static void collect(ast::ASTNode* node, std::vector<std::string>& keys);
    };
}
