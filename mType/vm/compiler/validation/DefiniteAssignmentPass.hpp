#pragma once

#include <cstddef>
#include <functional>
#include <initializer_list>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "AssignmentFlow.hpp"
#include "../../../ast/ASTNode.hpp"
#include "../../../ast/GenericTypeParameter.hpp"
#include "../../../ast/NodeClassesDeclaration.hpp"

namespace vm::compiler::validation
{
    /**
     * MYT-735: a variable of a class, interface or array type declared without
     * a value and without `?` (`A a;`) holds null until it is assigned, so it
     * may only be read where every path has assigned it (Java's definite
     * assignment). Primitives start as their default and are not looked at,
     * nor is a type parameter that may stand for a nullable type.
     *
     * The cases of a switch share one scope, but a variable that one of them
     * declares has no value where another is entered, whatever its type: its
     * declaration did not run. There it may only be read once it is assigned.
     *
     * Where the order of execution is not known, only what must be wrong is
     * reported:
     *  - a lambda that reads the variable may run after a later assignment, so
     *    that is an error only when no assignment can follow;
     *  - a lambda that assigns the variable may have run once it exists;
     *  - a global some function or method assigns is not checked, nor is a
     *    global read inside a function or method.
     *
     * Runs over the whole program before any body is compiled. The language
     * server runs the same pass over a document.
     */
    class DefiniteAssignmentPass
    {
    public:
        using Report = std::function<void(const std::string& message, const ast::SourceLocation& location)>;

        explicit DefiniteAssignmentPass(Report report);

        // The top-level code of `root` and of the files it imports, and every
        // body in them. Reports the first wrong read of each variable.
        void run(ast::ASTNode* root);

        // Throws a TypeException for the first violation.
        static void requireAssigned(ast::ASTNode* root);

    private:
        using TypeParameters = std::vector<ast::GenericTypeParameter>;
        using Statements = std::vector<std::unique_ptr<ast::ASTNode>>;

        struct Variable
        {
            std::string name;
            std::string type;
            size_t declaredAt = 0;
            size_t lastAssignedAt = 0;
            bool reported = false;
        };

        // A read that is wrong unless an assignment at or after `from` exists.
        struct Read
        {
            size_t variable;
            size_t from;
            ast::SourceLocation location;
            bool declaredInOtherCase;
        };

        struct Scope
        {
            std::unordered_map<std::string, size_t> variables;
            // Of a switch: when the case being walked started. Otherwise 0.
            size_t caseStart = 0;
        };

        // What `break` (and, in a loop, `continue`) leaves behind.
        struct JumpTarget
        {
            bool isLoop;
            AssignmentFlow breaks = AssignmentFlow::unreachable();
            AssignmentFlow continues = AssignmentFlow::unreachable();
        };

        // The top-level code or function body being walked, with the lambdas in it.
        struct Frame
        {
            AssignmentFlow flow;
            std::vector<Scope> scopes{1};
            std::vector<JumpTarget> targets;
            std::vector<size_t> repeats;  // when each enclosing loop or lambda started
            size_t firstOwnVariable = 0;  // in a lambda, those before it are captured
        };

        Report report;
        std::vector<Variable> variables;
        std::vector<Read> reads;
        size_t clock = 0;  // counts declarations, assignments and starts of loops and lambdas
        Frame frame;
        bool atTopLevel = true;
        std::vector<const TypeParameters*> typeParameters;
        std::unordered_set<const ast::ASTNode*> enteredFiles;
        std::unordered_set<std::string> assignedByFunctions;
        bool functionsUnknown = false;

        void collectFunctionAssignments(ast::ASTNode* root);
        void reportReads();

        // Names and variables.
        void declareAssigned(const std::string& name);
        void declare(const ast::AssignmentNode& declaration);
        bool startsAsNull(const ast::AssignmentNode& declaration) const;
        size_t find(const std::string& name) const;
        const Scope* scopeOf(const std::string& name) const;
        void assign(const std::string& name);
        void read(const ast::VariableNode& variable);

        // Each visitX(node) that returns bool says whether `node` is of its kind.
        void visit(ast::ASTNode* node);
        void visitAll(const Statements& statements);
        void visitScoped(ast::ASTNode* body);
        bool visitDeclaration(ast::ASTNode* node);
        bool visitVariableUse(ast::ASTNode* node);
        bool visitBranch(ast::ASTNode* node);
        bool visitLoop(ast::ASTNode* node);
        bool visitJump(ast::ASTNode* node);

        void visitCallable(std::initializer_list<ast::ASTNode*> parts, const TypeParameters& parameters);
        void visitClass(const ast::ClassNode& node);
        void visitLambda(const ast::LambdaNode& lambda);

        void visitIf(const ast::IfNode& node);
        void visitTernary(const ast::TernaryOpNode& node);
        void visitSwitch(const ast::SwitchNode& node);
        void enterCase(const AssignmentFlow& start);
        void visitMatch(const ast::MatchNode& node);
        void visitTry(const ast::TryNode& node);
        void visitFinally(ast::ASTNode* finallyBlock, const AssignmentFlow& before, std::vector<JumpTarget> outer);

        // `condition` may be null: always true. `update` may be null.
        void visitWhile(ast::ASTNode* condition, ast::ASTNode* update, ast::ASTNode* body);
        void visitDoWhile(const ast::DoWhileNode& node);
        void visitForEach(const ast::ForEachNode& node);
        // Walks a loop body; the returned target holds the flow at its jumps.
        JumpTarget visitLoopBody(ast::ASTNode* body);

        // Walks a condition and splits the flow after it.
        struct Outcomes
        {
            AssignmentFlow whenTrue;
            AssignmentFlow whenFalse;
        };
        Outcomes visitCondition(ast::ASTNode* condition);
        Outcomes visitLogical(ast::ASTNode* left, ast::ASTNode* right, bool isAnd);
    };
}
