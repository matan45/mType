#include "StatementCleanup.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../ast/nodes/annotations/AnnotationDeclarationNode.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../ast/nodes/functions/FunctionNode.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/InterfaceNode.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/classes/NewNode.hpp"
#include "../../../ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../../ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../ast/nodes/expressions/ArrayCreationNode.hpp"
#include "../../../ast/nodes/expressions/ArrayLiteralNode.hpp"
#include "../../../ast/nodes/expressions/AwaitExpression.hpp"
#include "../../../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../ast/nodes/expressions/BoolNode.hpp"
#include "../../../ast/nodes/expressions/CastExpression.hpp"
#include "../../../ast/nodes/expressions/FloatNode.hpp"
#include "../../../ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../ast/nodes/expressions/InstanceOfExpression.hpp"
#include "../../../ast/nodes/expressions/IntegerNode.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../../ast/nodes/expressions/StringNode.hpp"
#include "../../../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/statements/ImportNode.hpp"
#include "../../../ast/nodes/statements/MemberAssignmentNode.hpp"
#include "../../../ast/utils/Reachability.hpp"
#include <algorithm>

namespace vm::compiler::visitors::statementCleanup
{
    namespace
    {
        // `await p;`, `new Task(1);`, `super.reset();`, and expressions whose
        // value is read and not used (`total;`): one value stays behind.
        bool isUnusedValue(ast::ASTNode* node)
        {
            using namespace ast::nodes;
            if (const auto* unary = dynamic_cast<expressions::UnaryExpNode*>(node))
            {
                // `i++` / `--i` know that their value is not read.
                return unary->getOperator() != token::TokenType::INCREMENT &&
                       unary->getOperator() != token::TokenType::DECREMENT;
            }
            return dynamic_cast<expressions::AwaitExpression*>(node) ||
                   dynamic_cast<classes::NewNode*>(node) ||
                   dynamic_cast<classes::SuperMethodCallNode*>(node) ||
                   dynamic_cast<classes::MemberAccessNode*>(node) ||
                   dynamic_cast<classes::SuperMemberAccessNode*>(node) ||
                   dynamic_cast<expressions::BinaryExpNode*>(node) ||
                   dynamic_cast<expressions::TernaryExpNode*>(node) ||
                   dynamic_cast<expressions::VariableNode*>(node) ||
                   dynamic_cast<expressions::IndexAccessNode*>(node) ||
                   dynamic_cast<expressions::CastExpression*>(node) ||
                   dynamic_cast<expressions::InstanceOfExpression*>(node) ||
                   dynamic_cast<expressions::ArrayCreationNode*>(node) ||
                   dynamic_cast<expressions::ArrayLiteralNode*>(node) ||
                   dynamic_cast<expressions::LambdaNode*>(node) ||
                   dynamic_cast<expressions::IntegerNode*>(node) ||
                   dynamic_cast<expressions::FloatNode*>(node) ||
                   dynamic_cast<expressions::BoolNode*>(node) ||
                   dynamic_cast<expressions::StringNode*>(node) ||
                   dynamic_cast<expressions::NullNode*>(node);
        }
    }

    namespace
    {
        // Known in the whole file, wherever it stands.
        bool isDeclaration(ast::ASTNode* node)
        {
            using namespace ast::nodes;
            return dynamic_cast<functions::FunctionNode*>(node) || dynamic_cast<classes::ClassNode*>(node) ||
                   dynamic_cast<classes::InterfaceNode*>(node) || dynamic_cast<statements::ImportNode*>(node) ||
                   dynamic_cast<ast::AnnotationDeclarationNode*>(node);
        }
    }

