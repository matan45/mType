#include "EscapeAnalysisPass_Internal.hpp"

#include "../../ast/nodes/statements/ProgramNode.hpp"
#include "../../ast/nodes/statements/BlockNode.hpp"
#include "../../ast/nodes/statements/AssignmentNode.hpp"
#include "../../ast/nodes/statements/MemberAssignmentNode.hpp"
#include "../../ast/nodes/statements/IndexAssignmentNode.hpp"
#include "../../ast/nodes/statements/IfNode.hpp"
#include "../../ast/nodes/statements/WhileNode.hpp"
#include "../../ast/nodes/statements/DoWhileNode.hpp"
#include "../../ast/nodes/statements/ForNode.hpp"
#include "../../ast/nodes/statements/ForEachNode.hpp"
#include "../../ast/nodes/statements/TryNode.hpp"
#include "../../ast/nodes/statements/CatchNode.hpp"
#include "../../ast/nodes/statements/ThrowNode.hpp"

#include "../../ast/nodes/functions/FunctionNode.hpp"
#include "../../ast/nodes/functions/FunctionCallNode.hpp"
#include "../../ast/nodes/functions/ReturnNode.hpp"

#include "../../ast/nodes/classes/ClassNode.hpp"
#include "../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../ast/nodes/classes/NewNode.hpp"
#include "../../ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../ast/nodes/classes/SuperMemberAssignmentNode.hpp"

#include "../../ast/nodes/expressions/VariableNode.hpp"
#include "../../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../ast/nodes/expressions/CastExpression.hpp"
#include "../../ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../ast/nodes/expressions/ArrayLiteralNode.hpp"
#include "../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../ast/nodes/expressions/InstanceOfExpression.hpp"
#include "../../ast/nodes/expressions/AwaitExpression.hpp"
#include "../../vm/compiler/analysis/AstChildren.hpp"
#include "../../token/TokenType.hpp"

namespace optimizer::passes::detail
{
    namespace expr = ast::nodes::expressions;
    namespace stmt = ast::nodes::statements;
    namespace func = ast::nodes::functions;
    namespace klass = ast::nodes::classes;

    using vm::compiler::analysis::AstChildren;

    namespace
    {
        bool opensNestedBody(ast::ASTNode* node)
        {
            return dynamic_cast<func::FunctionNode*>(node) || dynamic_cast<klass::ClassNode*>(node) ||
                   dynamic_cast<expr::LambdaNode*>(node);
        }

        // The result may be the operand itself, so `y = <node>` makes y a
        // name of a candidate inside it.
        bool keepsIdentity(ast::ASTNode* node)
        {
            return dynamic_cast<expr::VariableNode*>(node) || dynamic_cast<expr::TernaryExpNode*>(node) ||
                   dynamic_cast<expr::CastExpression*>(node) || dynamic_cast<expr::AwaitExpression*>(node);
        }
    }

    // ===== Phase 2: walk for escapes =====

    void FunctionEscapeAnalyzer::walkStmt(ast::ASTNode* node)
    {
        if (!node) return;

        if (auto* p = dynamic_cast<stmt::ProgramNode*>(node))
        {
            for (const auto& s : p->getStatements()) walkStmt(s.get());
            return;
        }
        if (auto* b = dynamic_cast<stmt::BlockNode*>(node))
        {
            for (const auto& s : b->getStatements()) walkStmt(s.get());
            return;
        }
        if (auto* ret = dynamic_cast<func::ReturnNode*>(node))
        {
            if (ret->hasReturnValue()) walkExpr(ret->getReturnValue(), Ctx::ESCAPING);
            return;
        }
        if (auto* throwN = dynamic_cast<stmt::ThrowNode*>(node))
        {
            walkExpr(throwN->getException(), Ctx::ESCAPING);
            return;
        }
        if (auto* assign = dynamic_cast<stmt::AssignmentNode*>(node))
        {
            walkAssignment(assign);
            return;
        }
        if (auto* memAssign = dynamic_cast<stmt::MemberAssignmentNode*>(node))
        {
            // Receiver: SAFE (field write targets the object; receiver survives).
            walkExpr(memAssign->getObject(), Ctx::SAFE);
            // Value: ESCAPING (stored into a field — reference retained externally).
            walkExpr(memAssign->getValue(), Ctx::ESCAPING);
            return;
        }
        if (auto* idxAssign = dynamic_cast<stmt::IndexAssignmentNode*>(node))
        {
            walkExpr(idxAssign->getObject(), Ctx::SAFE);
            walkExpr(idxAssign->getIndex(), Ctx::SAFE);
            walkExpr(idxAssign->getValue(), Ctx::ESCAPING);
            return;
        }
        if (auto* superAssign = dynamic_cast<klass::SuperMemberAssignmentNode*>(node))
        {
            walkExpr(superAssign->getValue(), Ctx::ESCAPING);
            return;
        }
        if (auto* ifN = dynamic_cast<stmt::IfNode*>(node))
        {
            walkExpr(ifN->getCondition(), Ctx::SAFE);
            walkStmt(ifN->getThenStatement());
            walkStmt(ifN->getElseStatement());
            return;
        }
        if (auto* wh = dynamic_cast<stmt::WhileNode*>(node))
        {
            walkExpr(wh->getCondition(), Ctx::SAFE);
            walkStmt(wh->getBody());
            return;
        }
        if (auto* dw = dynamic_cast<stmt::DoWhileNode*>(node))
        {
            walkStmt(dw->getBody());
            walkExpr(dw->getCondition(), Ctx::SAFE);
            return;
        }
        if (auto* fo = dynamic_cast<stmt::ForNode*>(node))
        {
            walkStmt(fo->getInitialization());
            walkExpr(fo->getCondition(), Ctx::SAFE);
            // update is either an expression or an assignment — walkStmt handles both.
            walkStmt(fo->getUpdate());
            walkStmt(fo->getBody());
            return;
        }
        if (auto* fe = dynamic_cast<stmt::ForEachNode*>(node))
        {
            // The collection expression feeds the iterator protocol — reads
            // of a candidate local here flow into iterator.next() calls, so
            // treat as ESCAPING conservatively.
            walkExpr(fe->getCollection(), Ctx::ESCAPING);
            walkStmt(fe->getBody());
            return;
        }
        if (auto* tr = dynamic_cast<stmt::TryNode*>(node))
        {
            walkStmt(tr->getTryBlock());
            for (const auto& c : tr->getCatchBlocks()) walkStmt(c->getBody());
            walkStmt(tr->getFinallyBlock());
            return;
        }
        // Any other statement (switch, match, a declaration, an expression):
        // a candidate it names bare escapes (we don't know the semantics).
        walkExpr(node, Ctx::ESCAPING);
    }

