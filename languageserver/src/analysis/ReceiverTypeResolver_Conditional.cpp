// MYT-744 — `(c ? a : b).|`: the type both branches have in common, by the
// compiler's own rule (ConditionalType).

#include "ReceiverTypeResolver.hpp"

#include "DeclaredTypes.hpp"
#include "TypeNames.hpp"

#include "../../../mType/ast/nodes/expressions/NullNode.hpp"
#include "../../../mType/ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/vm/compiler/types/ConditionalType.hpp"
#include "../../../mType/vm/compiler/types/NullConditionFacts.hpp"
#include "../../../mType/vm/compiler/types/NullFactKey.hpp"

#include <string>
#include <unordered_set>

namespace mtype::lsp {

namespace {

using vm::compiler::types::ConditionalType;
using vm::compiler::types::TypeValidator;

// `checked`: what the condition says is not null where the branch runs.
ConditionalType::Branch branchOf(ast::ASTNode* node, const types::UnifiedTypePtr& type,
                                 const std::unordered_set<std::string>& checked) {
    if (dynamic_cast<ast::nodes::expressions::NullNode*>(node)) return {"null", true};
    const auto key = vm::compiler::types::NullFactKey::of(node);
    const bool isChecked = key && checked.contains(*key);
    return {analysis::typeNameOf(type), type && type->isNullable() && !isChecked};
}

}  // namespace

TypeValidator ReceiverTypeResolver::typeValidator() const {
    TypeValidator validator(env_);
    analysis::useTypeParameters(validator, enclosingCallable(), enclosingMembers().cls);
    return validator;
}

types::UnifiedTypePtr ReceiverTypeResolver::resolveTernary(
    const ast::nodes::expressions::TernaryExpNode& node) const {
    const auto typeOf = [this](const ast::ASTNode* branch) {
        const auto type = resolve(branch);
        return type ? type : analysis::literalTypeOf(branch);
    };
    const auto left = typeOf(node.getTrueExpression());
    const auto right = typeOf(node.getFalseExpression());
    if (env_) {
        const TypeValidator validator = typeValidator();
        const auto facts = vm::compiler::types::analyzeNullCondition(node.getCondition());
        const auto common = ConditionalType(*env_, validator).of(
            branchOf(node.getTrueExpression(), left, facts.whenTrueNonNull),
            branchOf(node.getFalseExpression(), right, facts.whenFalseNonNull));
        if (common.kind == ConditionalType::Kind::Known && common.type != "null") {
            return analysis::unifiedTypeFromTypeName(common.type + (common.mayBeNull ? "?" : ""));
        }
    }
    // One of them is not known: the members of the other are better than none.
    return left ? left : right;
}

}  // namespace mtype::lsp