    void compileStatements(CompilerContext& ctx, const std::vector<std::unique_ptr<ast::ASTNode>>& statements,
                           UnreachableCode::Locals unreachableLocals)
    {
        const auto unreachable = statements.begin() + static_cast<std::ptrdiff_t>(ast::utils::reachableCount(statements));
        std::for_each(statements.begin(), unreachable, [&ctx](const auto& stmt) { compileStatement(ctx, stmt.get()); });
        if (unreachable == statements.end())
        {
            return;
        }
        const auto compileRest = [&](bool declarations) {
            std::for_each(unreachable, statements.end(), [&](const auto& stmt) {
                if (isDeclaration(stmt.get()) == declarations)
                {
                    compileStatement(ctx, stmt.get());
                }
            });
        };
        {
            const UnreachableCode neverRuns(ctx, unreachableLocals);
            compileRest(false);
        }
        compileRest(true);
    }

    bool isExpressionStatement(ast::ASTNode* node)
    {
        using namespace ast::nodes::functions;

        // Top-level calls leave exactly one return value on the operand stack:
        //   - FunctionCallNode: native calls always push; bytecode calls push
        //     via RETURN_VALUE.
        //   - MethodCallNode (MYT-152): non-void methods push via RETURN_VALUE;
        //     void methods push PUSH_NULL + RETURN_VALUE (see
        //     MethodCompilerHelper::compileMethodBodyWithFrame). Async-void is
        //     identical with a CREATE_PROMISE before RETURN_VALUE. In all
        //     cases one slot must be discarded at statement position.
        if (dynamic_cast<FunctionCallNode*>(node)) return true;
        if (dynamic_cast<ast::nodes::classes::MethodCallNode*>(node)) return true;

        return isUnusedValue(node);
    }

    void compileStatement(CompilerContext& ctx, ast::ASTNode* stmt)
    {
        if (!stmt)
        {
            return;
        }
        struct Restore
        {
            CompilerContext& ctx;
            ast::ASTNode* saved;
            ~Restore() { ctx.currentStatement = saved; }
        } restore{ctx, ctx.currentStatement};
        ctx.currentStatement = stmt;
        const std::size_t offsetBefore = ctx.program.getCurrentOffset();
        stmt->accept(ctx.visitor);
        ctx.currentStatement = restore.saved;
        emitStatementCleanup(ctx, stmt, offsetBefore);
    }

    void emitStatementCleanup(CompilerContext& ctx, ast::ASTNode* stmt, std::size_t offsetBefore)
    {
        // Path A: flagged expression statements (top-level function calls).
        if (isExpressionStatement(stmt))
        {
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, stmt);
            return;
        }

        // MYT-374: a safe member assignment (`obj?.field = value`) ends in
        // PUSH_NULL on the short-circuit branch rather than SET_FIELD, so the
        // opcode-based Path B below misses it. Both branches leave exactly one
        // value (the assigned value or null), so discard it at statement
        // position to keep the operand stack balanced.
        if (auto* memberAssign = dynamic_cast<ast::nodes::statements::MemberAssignmentNode*>(stmt))
        {
            if (memberAssign->getIsSafe())
            {
                ctx.emitter.emitWithLocation(bytecode::OpCode::POP, stmt);
                return;
            }
        }

        // Path B: stores that re-push the stored value at runtime
        // (VariableExecutor::handleStoreLocal, handleStoreVar and all its
        // helpers, ObjectExecutor::handleSetField) do so to support
        // expression-context assignments like `int x = (a = 5)` — in
        // statement context nothing consumes that re-pushed value, so the
        // operand stack grows by 1 per statement and OSR can't tier up any
        // loop containing such a statement. SET_STATIC, ARRAY_SET, and
        // INLINE_SET_FIELD have pure-consume semantics, so they don't need a
        // POP.
        std::size_t offsetAfter = ctx.program.getCurrentOffset();
        if (offsetAfter > offsetBefore)
        {
            const auto& lastInstr = ctx.program.getInstruction(offsetAfter - 1);
            switch (lastInstr.opcode)
            {
                case bytecode::OpCode::STORE_LOCAL:
                case bytecode::OpCode::STORE_VAR:
                case bytecode::OpCode::SET_FIELD:
                    ctx.emitter.emitWithLocation(bytecode::OpCode::POP, stmt);
                    break;
                default:
                    break;
            }
        }
    }
}
