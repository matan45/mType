#include "TypedWalk.hpp"

#include "../DocumentManager.hpp"

#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/ast/nodes/statements/IndexAssignmentNode.hpp"
#include "../../../mType/ast/nodes/statements/MemberAssignmentNode.hpp"
#include "../../../mType/ast/nodes/statements/ProgramNode.hpp"
#include "../../../mType/ast/utils/ReflectionDeclarations.hpp"
#include "../../../mType/environment/Environment.hpp"

namespace mtype::lsp::analysis
{
    namespace
    {
        namespace statements = ast::nodes::statements;

        // Of `a.f += 1` the operation `a.f + 1`, null for any other node.
        // forEachChild leaves it out, since the source has `a.f` once.
        const ast::ASTNode* compoundOperation(const ast::ASTNode* node)
        {
            if (auto* store = dynamic_cast<const statements::MemberAssignmentNode*>(node)) {
                return store->getCompoundRead() ? store->getValue() : nullptr;
            }
            auto* store = dynamic_cast<const statements::IndexAssignmentNode*>(node);
            return store && store->getCompoundRead() ? store->getValue() : nullptr;
        }
    }

    TypedWalk::TypedWalk(const Document& doc) : doc_(doc), hierarchy_(*doc.environment), scopes_(doc.environment)
    {
        for (const auto& root : doc.ast) {
            auto* program = dynamic_cast<const statements::ProgramNode*>(root.get());
            if (program) importedNames_.merge(ast::utils::importedNames(*program));
        }
    }

    std::vector<diagnostics::Diagnostic> TypedWalk::run()
    {
        for (const auto& root : doc_.ast) visit(root.get());
        return std::move(found_);
    }

    void TypedWalk::visit(const ast::ASTNode* node)
    {
        if (!node) return;
        path_.push_back(node);
        if (const auto* operation = compoundOperation(node)) {
            visit(operation);
        } else {
            forEachChild(node, [this](const ast::ASTNode* child) {
                visit(child);
                return false;
            });
        }
        judge(node);
        path_.pop_back();
    }

    OperandTypes& TypedWalk::typesHere()
    {
        const auto& scope = scopeHere();
        if (!types_ || class_ != scope.enclosingClass || callable_ != scope.enclosingCallable) {
            types_ = std::make_unique<OperandTypes>(doc_, hierarchy_, importedNames_, scope);
            class_ = scope.enclosingClass;
            callable_ = scope.enclosingCallable;
        }
        return *types_;
    }
}
