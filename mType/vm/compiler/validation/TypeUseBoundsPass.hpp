#pragma once
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "../types/GenericBoundChecker.hpp"
#include "../../../ast/ASTNode.hpp"

namespace ast
{
    class GenericType;
    struct GenericTypeParameter;
}

namespace vm::compiler::validation
{
    /**
     * MYT-731: checks the type arguments of every type a file writes against
     * the number and the bounds of the type parameters they are given to:
     * extends and implements clauses, bounds, member, parameter, return and
     * local types, `new`, casts, `isClassOf`, catch, for-each, lambda
     * parameters and the type arguments of calls (their own arguments; whether
     * `f<Pear>` fits the bound of f is MYT-43).
     *
     * A bound itself must name known types: a misspelled one was satisfied by
     * every type argument.
     *
     * Imported files are not entered. The language server runs the same pass.
     */
    class TypeUseBoundsPass
    {
    public:
        using Report = std::function<void(const types::TypeArgumentViolation&, const ast::SourceLocation&)>;

        using ReportUnknown = std::function<void(const std::string& name, const ast::SourceLocation&)>;

        // Without `reportUnknown`, bounds with unknown names are not reported
        // (the language server finds unknown names of every type itself).
        TypeUseBoundsPass(const environment::Environment& environment, Report report,
                          ReportUnknown reportUnknown = {});

        void run(ast::ASTNode* root);

        // Runs over `root` and every file it imports, once each, and throws a
        // TypeException for the first violation.
        static void requireBounds(const environment::Environment& environment, ast::ASTNode* root);

    private:
        types::GenericBoundChecker checker;
        Report report;
        ReportUnknown reportUnknown;
        types::GenericBoundChecker::Scope scope;
        // What each name entered into `scope` stood for before (nullopt: nothing).
        std::vector<std::pair<std::string, std::optional<std::vector<std::string>>>> replaced;

        void visit(ast::ASTNode* node);
        void checkOwnTypes(ast::ASTNode* node);
        void leaveParameters(size_t enclosing);

        // Each returns whether `node` is of its kind.
        bool checkTypeDeclaration(ast::ASTNode* node);
        bool checkMember(ast::ASTNode* node);
        bool checkStatement(ast::ASTNode* node);
        bool checkExpression(ast::ASTNode* node);

        void enterParameters(const std::vector<ast::GenericTypeParameter>& parameters,
                             const ast::SourceLocation& location);
        void checkBound(const std::string& bound, const ast::SourceLocation& location);
        void check(const std::string& type, const ast::SourceLocation& location);
        void check(const ast::GenericType* type, const ast::SourceLocation& location);
        void checkAll(const std::vector<std::string>& types, const ast::SourceLocation& location);

        template <typename Callable>
        void checkSignature(const Callable& callable);
    };
}