    void FunctionEscapeAnalyzer::walkAssignment(stmt::AssignmentNode* assign)
    {
        // A final variable of the program is a global the host can read.
        if (programLevel && assign->getIsFinal()) markEscaped(assign->getVariableName());

        auto* rhs = assign->getValue();
        if (!rhs) return;

        // Phase 1 already recorded `let x = new T(...)` — the NewNode pointer
        // is in `candidates`. Constructor args might read other candidates, so
        // still walk them as escaping.
        if (auto* newN = dynamic_cast<klass::NewNode*>(rhs))
        {
            for (const auto& a : newN->getArguments()) walkExpr(a.get(), Ctx::ESCAPING);
            return;
        }

        // Plain `T y = x` — alias y ↔ x. Both share escape fate via union-find.
        // A reassignment `y = x` (no declared type) stores x into a variable
        // that may outlive x's scope: an outer local, a global or a field of
        // `this`. x escapes.
        if (auto* varN = dynamic_cast<expr::VariableNode*>(rhs);
            varN && assign->getVariableType() != value::ValueType::VOID)
        {
            unionLocals(assign->getVariableName(), varN->getName());
            return;
        }

        walkExpr(rhs, keepsIdentity(rhs) ? Ctx::ESCAPING : Ctx::SAFE);
    }

