#pragma once

#include <string>
#include <unordered_set>

namespace ast { class ASTNode; }

namespace vm::compiler::analysis
{
    // Which outer variables may hold another value by the time a lambda runs.
    struct CaptureStability
    {
        std::unordered_set<std::string> unstableNames;
        // Nothing could be proven: the walk met a node kind it does not know,
        // or the lambda is not under the given body.
        bool allUnstable = false;
    };

    /**
     * MYT-611: a lambda captures variables by reference and runs later, so a
     * null check made outside it (`if (b != null) { r = () -> b.value; }`)
     * says nothing inside it once `b` can be assigned in between. A variable
     * is unstable for a lambda when the enclosing body stores to it
     *  - after the lambda, in source order;
     *  - anywhere in a loop that encloses the lambda (the loop runs again
     *    after the lambda exists; a declaration there counts too, because
     *    every iteration writes the same captured variable);
     *  - inside a lambda, function, method or constructor nested in that
     *    body (it can run at any time).
     * A store is an assignment (plain or compound), `++` / `--`, or the
     * variable of a for-each or a catch. A typed declaration outside those
     * loops declares another variable and is not a store.
     *
     * Names are compared without scopes, so a same-named variable elsewhere
     * in the body can make a stable one look unstable; never the reverse.
     */
    class LambdaCaptureStability
    {
    public:
        // `body` is the function, method or constructor body the lambda is
        // written in, or the program for top-level code.
        static CaptureStability analyze(ast::ASTNode* body, const ast::ASTNode* lambda);
    };
}
