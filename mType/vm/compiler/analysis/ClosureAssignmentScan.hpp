#pragma once

#include <string>
#include <unordered_set>

namespace ast { class ASTNode; }

namespace vm::compiler::analysis
{
    /**
     * MYT-612: the variables a callable nested in a body assigns. A lambda,
     * function, method or constructor (or field initializer) can run whenever
     * it is called, so a variable it assigns is never narrowed to non-null in
     * that body (Kotlin's rule for a variable captured by a changing closure):
     * `if (b != null) { clear.read(); b.value }` compiled while `clear` sets
     * `b = null`, and failed at run time.
     *
     * A store is an assignment (plain or compound) or `++` / `--`. A name the
     * storing callable declares itself (a parameter, a typed declaration, a
     * for-each or catch variable) is its own local and is left out. Names are
     * not scoped, so a same-named variable elsewhere in the body is affected
     * too; that only refuses a narrowing, never allows one. An unknown node
     * kind makes the scan give up: `unknown` is then set and nothing narrows.
     */
    class ClosureAssignmentScan
    {
    public:
        struct Result
        {
            std::unordered_set<std::string> names;
            bool unknown = false;
        };

        static Result storedByNestedCallables(ast::ASTNode* body);
    };
}