    void FunctionEscapeAnalyzer::walkExpr(ast::ASTNode* node, Ctx ctx)
    {
        if (!node) return;

        // Bare variable read — the only place Ctx actually fires.
        if (auto* varN = dynamic_cast<expr::VariableNode*>(node))
        {
            if (ctx == Ctx::ESCAPING) markEscaped(varN->getName());
            return;
        }

        // MemberAccess receiver: the receiver is USED (field read), not
        // retained. Even under ESCAPING ctx, the receiver itself doesn't
        // escape — only the field value does, and that's a new value.
        if (auto* memAccess = dynamic_cast<klass::MemberAccessNode*>(node))
        {
            walkExpr(memAccess->getObject(), Ctx::SAFE);
            return;
        }
        if (auto* superAccess = dynamic_cast<klass::SuperMemberAccessNode*>(node))
        {
            // super.field — no receiver expression. Nothing to walk.
            (void)superAccess;
            return;
        }

        if (auto* mCall = dynamic_cast<klass::MethodCallNode*>(node))
        {
            // MYT-208: receiver is ESCAPING. The analyzer can't tell at
            // AST time whether the resolved method is bytecode (where
            // STACK_OBJECT receivers route through frame.thisInstanceRaw
            // safely) or native (e.g. getClass / hashCode / equals — these
            // call ScriptAPI / TypeExecutor helpers that historically
            // extract a shared_ptr<ObjectInstance> and may store it
            // beyond the call). Treating receivers as ESCAPING is
            // conservative but correct; field-read paths
            // (MemberAccessNode below) still use SAFE so nested-helper
            // patterns (e.g. distanceSq's `a.x - b.x`) stay optimised.
            walkExpr(mCall->getObject(), Ctx::ESCAPING);
            for (const auto& a : mCall->getArguments()) walkExpr(a.get(), Ctx::ESCAPING);
            return;
        }
        if (auto* superCall = dynamic_cast<klass::SuperMethodCallNode*>(node))
        {
            for (const auto& a : superCall->getArguments()) walkExpr(a.get(), Ctx::ESCAPING);
            return;
        }

        if (auto* fCall = dynamic_cast<func::FunctionCallNode*>(node))
        {
            for (const auto& a : fCall->getArguments()) walkExpr(a.get(), Ctx::ESCAPING);
            return;
        }

        if (auto* newN = dynamic_cast<klass::NewNode*>(node))
        {
            // Non-assignment-site NewNode (nested in some expression).
            // It cannot be promoted — no binding. Args still escape.
            for (const auto& a : newN->getArguments()) walkExpr(a.get(), Ctx::ESCAPING);
            return;
        }

        if (auto* binOp = dynamic_cast<expr::BinaryExpNode*>(node))
        {
            // `text + p` calls p.toString(), a method call with p as receiver.
            if (binOp->getOperator() == token::TokenType::PLUS) ctx = Ctx::ESCAPING;
            // Operators produce new values (non-identity-preserving). ctx=ESCAPING
            // inherited here propagates conservatively: if `+ p` appears inside
            // `return ...`, we play it safe and escape p. Promotion still works
            // for the common `total + p.x` pattern because p.x's receiver walk is
            // SAFE (handled above in MemberAccessNode branch).
            // `+` may call the operand's toString(), which can keep the object
            // it is called on: as the receiver of a method call it escapes.
            const Ctx operand = binOp->getOperator() == token::TokenType::PLUS ? Ctx::ESCAPING : ctx;
            walkExpr(binOp->getLeft(), operand);
            walkExpr(binOp->getRight(), operand);
            return;
        }
        if (auto* unOp = dynamic_cast<expr::UnaryExpNode*>(node))
        {
            walkExpr(unOp->getOperand(), ctx);
            return;
        }
        if (auto* tern = dynamic_cast<expr::TernaryExpNode*>(node))
        {
            // Condition produces a bool (SAFE). Branches preserve identity so
            // outer ctx propagates.
            walkExpr(tern->getCondition(), Ctx::SAFE);
            walkExpr(tern->getTrueExpression(), ctx);
            walkExpr(tern->getFalseExpression(), ctx);
            return;
        }
        if (auto* cast = dynamic_cast<expr::CastExpression*>(node))
        {
            walkExpr(cast->getExpression(), ctx);
            return;
        }
        if (auto* idx = dynamic_cast<expr::IndexAccessNode*>(node))
        {
            // arr[i] — the array is read, indexed value is a new reference.
            walkExpr(idx->getCollection(), Ctx::SAFE);
            walkExpr(idx->getIndex(), Ctx::SAFE);
            return;
        }
        if (auto* arrLit = dynamic_cast<expr::ArrayLiteralNode*>(node))
        {
            // Elements stored into the array → ESCAPING.
            for (const auto& e : arrLit->getElements()) walkExpr(e.get(), Ctx::ESCAPING);
            return;
        }
        if (auto* inst = dynamic_cast<expr::InstanceOfExpression*>(node))
        {
            // Type check — the expression itself doesn't escape its operand.
            walkExpr(inst->getExpression(), Ctx::SAFE);
            return;
        }
        if (auto* aw = dynamic_cast<expr::AwaitExpression*>(node))
        {
            walkExpr(aw->getExpressionPtr(), ctx);
            return;
        }

        // A nested body (a function, method or class declared at program level,
        // a lambda) runs outside this frame's lifetime: what it names escapes.
        if (opensNestedBody(node))
        {
            markAllReferenced(node);
            return;
        }

        // Any other node (switch, match, super(...), an increment, a literal):
        // its children, each as a statement, so a value it holds escapes and a
        // field read of a candidate stays safe.
        if (!AstChildren::forEach(node, [this](ast::ASTNode* child) { walkStmt(child); }))
        {
            unknownNode = true;
        }
    }

    // Marks every name read or written below `node`, with no safe contexts:
    // the code runs after the enclosing frame may have ended, so even a field
    // read `h.n` would read a released object.
    void FunctionEscapeAnalyzer::markAllReferenced(ast::ASTNode* node)
    {
        if (auto* variable = dynamic_cast<expr::VariableNode*>(node))
        {
            markEscaped(variable->getName());
        }
        else if (auto* assign = dynamic_cast<stmt::AssignmentNode*>(node))
        {
            markEscaped(assign->getVariableName());
        }
        if (!AstChildren::forEach(node, [this](ast::ASTNode* child) { markAllReferenced(child); }))
        {
            unknownNode = true;
        }
    }
}
