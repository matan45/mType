#pragma once

#include <vector>
#include "../diagnostics/Diagnostic.hpp"

namespace ast
{
    class ASTNode;
}

namespace analysis
{
    /**
     * Detects variables that are declared but never used, at the top level
     * and in functions, methods, constructors, lambdas and field initializers
     * (MYT-748), and emits one `MT-W2001` warning per declaration, with the
     * fix to rename it to `_name`.
     *
     * Not reported:
     *   - parameters, and the names of a for-each, a catch and a match arm:
     *     the construct asks for a name;
     *   - names that start with `_`, the mark for "unused on purpose";
     *   - the top-level variables of a file that only declares: it is there to
     *     be imported;
     *   - `x = 1;` without a type, which may store into an imported variable.
     *
     * A store after the declaration counts as a use: the rename would leave
     * it without its variable. A node kind AstChildren does not know counts
     * as a use of everything in scope.
     *
     * The analyzer is invoked once per program from
     * `ScriptInterpreter::executeScriptAST` (CLI path) and from
     * `DocumentManager::parseDocument` (LSP path). Both call sites push
     * the resulting diagnostics into the warning sink they own
     * (`BytecodeCompiler::warnings_` for the CLI, `Document::diagnostics`
     * for the LSP).
     */
    class UnusedVariableAnalyzer
    {
    public:
        // Walks `program` once and returns one Diagnostic per detected
        // unused variable. Does not mutate the AST.
        static std::vector<diagnostics::Diagnostic> analyze(ast::ASTNode* program);
    };
}
