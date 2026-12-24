#pragma once
#include "../../../ast/ASTNode.hpp"
#include "../../../ast/nodes/functions/ReturnNode.hpp"
#include "../../../ast/nodes/statements/IfNode.hpp"
#include "../../../ast/nodes/statements/BlockNode.hpp"
#include "../../../ast/nodes/statements/ThrowNode.hpp"
#include "../../../ast/nodes/statements/SwitchNode.hpp"
#include "../../../ast/nodes/statements/TryNode.hpp"
#include "../../../ast/nodes/statements/MatchNode.hpp"
#include "../../../value/ValueType.hpp"
#include "../../../errors/TypeException.hpp"
#include <memory>
#include <string>
#include <vector>

namespace vm::compiler::validation
{
    /**
     * Validates that non-void methods and functions have return statements on all code paths
     */
    class ReturnPathValidator
    {
    public:
        /**
         * Validates that a method body has proper return statements. Not for
         * an async Promise<void> body, which returns at its end by itself.
         * @param body The method body AST node
         * @param returnType The declared return type of the method
         * @param returnTypeStr The full return type string (e.g., "Promise<void>")
         * @param methodName The name of the method (for error messages)
         * @param location Source location for error reporting
         * @param kind What the body belongs to, for error messages
         * @throws errors::TypeException if validation fails
         */
        static void validateMethodReturns(
            ast::ASTNode* body,
            value::ValueType returnType,
            const std::string& returnTypeStr,
            const std::string& methodName,
            const errors::SourceLocation& location,
            const char* kind = "Method"
        );

        /**
         * Checks if a code path definitely returns or throws.
         * Used by guard-clause narrowing to detect early-exit patterns.
         * @param node The AST node to check
         * @return true if this path always returns or throws
         */
        static bool pathAlwaysReturns(ast::ASTNode* node);

        /**
         * MYT-381: Checks if a code path definitely exits the current loop
         * iteration: return, throw, continue, or (when breakExits) break.
         * breakExits must be false when the path is compiled inside a switch
         * context, because there `break` binds to the switch, not the loop.
         * Used only by guard-clause narrowing inside loops — NOT by
         * validateMethodReturns.
         * @param node The AST node to check
         * @param breakExits Whether a `break` counts as exiting the iteration
         * @return true if this path always exits the loop iteration
         */
        static bool pathAlwaysExitsLoopIteration(ast::ASTNode* node, bool breakExits);

        // Whether the body ends in a loop that never does, also in a branch of
        // its last statement: the loop's exit is a jump behind the last
        // instruction, which the JIT cannot place.
        static bool endsInEndlessLoop(ast::ASTNode* node);

    private:
        using Statements = std::vector<std::unique_ptr<ast::ASTNode>>;

        /**
         * Which leaf statements count as "exiting" the analyzed path. Lets the
         * single recursion below serve both callers: return/throw always exit;
         * pathAlwaysReturns uses {false,false}; pathAlwaysExitsLoopIteration
         * uses {continueExits=true, breakExits} so a new control-flow node only
         * has to be taught one tree.
         */
        struct ExitCriteria
        {
            bool continueExits;
            bool breakExits;
        };

        /**
         * Recursion shared by pathAlwaysReturns and
         * pathAlwaysExitsLoopIteration. return/throw always exit; continue and
         * break exit per `crit`.
         */
        static bool pathAlwaysExits(ast::ASTNode* node, ExitCriteria crit);

        // A loop on a literal `true` (or `for (;;)`) that nothing breaks out of.
        static bool neverEnds(ast::ASTNode* loop);
        // Whether a `break` that binds to the loop or switch around `node` is
        // in it and can be reached.
        static bool mayBreak(ast::ASTNode* node);
        static bool mayBreak(const Statements& statements);

        // A list of statements exits once any of them definitely exits.
        static bool anyExits(const Statements& statements, ExitCriteria crit);

        static bool ifAlwaysExits(ast::IfNode* ifNode, ExitCriteria crit);

        static const Statements* caseStatements(ast::ASTNode* arm);

        static bool switchAlwaysExits(ast::SwitchNode* switchNode, ExitCriteria crit);

        static ast::ASTNode* matchArmBody(ast::ASTNode* arm);

        static bool matchAlwaysExits(ast::MatchNode* matchNode, ExitCriteria crit);

        static bool tryAlwaysExits(ast::TryNode* tryNode, ExitCriteria crit);
    };
}
