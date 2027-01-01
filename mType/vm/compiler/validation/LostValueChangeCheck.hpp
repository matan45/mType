#pragma once

#include <functional>
#include <string>
#include "../../../ast/ASTNode.hpp"
#include "../../../ast/NodeClassesDeclaration.hpp"

namespace environment
{
    class Environment;
}

namespace vm::compiler::validation
{
    /**
     * An async method of a value class runs on an instance built from the value
     * object it is called on, and the caller stores that instance back when the
     * call returns: at the first `await` that has to wait. What the method
     * changes in `this` afterwards is lost, so a change after an `await`, or in
     * a loop that has one, is an error (ThisChangeScan says what is a change).
     *
     * It goes by the order of the text, not by what may happen: also after an
     * `await` in a branch that is not taken.
     *
     * The compiler checks each method it compiles; the language server runs the
     * same check over a document.
     */
    class LostValueChangeCheck
    {
    public:
        using Report = std::function<void(const std::string& message, const ast::SourceLocation& location)>;

        // Every class must be registered in `environment`.
        LostValueChangeCheck(const environment::Environment& environment, Report report);

        // Every class in `node`, not in the files it imports.
        void checkAll(ast::ASTNode* node);
        void check(const ast::ClassNode& owner, const ast::MethodNode& method);

        // Throws a TypeException for the first lost change.
        static void requireNone(const ast::ClassNode& owner, const ast::MethodNode& method,
                                const environment::Environment& environment);

    private:
        const environment::Environment& environment;
        Report report;
    };
}
