#pragma once
#include "CompilerContext.hpp"
#include "UnreachableCode.hpp"
#include "../../../ast/ASTNode.hpp"
#include <cstddef>
#include <memory>
#include <vector>

namespace vm::compiler::visitors::statementCleanup
{
    // Returns true if `node` is an expression used as a statement: a call, an
    // await, `new X()`, or a value nobody reads. It leaves its value on the
    // operand stack and requires a trailing POP at statement position.
    bool isExpressionStatement(ast::ASTNode* node);

    // Emit the trailing POP needed to keep the operand stack clean after a
    // statement, covering:
    //   (A) expression statements flagged by isExpressionStatement, and
    //   (B) statements whose last emitted opcode is STORE_LOCAL / STORE_VAR /
    //       SET_FIELD — those instructions re-push the stored value at
    //       runtime to support cascading expressions like `int x = (a = 5)`,
    //       and in statement context nothing consumes the re-pushed value.
    //
    // `offsetBefore` is `ctx.program.getCurrentOffset()` captured BEFORE the
    // statement's accept() call. When the statement is a BlockNode the helper
    // is a no-op: BlockNode is not an expression-statement, and compileBlock
    // already drained any trailing STORE_LOCAL inside the block.
    //
    // MYT-271: shared between StatementCompiler::compileBlock (braced bodies)
    // and ControlFlowCompiler (braceless if/while/do-while/for/forEach
    // bodies). Without this helper at the braceless sites, `if (cond) x = ...`
    // and `if (cond) fn();` leak operand-stack slots.
    void emitStatementCleanup(CompilerContext& ctx, ast::ASTNode* stmt, std::size_t offsetBefore);

    // MYT-612: compiles `stmt` as a statement and then emits its cleanup.
    // While it compiles, ctx.currentStatement is `stmt`, so a member
    // assignment knows its value is unused (ValueFieldWriteBack).
    void compileStatement(CompilerContext& ctx, ast::ASTNode* stmt);

    // Compiles the statements of a file, a block or a case. Those behind a
    // return, throw, break or continue are checked and leave no code; the
    // functions and classes declared there are compiled as everywhere.
    void compileStatements(CompilerContext& ctx, const std::vector<std::unique_ptr<ast::ASTNode>>& statements,
                           UnreachableCode::Locals unreachableLocals = UnreachableCode::Locals::TAKEN_BACK);
}
