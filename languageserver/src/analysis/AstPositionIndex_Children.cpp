// MYT-427 — direct-child enumeration for AstPositionIndex. Split out of the
// former `descend` dispatch so walkAst (preorder visit) and findPathTo
// (root -> match ancestor chain) share one definition of "the children of a
// node". Children are visited in source order; null children are skipped.

#include "AstPositionIndex.hpp"

#include "../../../mType/ast/ASTNode.hpp"
#include "../../../mType/ast/nodes/statements/ProgramNode.hpp"
#include "../../../mType/ast/nodes/statements/BlockNode.hpp"
#include "../../../mType/ast/nodes/statements/AssignmentNode.hpp"
#include "../../../mType/ast/nodes/statements/MemberAssignmentNode.hpp"
#include "../../../mType/ast/nodes/statements/IndexAssignmentNode.hpp"
#include "../../../mType/ast/nodes/statements/IfNode.hpp"
#include "../../../mType/ast/nodes/statements/WhileNode.hpp"
#include "../../../mType/ast/nodes/statements/DoWhileNode.hpp"
#include "../../../mType/ast/nodes/statements/ForNode.hpp"
#include "../../../mType/ast/nodes/statements/ForEachNode.hpp"
#include "../../../mType/ast/nodes/statements/SwitchNode.hpp"
#include "../../../mType/ast/nodes/statements/CaseNode.hpp"
#include "../../../mType/ast/nodes/statements/DefaultCaseNode.hpp"
#include "../../../mType/ast/nodes/statements/MatchNode.hpp"
#include "../../../mType/ast/nodes/statements/MatchCaseNode.hpp"
#include "../../../mType/ast/nodes/statements/MatchDefaultNode.hpp"
#include "../../../mType/ast/nodes/statements/TryNode.hpp"
#include "../../../mType/ast/nodes/statements/CatchNode.hpp"
#include "../../../mType/ast/nodes/statements/ThrowNode.hpp"
#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/ast/nodes/classes/FieldNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodNode.hpp"
#include "../../../mType/ast/nodes/classes/ConstructorNode.hpp"
#include "../../../mType/ast/nodes/classes/InterfaceNode.hpp"
#include "../../../mType/ast/nodes/classes/NewNode.hpp"
#include "../../../mType/ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodCallNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperConstructorCallNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperMemberAssignmentNode.hpp"
#include "../../../mType/ast/nodes/classes/ThisConstructorCallNode.hpp"
#include "../../../mType/ast/nodes/functions/FunctionNode.hpp"
#include "../../../mType/ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../mType/ast/nodes/functions/ReturnNode.hpp"
#include "../../../mType/ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../mType/ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../mType/ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../mType/ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../mType/ast/nodes/expressions/CastExpression.hpp"
#include "../../../mType/ast/nodes/expressions/InstanceOfExpression.hpp"
#include "../../../mType/ast/nodes/expressions/AwaitExpression.hpp"
#include "../../../mType/ast/nodes/expressions/ArrayLiteralNode.hpp"
#include "../../../mType/ast/nodes/expressions/ArrayCreationNode.hpp"
#include "../../../mType/ast/nodes/expressions/LambdaNode.hpp"

#include <optional>

