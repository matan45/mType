#pragma once
#include <initializer_list>
#include <string>
#include <vector>
#include "../../../ast/NodeClassesDeclaration.hpp"

namespace ast { class ASTNode; }

namespace vm::compiler::types
{
    class NullNarrowingTracker;

    /**
     * MYT-608: the null-fact keys a loop assigns: the names stored by
     * `x = ...` and the paths stored by `x.f = ...` in its body (and a for
     * loop's update). A loop drops their facts before it compiles: one that
     * held before the loop does not hold on the next iteration. Assignments
     * live in statements; lambda bodies and calls are not looked into
     * (TypeScript's rule: they do not invalidate narrowing).
     */
    class NullAssignmentScan
    {
    public:
        static void collect(ast::ASTNode* statement, std::vector<std::string>& keys);
        // Collects the keys the parts assign and drops their facts.
        static void invalidateLoop(NullNarrowingTracker& tracker, std::initializer_list<ast::ASTNode*> parts);
    };
}
