#pragma once

#include <functional>
#include <string>
#include <unordered_set>
#include <vector>

namespace ast { class ASTNode; }

namespace vm::compiler::analysis
{
    // How the variables visible where a lambda is written behave once it exists.
    struct CaptureStability
    {
        // Variables that may hold another value by the time the lambda runs:
        // a null check made outside it says nothing inside it.
        std::unordered_set<std::string> unstableNames;
        // MYT-612: variables declared in a loop around the lambda (a new one on
        // every iteration) that nothing assigns once the lambda exists. They
        // are captured by value, so each lambda keeps its iteration's value.
        std::unordered_set<std::string> byValueNames;
        // MYT-612: such a variable that the lambda uses although it is
        // assigned after the lambda is created, or inside a lambda: rejected,
        // as Java rejects a captured variable that is not effectively final.
        std::unordered_set<std::string> reassignedNames;
        // Nothing could be proven: the walk met a node kind it does not know,
        // or the lambda is not under the given body. Every capture stays by
        // reference and every variable is unstable.
        bool allUnstable = false;
    };

    /**
     * MYT-611/612: which variables a lambda captures stably. The body is
     * walked in execution order (a for loop's update after its body) with
     * scopes, so a store is matched to the binding it writes, not to every
     * variable of that name.
     *
     * A store to a binding visible at the lambda counts as made after the
     * lambda exists when it comes after the lambda in that order (the
     * lambda's own body included); when it is inside a callable (lambda,
     * function, method, constructor, field initializer) opened after the
     * binding was declared, which can run at any time; or when it is inside a
     * loop that encloses the lambda and was entered after the declaration
     * (the loop runs again).
     *
     * A store is an assignment (plain or compound), `++` / `--`, with
     * `isValueClassVariable` a field store through a value-class variable
     * (`p.x = v` replaces p's value object, MYT-612), and with
     * `changesValueClassVariable` a call through such a variable of a method
     * that changes `this` (`p.bump()` does the same, MYT-631). A typed declaration, a
     * for-each or catch variable, a parameter and an untyped assignment the
     * compiler marked as declaring an inferred local declare a binding. Any
     * other name belongs to code outside the body (a global, a parameter of
     * the enclosing function, a field) and is never captured by value.
     */
    class LambdaCaptureStability
    {
    public:
        using ValueClassVariable = std::function<bool(const std::string&)>;
        // (variable, the fields the receiver goes through, method name)
        using ValueClassCall =
            std::function<bool(const std::string&, const std::vector<std::string>&, const std::string&)>;

        // `body` is the function, method or constructor body the lambda is
        // written in, or the program for top-level code.
        static CaptureStability analyze(ast::ASTNode* body, const ast::ASTNode* lambda,
                                        const ValueClassVariable& isValueClassVariable = {},
                                        const ValueClassCall& changesValueClassVariable = {});
    };
}