namespace mtype::lsp {

namespace {

using ChildFn = std::function<bool(const ast::ASTNode*)>;

// One child; a null child is skipped (the old `descend(nullptr)` no-op).
bool child(const ast::ASTNode* node, const ChildFn& fn) {
    return node && fn(node);
}

bool children(const std::vector<std::unique_ptr<ast::ASTNode>>& nodes, const ChildFn& fn) {
    for (const auto& n : nodes) {
        if (child(n.get(), fn)) return true;
    }
    return false;
}

// Each category helper returns nullopt when `node` isn't one of its kinds,
// otherwise whether `fn` stopped the enumeration.
std::optional<bool> containerChildren(const ast::ASTNode* node, const ChildFn& fn) {
    if (auto* p = dynamic_cast<const ast::nodes::statements::ProgramNode*>(node)) {
        return children(p->getStatements(), fn);
    }
    if (auto* b = dynamic_cast<const ast::nodes::statements::BlockNode*>(node)) {
        return children(b->getStatements(), fn);
    }
    if (auto* c = dynamic_cast<const ast::nodes::classes::ClassNode*>(node)) {
        return children(c->getFields(), fn) || children(c->getConstructors(), fn)
            || children(c->getMethods(), fn);
    }
    if (auto* i = dynamic_cast<const ast::nodes::classes::InterfaceNode*>(node)) {
        return children(i->getMethods(), fn);
    }
    return std::nullopt;
}

std::optional<bool> callableChildren(const ast::ASTNode* node, const ChildFn& fn) {
    if (auto* f = dynamic_cast<const ast::nodes::functions::FunctionNode*>(node)) {
        return child(f->getBodyPtr(), fn);
    }
    if (auto* m = dynamic_cast<const ast::nodes::classes::MethodNode*>(node)) {
        return child(m->getBodyPtr(), fn);
    }
    if (auto* k = dynamic_cast<const ast::nodes::classes::ConstructorNode*>(node)) {
        // `: super(...)` runs before the body, with the parameters in scope.
        return child(k->getSuperInitializer(), fn) || child(k->getBodyPtr(), fn);
    }
    if (auto* fld = dynamic_cast<const ast::nodes::classes::FieldNode*>(node)) {
        return child(fld->getInitialValue(), fn);
    }
    return std::nullopt;
}

std::optional<bool> loopAndIfChildren(const ast::ASTNode* node, const ChildFn& fn) {
    if (auto* n = dynamic_cast<const ast::nodes::statements::IfNode*>(node)) {
        return child(n->getCondition(), fn) || child(n->getThenStatement(), fn)
            || child(n->getElseStatement(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::statements::WhileNode*>(node)) {
        return child(n->getCondition(), fn) || child(n->getBody(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::statements::DoWhileNode*>(node)) {
        return child(n->getBody(), fn) || child(n->getCondition(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::statements::ForNode*>(node)) {
        return child(n->getInitialization(), fn) || child(n->getCondition(), fn)
            || child(n->getUpdate(), fn) || child(n->getBody(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::statements::ForEachNode*>(node)) {
        return child(n->getCollection(), fn) || child(n->getBody(), fn);
    }
    return std::nullopt;
}

std::optional<bool> switchAndMatchChildren(const ast::ASTNode* node, const ChildFn& fn) {
    if (auto* n = dynamic_cast<const ast::nodes::statements::SwitchNode*>(node)) {
        return child(n->getExpression(), fn) || children(n->getCases(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::statements::CaseNode*>(node)) {
        return child(n->getValue(), fn) || children(n->getStatements(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::statements::DefaultCaseNode*>(node)) {
        return children(n->getStatements(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::statements::MatchNode*>(node)) {
        return child(n->getExpression(), fn) || children(n->getCases(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::statements::MatchCaseNode*>(node)) {
        return child(n->getValueExpression(), fn) || child(n->getBody(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::statements::MatchDefaultNode*>(node)) {
        return child(n->getBody(), fn);
    }
    return std::nullopt;
}

std::optional<bool> tryAndJumpChildren(const ast::ASTNode* node, const ChildFn& fn) {
    if (auto* n = dynamic_cast<const ast::nodes::statements::TryNode*>(node)) {
        if (child(n->getTryBlock(), fn)) return true;
        for (const auto& cb : n->getCatchBlocks()) {
            if (child(cb.get(), fn)) return true;
        }
        return child(n->getFinallyBlock(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::statements::CatchNode*>(node)) {
        return child(n->getBody(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::statements::ThrowNode*>(node)) {
        return child(n->getException(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::functions::ReturnNode*>(node)) {
        return child(n->getReturnValue(), fn);
    }
    return std::nullopt;
}

std::optional<bool> assignmentChildren(const ast::ASTNode* node, const ChildFn& fn) {
    if (auto* n = dynamic_cast<const ast::nodes::statements::AssignmentNode*>(node)) {
        return child(n->getValue(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::statements::MemberAssignmentNode*>(node)) {
        // Not the value: that of `a.f += 1` reads `a.f`, which is written once.
        return child(n->getObject(), fn) || child(n->getWrittenValue(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::statements::IndexAssignmentNode*>(node)) {
        return child(n->getObject(), fn) || child(n->getIndex(), fn) || child(n->getWrittenValue(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::classes::SuperMemberAssignmentNode*>(node)) {
        return child(n->getValue(), fn);
    }
    return std::nullopt;
}

std::optional<bool> operatorChildren(const ast::ASTNode* node, const ChildFn& fn) {
    if (auto* n = dynamic_cast<const ast::nodes::expressions::BinaryExpNode*>(node)) {
        return child(n->getLeft(), fn) || child(n->getRight(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::expressions::UnaryExpNode*>(node)) {
        return child(n->getOperand(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::expressions::TernaryExpNode*>(node)) {
        return child(n->getCondition(), fn) || child(n->getTrueExpression(), fn)
            || child(n->getFalseExpression(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::expressions::IndexAccessNode*>(node)) {
        return child(n->getCollection(), fn) || child(n->getIndex(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::expressions::CastExpression*>(node)) {
        return child(n->getExpression(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::expressions::InstanceOfExpression*>(node)) {
        return child(n->getExpression(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::expressions::AwaitExpression*>(node)) {
        return child(n->getExpressionPtr(), fn);
    }
    return std::nullopt;
}

std::optional<bool> valueChildren(const ast::ASTNode* node, const ChildFn& fn) {
    if (auto* n = dynamic_cast<const ast::nodes::expressions::ArrayLiteralNode*>(node)) {
        return children(n->getElements(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::expressions::ArrayCreationNode*>(node)) {
        return children(n->getSizeExpressions(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::expressions::LambdaNode*>(node)) {
        return child(n->getBody(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::classes::MemberAccessNode*>(node)) {
        return child(n->getObject(), fn);
    }
    return std::nullopt;
}

std::optional<bool> callChildren(const ast::ASTNode* node, const ChildFn& fn) {
    if (auto* n = dynamic_cast<const ast::nodes::classes::MethodCallNode*>(node)) {
        return child(n->getObject(), fn) || children(n->getArguments(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::functions::FunctionCallNode*>(node)) {
        return children(n->getArguments(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::classes::NewNode*>(node)) {
        return children(n->getArguments(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::classes::SuperConstructorCallNode*>(node)) {
        return children(n->getArguments(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::classes::SuperMethodCallNode*>(node)) {
        return children(n->getArguments(), fn);
    }
    if (auto* n = dynamic_cast<const ast::nodes::classes::ThisConstructorCallNode*>(node)) {
        return children(n->getArguments(), fn);
    }
    return std::nullopt;
}

}  // namespace

bool forEachChild(const ast::ASTNode* node, const std::function<bool(const ast::ASTNode*)>& fn) {
    if (!node) return false;
    using Category = std::optional<bool> (*)(const ast::ASTNode*, const ChildFn&);
    static constexpr Category kCategories[] = {
        containerChildren, callableChildren, loopAndIfChildren, switchAndMatchChildren,
        tryAndJumpChildren, assignmentChildren, operatorChildren, valueChildren, callChildren,
    };
    for (Category category : kCategories) {
        if (auto stopped = category(node, fn)) return *stopped;
    }
    // Leaves (literals, identifiers, etc.) have no children.
    return false;
}

}  // namespace mtype::lsp
